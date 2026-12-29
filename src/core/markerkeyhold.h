// SPDX-License-Identifier: MIT
#pragma once
#include "clipcolorselector.h"

namespace Unbound {
// Claim a marker shortcut on an eligible timeline. A tap or a
// completed picker owns the one commit.
class MarkerKeyHold {
public:
    std::function<ClipColorSelector *()> picker;
    std::function<QString(const QKeySequence &, const QString &)> shortcut;
    std::function<bool()> playing;
    std::function<bool(const MarkerColorSelection &,const ClipColorArc::Swatch &)> commit;
    std::function<void(const MarkerColorSelection &,const ColorPreset *)> preview;
    std::function<std::optional<int>(QWidget *)> playhead;
    std::function<std::optional<ColorPreset>(QWidget *)> currentPaint;
    MarkerKeyHold() {
        timer.setSingleShot(true);
        timer.setTimerType(Qt::PreciseTimer);
        timer.setInterval(150);
        QObject::connect(&timer,&QTimer::timeout,&timer,[this]{open();});
    }
    void cancel() {
        timer.stop();
        pending.reset();
        if(opened && ClipColorSelector::active()==opened && opened->pickingMarker())opened->cancel();
        opened=nullptr;
    }
    bool available() const {return selection(MarkerColorCommands::selectorId()).has_value();}
    bool openSelector() {
        const auto target=selection(MarkerColorCommands::selectorId());
        return target && picker()->openMarker(*target);
    }
    bool handle(QKeyEvent &event, const QKeySequence &sequence) {
        if(event.type()==QEvent::KeyRelease) {
            if(!key || event.key()!=key)return false;
            if(event.isAutoRepeat())return true;
            key=0;
            opened=nullptr;
            timer.stop();
            auto tap=std::move(pending);
            pending.reset();
            if(tap && tap->valid() && (!playing || !playing()))tap->commands.apply(tap->command);
            return true;
        }
        if(key && event.key()==key) {
            event.accept();
            return true;
        }
        if(key && event.type()==QEvent::KeyPress)cancel();
        if(!picker || !shortcut || event.isAutoRepeat() || ClipColorSelector::inputActive())return false;
        const auto page=currentWorkspacePage(resolveMainWindow());
        if(page!="edit" && page!="fairlight")return false;
        const auto command=shortcut(sequence,page);
        if(command.isEmpty())return false;
        auto target=selection(command);
        if(!target)return false;
        event.accept();
        if(event.type()==QEvent::KeyPress) {
            key=event.key();
            pending=std::move(target);
            timer.start();
        }
        return true;
    }
private:
    MarkerColorCommands commands;
    QTimer timer;
    int key=0;
    std::optional<MarkerColorSelection> pending;
    QPointer<ClipColorSelector> opened;
    std::optional<MarkerColorSelection> selection(QString command) const {
        if(!picker || !picker() || ClipColorSelector::inputActive() || (playing && playing()))return {};
        const auto page=currentWorkspacePage(resolveMainWindow());
        auto *focus=QApplication::focusWidget();
        auto *surface=MarkerColorSelection::timeline(focus,page);
        if(!surface)return {};
        if(command==MarkerColorCommands::selectorId())
            command=commands.available("markAddMarkerCurrentSelected")?"markAddMarkerCurrentSelected":"markAddMarkerBlue";
        if(!commands.available(command))return {};
        MarkerColorSelection target{surface,focus,page,command,commands,commit,preview,playhead,currentPaint};
        if(!target.valid())return {};
        return target;
    }
    void open() {
        if(!pending || !pending->valid() || (playing && playing())){cancel();return;}
        auto *selector=picker();
        if(!selector)return;
        if(ClipColorSelector::invokeHeld(key,[&]{return selector->openMarker(*pending);})) {
            opened=selector;
            pending.reset();
        }
    }
};
}
