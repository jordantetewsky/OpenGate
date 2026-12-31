// SPDX-License-Identifier: MIT
#pragma once
#include "../platform/nativecommandidentity.h"
#include "nativecommandmodel.h"
#include <QApplication>
#include <QDialog>
#include <QPointer>
#include <QSet>
#include <QThread>
#include <functional>

namespace Unbound {
// Runtime lookup borrows an existing editor. Creating a dialog while Resolve
// is activating can abort the host before its keyboard model is initialized.
class NativeCommandDescriptors {
public:
    using Command=NativeCommandIdentity::Command;
    // The keyboard catalog and the Edit timeline menu use different IDs for
    // these actions. Keep the saved identity for binding and diagnostics.
    static Command editTimelineTarget(Command command) {
        if(!command.context.id.isEmpty())return command;
        if(command.nativeId=="editTrim")command.nativeId="trimTrimMode";
        else if(command.nativeId=="editM2SplitClip")command.nativeId="timelineSplitClip";
        else if(command.nativeId=="editSelectClipsSelectAllAfter")command.nativeId="timelineSelectClipsForwardSelectAllAfter";
        else if(command.nativeId=="editSelectClipsSelectAllBefore")command.nativeId="timelineSelectClipsBackwardSelectAllBefore";
        return command;
    }
    enum class Status { Ready, Unavailable, WrongThread, InvalidRequest };
    struct Snapshot {
        QHash<QString,Command> commands;
        QSet<QString> missing;
        Status status=Status::Unavailable;
        QString reason;
        bool retryable=false;
    };
    using Factory=std::function<QDialog *(QString &)>;
    using Models=std::function<NativeCommandIdentity::Snapshot(QAbstractItemModel *)>;
    using Source=std::function<QAbstractItemModel *(QWidget *)>;
    using Editors=std::function<QList<QPointer<QDialog>>() >;
    explicit NativeCommandDescriptors(Factory factory={},
        Models models=NativeCommandIdentity::snapshot,Editors editors=existingEditors,Source source=nativeCommandModel)
        :create(std::move(factory)),load(std::move(models)),existing(std::move(editors)),source(std::move(source)) {}

    // Call at committed-profile publication/readiness, not from an input hook.
    // Returned values are pointer-free and remain safe after the editor closes.
    Snapshot capture(const QSet<QString> &requested) const {
        Snapshot out;
        if(!qApp || QThread::currentThread()!=qApp->thread()) {
            out.status=Status::WrongThread;out.reason="native-command-requires-gui-thread";return out;
        }
        if(requested.size()>32768 || requested.contains(QString())) {
            out.status=Status::InvalidRequest;out.reason="native-command-request-invalid";return out;
        }
        if(requested.isEmpty()){out.status=Status::Ready;return out;}
        if(!load || !existing || !source){out.reason="native-command-loader-unavailable";return out;}
        const auto borrowed=existing();
        if(borrowed.size()>1){out.reason="native-command-editor-ambiguous";return out;}
        if(borrowed.isEmpty() && !create) {
            // Plain IDs can be checked against an actual native menu action
            // at dispatch time. Qualified IDs need their real catalog context.
            for(const auto &id:requested) {
                if(id.contains('.'))out.missing.insert(id);
                else out.commands.insert(id,{id,id,{}});
            }
            out.status=Status::Ready;
            return out;
        }
        struct Owned {QPointer<QDialog> dialog;~Owned(){if(dialog)delete dialog.data();}} owned;
        QPointer<QDialog> editor;
        if(!borrowed.isEmpty())editor=borrowed.first();
        else {
            QString error;owned.dialog=create(error);editor=owned.dialog;
            if(!editor) {
                out.reason=error.isEmpty()?QString("native-command-editor-unavailable"):error;
                out.retryable=true;return out;
            }
        }
        if(!editor || editor->thread()!=qApp->thread()) {
            out.reason="native-command-editor-unavailable";out.retryable=true;return out;
        }
        const QPointer<QAbstractItemModel> model=source(editor);
        if(!model) {out.reason="native-command-model-not-ready";out.retryable=true;return out;}
        const auto captured=load(model);
        if(!editor || !model || !captured.status.isEmpty()) {
            out.reason=captured.status.isEmpty()?QString("native-command-model-changed"):captured.status;
            out.retryable=true;return out;
        }
        for(const auto &id:requested) {
            const auto command=captured.commands.value(id);
            if(command.id!=id || command.nativeId.isEmpty()) {out.missing.insert(id);continue;}
            out.commands.insert(id,command);
        }
        out.status=Status::Ready;
        return out;
    }
private:
    Factory create;Models load;Editors existing;Source source;
    static QList<QPointer<QDialog>> existingEditors() {
        QList<QPointer<QDialog>> result;
        for(auto widget:QApplication::allWidgets())if(widget->inherits("UiActionsEditorDialogImp"))
            if(auto dialog=qobject_cast<QDialog *>(widget))result.append(dialog);
        return result;
    }
};
}
