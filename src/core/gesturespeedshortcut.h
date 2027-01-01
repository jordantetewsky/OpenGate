// SPDX-License-Identifier: MIT
#pragma once
#include "atomicjsonfile.h"
#include "gesturespeed.h"
#include "settingsprofile.h"
#include <QKeyEvent>
#include <QKeySequence>

namespace Unbound {
// One context-only binding per native preset. A press claimed during a
// gesture keeps its matching release even when the fingers lift first.
class GestureSpeedShortcut {
public:
    explicit GestureSpeedShortcut(QString path=settingsProfilePath("GestureSpeedKeys.json")):path(std::move(path)) {
        QFile file(this->path);
        if(!file.exists())return;
        if(!file.open(QIODevice::ReadOnly) || file.size()>65536){failed=true;return;}
        const auto object=QJsonDocument::fromJson(file.readAll()).object();
        failed=object["version"].toInt()!=1 || !object["presets"].isObject();
        if(!failed)presets=object["presets"].toObject();
    }
    static GestureSpeedShortcut &shared() {
        static GestureSpeedShortcut value;
        return value;
    }
    QKeySequence key(const QString &preset) const {
        return QKeySequence::fromString(presets.value(preset).toString(),QKeySequence::PortableText);
    }
    static bool valid(const QKeySequence &sequence) {
        if(sequence.isEmpty())return true;
        if(sequence.count()!=1)return false;
        const auto code=sequence[0]&~int(Qt::KeyboardModifierMask);
        return code && code!=Qt::Key_unknown && code!=Qt::Key_Escape &&
            code!=Qt::Key_Shift && code!=Qt::Key_Control && code!=Qt::Key_Meta && code!=Qt::Key_Alt;
    }
    bool save(const QString &preset,const QKeySequence &sequence) {
        if(failed || preset.isEmpty() || !valid(sequence))return false;
        auto next=presets;
        if(sequence.isEmpty())next.remove(preset);
        else next[preset]=sequence.toString(QKeySequence::PortableText);
        if(!QDir().mkpath(QFileInfo(path).absolutePath()) ||
           !AtomicJsonFile::write(path,{{"version",1},{"presets",next}}))return false;
        presets=next;
        return true;
    }
    bool handle(QKeyEvent &event,GestureSpeed::Action action,const QString &preset,const std::function<void()> &wheel={}) {
        const auto code=event.key();
        if(claimed && code==claimed) {
            if(event.type()==QEvent::KeyRelease && !event.isAutoRepeat())claimed=0;
            event.accept();
            return true;
        }
        if(action==GestureSpeed::Action::None || event.type()==QEvent::KeyRelease || preset.isEmpty())return false;
        const auto binding=key(preset);
        if(binding.isEmpty() || !valid(binding) || (binding[0]&~int(Qt::KeyboardModifierMask))!=code)return false;
        const int modifiers=binding[0]&int(Qt::KeyboardModifierMask);
        if(modifiers!=int(event.modifiers()))return false;
        if(event.type()==QEvent::KeyPress && !event.isAutoRepeat()) {
            claimed=code;
            if(wheel)wheel();
            else GestureSpeed::session().cycle(action);
        }
        event.accept();
        return true;
    }
    void deactivate(){claimed=0;}
private:
    QString path;
    QJsonObject presets;
    bool failed=false;
    int claimed=0;
};
}
