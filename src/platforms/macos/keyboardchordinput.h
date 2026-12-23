// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/keyboardchordprofiles.h"
#include "../../core/diagnostics.h"
#include <QKeyEvent>
#include <QPointer>
#include <QTimer>
#include <QWidget>
#include <chrono>
#include <cmath>

namespace Unbound {
// Owns only the unresolved physical chord keys. Unmatched events are returned
// in their original order to the existing keyboard gesture/shortcut adapter.
class KeyboardChordInput : public QObject {
  public:
    struct Route {
        KeyboardChord chord;
        QString command, behavior;
        int window = KeyboardChordProfiles::defaultWindow, hold = KeyboardChordProfiles::defaultHold;
    };
    struct Event {
        QPointer<QWidget> target;
        QEvent::Type type;
        int key;
        Qt::KeyboardModifiers mods;
        quint32 scan, virtualKey, nativeModifiers;
        QString text;
        bool repeat;
        ulong timestamp;
        double time;
    };
    std::function<QList<Route>(int)> routes;
    std::function<void(const Event &)> replay;
    std::function<void(const Route &)> execute;
    std::function<void()> endJog;
    std::function<bool()> valid;
    explicit KeyboardChordInput(QObject *parent) : QObject(parent) {
        timer.setSingleShot(true);
        timer.setTimerType(Qt::PreciseTimer);
        connect(&timer, &QTimer::timeout, this, [this] { resolve(now()); });
    }
    bool busy() const {
        return !pending.isEmpty() || !owned.isEmpty();
    }
    bool awaitingKey(int combined) const {
        return modifiers==(combined & KeyboardChord::modifierMask) && pending.contains(KeyboardChord::physical(combined));
    }
    bool owns(int physical) const {
        return pending.contains(physical) || owned.contains(physical);
    }
    bool overrideKey(int combined, bool repeat, bool allowNew = true) {
        const int key = KeyboardChord::physical(combined);
        if (owns(key))
            return true;
        if (repeat || !allowNew || !owned.isEmpty() || KeyboardChord::modifierKey(key))
            return false;
        for (const auto &route : routes ? routes(combined) : QList<Route>{})
            if (route.chord.modifiers == (combined & KeyboardChord::modifierMask) && route.chord.keys.contains(key))
                return true;
        return false;
    }
    bool handle(QWidget *target, QKeyEvent *keyEvent, bool allowNew = true) {
        const auto time = now();
        const auto type = keyEvent->type();
        const int combined = keyEvent->key() | int(keyEvent->modifiers());
        const int key = KeyboardChord::physical(combined);
        if (type == QEvent::ShortcutOverride) {
            if (!pending.isEmpty() && !pending.contains(key) && !keyEvent->isAutoRepeat()) {
                auto proposed = pending;
                proposed.insert(key);
                if ((combined & KeyboardChord::modifierMask) != modifiers || possible(proposed, time).isEmpty()) {
                    const auto exact = bestExact(time);
                    if (!exact.command.isEmpty() && exact.behavior == "press")
                        fire(exact);
                    else
                        flush("incompatible-key");
                }
            }
            return overrideKey(combined, keyEvent->isAutoRepeat(), allowNew);
        }
        if (type == QEvent::KeyRelease) {
            // Modifier changes on key-up must not lose keypad/key ownership.
            const int physical = owned.contains(key) || pending.contains(key) ? key : keyEvent->key();
            if (owned.contains(physical)) {
                if (!keyEvent->isAutoRepeat()) {
                    owned.remove(physical);
                    if (jogging) {
                        jogging = false;
                        if (endJog)
                            endJog();
                    }
                    if (owned.isEmpty())
                        completed = {};
                }
                return true;
            }
            if (!pending.contains(physical))
                return false;
            if (keyEvent->isAutoRepeat())
                return true;
            if (!completed.command.isEmpty()) {
                // A complete held chord released before its hold threshold is
                // an intentional aborted hold; preserve the individual keys.
                if (completed.behavior == "hold") {
                    flush("hold-released");
                    return false;
                }
                fire(completed);
                owned.remove(physical);
                return true;
            }
            const auto exact = bestExact(time);
            if (!exact.command.isEmpty() && exact.behavior == "press") {
                fire(exact);
                owned.remove(physical);
                return true;
            }
            flush("key-released");
            return false;
        }
        if (type != QEvent::KeyPress)
            return false;
        if (owned.contains(key) || pending.contains(key))
            return true;
        if (!owned.isEmpty() || !allowNew || keyEvent->isAutoRepeat() || KeyboardChord::modifierKey(key)) {
            if (!pending.isEmpty())
                flush("unavailable");
            return false;
        }
        if (!pending.isEmpty() && (combined & KeyboardChord::modifierMask) != modifiers)
            flush("modifiers-changed");
        else if (!pending.isEmpty() && time > latestDeadline())
            resolve(time);
        if (!owned.isEmpty())
            return false;
        if (!pending.isEmpty()) {
            auto proposed = pending;
            proposed.insert(key);
            if (!possible(proposed, time).isEmpty()) {
                append(target, keyEvent, key, time);
                evaluate(time);
                return true;
            }
            const auto exact = bestExact(time);
            if (!exact.command.isEmpty() && exact.behavior != "hold")
                fire(exact);
            else
                flush("incompatible-key");
            if (!owned.isEmpty())
                return false;
        }
        if (!overrideKey(combined, false, allowNew))
            return false;
        modifiers = combined & KeyboardChord::modifierMask;
        started = time;
        focus = target;
        candidates = routes ? routes(combined) : QList<Route>{};
        append(target, keyEvent, key, time);
        evaluate(time);
        return true;
    }
    void cancel() {
        timer.stop();
        buffer.clear();
        pending.clear();
        owned.clear();
        candidates.clear();
        completed = {};
        focus = nullptr;
        if (jogging) {
            jogging = false;
            if (endJog)
                endJog();
        }
    }

  private:
    QTimer timer;
    QList<Route> candidates;
    QList<Event> buffer;
    QSet<int> pending, owned;
    QPointer<QWidget> focus;
    int modifiers = 0;
    double started = 0, completedAt = 0;
    Route completed;
    bool jogging = false;
    static double now() {
        return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
    }
    static bool contains(const QSet<int> &whole, const QSet<int> &part) {
        for (int key : part)
            if (!whole.contains(key))
                return false;
        return true;
    }
    QList<Route> possible(const QSet<int> &keys, double time) const {
        QList<Route> result;
        for (const auto &route : candidates)
            if (route.chord.modifiers == modifiers && contains(route.chord.keys, keys) &&
                time - started <= route.window / 1000.0)
                result.append(route);
        return result;
    }
    Route bestExact(double time) const {
        Q_UNUSED(time);
        for (const auto &route : candidates)
            if (route.chord.modifiers == modifiers && route.chord.keys == pending &&
                completedAt - started <= route.window / 1000.0)
                return route;
        return {};
    }
    double latestDeadline() const {
        double deadline = started;
        for (const auto &route : candidates)
            if (route.chord.modifiers == modifiers && contains(route.chord.keys, pending))
                deadline = std::max(deadline, started + route.window / 1000.0);
        return deadline;
    }
    void append(QWidget *target, QKeyEvent *e, int key, double time) {
        pending.insert(key);
        completedAt = time;
        buffer.append({target, e->type(), e->key(), e->modifiers(), e->nativeScanCode(), e->nativeVirtualKey(),
                       e->nativeModifiers(), e->text(), e->isAutoRepeat(), e->timestamp(), time});
    }
    void schedule(double deadline, double time) {
        timer.start(std::max(1, int(std::ceil((deadline - time) * 1000))));
    }
    void evaluate(double time) {
        const auto exact = bestExact(time);
        bool longer = false;
        double deadline = started;
        for (const auto &route : possible(pending, time))
            if (route.chord.keys.size() > pending.size()) {
                longer = true;
                deadline = std::max(deadline, started + route.window / 1000.0);
            }
        if (!exact.command.isEmpty() && !longer) {
            if (exact.behavior == "hold") {
                completed = exact;
                schedule(completedAt + exact.hold / 1000.0, time);
            } else
                fire(exact);
            return;
        }
        if (longer) {
            schedule(deadline, time);
            return;
        }
        flush("no-candidate");
    }
    void resolve(double time) {
        if (!valid || !valid()) {
            cancel();
            return;
        }
        if (!completed.command.isEmpty()) {
            if (time >= completedAt + completed.hold / 1000.0)
                fire(completed);
            else
                schedule(completedAt + completed.hold / 1000.0, time);
            return;
        }
        const auto exact = bestExact(time);
        if (time < latestDeadline()) {
            evaluate(time);
            return;
        }
        if (!exact.command.isEmpty()) {
            if (exact.behavior == "hold") {
                completed = exact;
                schedule(completedAt + exact.hold / 1000.0, time);
            } else
                fire(exact);
        } else
            flush("deadline");
    }
    void fire(Route route) {
        timer.stop();
        owned = pending;
        pending.clear();
        buffer.clear();
        candidates.clear();
        completed = {};
        focus = nullptr;
        if (valid && valid() && execute) {
            jogging = route.behavior == "jog";
            logEvent("keyboard.chord.recognized", {{"command", route.command},
                                                   {"behavior", route.behavior},
                                                   {"keys", route.chord.keys.size()},
                                                   {"window_ms", route.window},
                                                   {"first_to_last_ms", (completedAt - started) * 1000},
                                                   {"decision_ms", (now() - started) * 1000}});
            execute(route);
        }
    }
    void flush(const char *reason) {
        timer.stop();
        if(!buffer.isEmpty())logEvent("keyboard.chord.fallback",{{"reason",reason},
            {"keys",pending.size()},{"window_ms",(latestDeadline()-started)*1000},
            {"decision_ms",(now()-started)*1000}});
        auto saved = buffer;
        buffer.clear();
        pending.clear();
        candidates.clear();
        completed = {};
        focus = nullptr;
        if (replay && valid && valid())
            for (const auto &edge : saved)
                if (edge.target)
                    replay(edge);
    }
};
} // namespace Unbound
