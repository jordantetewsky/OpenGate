// SPDX-License-Identifier: MIT
#pragma once
#include <QApplication>
#include <QContextMenuEvent>
#include <QElapsedTimer>
#include <QMenu>
#include <QPointer>
#include <QSet>
#include <QTimer>
#include <functional>
#include "menuoverflowscroll.h"
namespace Unbound {
// Integrate native clip-color menus, retaining the originating widget across
// nested popup focus changes. No clip lookup, painting or command execution.
class NativeClipColorMenus : public QObject {
  public:
    using Prepare = std::function<void(QMenu *, QWidget *)>;
    using PrepareTrackContext = std::function<bool(QMenu &, QAction *, QWidget &, QPoint)>;
    NativeClipColorMenus(QObject *owner, Prepare prepare, Prepare prepareTrack = {},
                         PrepareTrackContext prepareTrackContext = {})
        : QObject(owner), prepare(std::move(prepare)), prepareTrack(std::move(prepareTrack)),
          prepareTrackContext(std::move(prepareTrackContext)) {
        origin = QApplication::focusWidget();
        qApp->installEventFilter(this);
        connect(qApp, &QApplication::focusChanged, this, [this](QWidget *, QWidget *next) {
            if (next && !qobject_cast<QMenu *>(next) && !QApplication::activePopupWidget())
                origin = next;
        });
    }
    ~NativeClipColorMenus() override {
        if (qApp)
            qApp->removeEventFilter(this);
    }
    void setTrackContext(PrepareTrackContext context) {
        prepareTrackContext = std::move(context);
        trackOrigin.clear();
        trackContextAge.invalidate();
    }
    static bool matches(QMenu *menu) {
        if (!menu || menu->property("openGateLanePicker").toBool())
            return false;
        const auto purpose = menuPurpose(menu);
        if (isTrackMenu(menu, purpose))
            return false;
        if (menu->objectName() == "markSetClipColor")
            return true;
        if (!purpose.isEmpty())
            return purpose == "clip color";
        // Retain late-populated unnamed clip palettes, but never use this
        // swatch-only fallback against a menu with a declared different scope.
        QSet<QString> names;
        for (auto action : menu->actions())
            names.insert(label(action->text()));
        return names.contains("orange") && names.contains("apricot") && names.contains("chocolate");
    }

  protected:
    bool eventFilter(QObject *object, QEvent *event) override {
        if (event->type() == QEvent::ContextMenu)
            if (auto widget = qobject_cast<QWidget *>(object))
                if (!qobject_cast<QMenu *>(widget) && contextEvent != event) {
                    const auto context = static_cast<QContextMenuEvent *>(event);
                    // Qt can clone a context event as it bubbles. A parent
                    // receiving that same mouse position is not a new track hit.
                    const bool bubbled = contextEvent && origin &&
                        context->reason() == QContextMenuEvent::Mouse &&
                        context->globalPos() == contextPoint && widget->isAncestorOf(origin);
                    if (!bubbled) {
                        contextEvent = event;
                        contextPoint = context->globalPos();
                        origin = widget;
                        if (prepareTrackContext) {
                            trackOrigin = context->reason() == QContextMenuEvent::Mouse ? widget : nullptr;
                            trackPoint = context->globalPos();
                            trackContextAge.start();
                        }
                        QTimer::singleShot(0, this, [this, event] {
                            if (contextEvent == event) contextEvent = nullptr;
                        });
                    }
                }
        if (event->type() != QEvent::Show)
            return false;
        auto menu = qobject_cast<QMenu *>(object);
        if (!menu)
            return false;
        if (!watched.contains(menu)) {
            watched.insert(menu);
            connect(menu, &QObject::destroyed, this, [this, menu] { watched.remove(menu); });
            connect(menu, &QMenu::aboutToShow, this, [this, menu] { refresh(menu); });
        }
        refresh(menu);
        // Native context menus can populate their actions in their Show handler.
        QPointer<QMenu> alive = menu;
        QTimer::singleShot(0, this, [this, alive] {
            if (alive && alive->isVisible())
                refresh(alive);
        });
        return false;
    }

  private:
    QPointer<QWidget> origin;
    QSet<QMenu *> watched;
    Prepare prepare, prepareTrack;
    PrepareTrackContext prepareTrackContext;
    QPointer<QWidget> trackOrigin;
    QPoint trackPoint;
    QElapsedTimer trackContextAge;
    const QEvent *contextEvent = nullptr;
    QPoint contextPoint;
    static QString label(QString text) {
        text.remove('&');
        return text.trimmed().toLower();
    }
    static QString menuPurpose(QMenu *menu) {
        // Some builders attach a separate native action to an unnamed menu.
        if (auto parent = qobject_cast<QMenu *>(menu->parentWidget()))
            for (auto action : parent->actions())
                if (action->menu() == menu && !label(action->text()).isEmpty())
                    return label(action->text());
        return label(menu->menuAction()->text());
    }
    static bool isTrackMenu(QMenu *menu, const QString &purpose) {
        return menu->objectName() == "changeTrackColor" || purpose == "track color" ||
               purpose == "change track color";
    }
    void refresh(QMenu *menu) {
        if (menu->property("openGateLanePicker").toBool()) {
            MenuOverflowScroll::refresh(menu);
            return;
        }
        if (prepareTrackContext && trackOrigin && !trackContextAge.hasExpired(1000)) {
            QAction *track = nullptr;
            for (auto action : menu->actions()) {
                if (!action->menu() || !isTrackMenu(action->menu(), label(action->text())))
                    continue;
                if (track) {
                    track = nullptr;
                    break;
                }
                track = action;
            }
            if (track || (!qobject_cast<QMenu *>(menu->parentWidget()) &&
                          !isTrackMenu(menu, menuPurpose(menu)) && !matches(menu))) {
                const auto source = trackOrigin;
                const auto handled = prepareTrackContext(*menu, track, *source, trackPoint);
                if (track || handled) trackOrigin.clear();
            }
        }
        if (prepareTrack && isTrackMenu(menu, menuPurpose(menu))) {
            prepareTrack(menu, origin);
            MenuOverflowScroll::refresh(menu);
            return;
        }
        if (matches(menu) && prepare) {
            prepare(menu, origin);
            MenuOverflowScroll::refresh(menu);
        }
    }
};
} // namespace Unbound
