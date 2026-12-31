// SPDX-License-Identifier: MIT
#pragma once
#include "speededitornativedispatchcontext.h"
#include "../../core/pagecontext.h"
#include "../../core/speededitornativecommands.h"
#include <QApplication>

namespace Unbound::MacSpeedEditorKeyboardDelivery {
// Discrete native Speed Editor commands use the original verified queue. Both
// press and release are submitted in order, with native non-coalesced payloads.
inline QString submitTap(const SpeedEditorPhysicalKey &button) {
    if(!qApp || qApp->applicationState()!=Qt::ApplicationActive || QApplication::activeModalWidget() ||
       QApplication::activePopupWidget() || QCoreApplication::closingDown())return "Resolve is not available for Speed Editor commands.";
    const auto page=currentWorkspacePage(resolveMainWindow());
    if(page!="edit" && page!="cut")return "Open the Cut or Edit timeline first.";
    const auto &image=MacNativeImageVerification::supportedImage();
    if(!image.valid)return QString::fromLatin1(image.status);
    const auto context=MacSpeedEditorNativeDispatchContext::resolve(image.slide);
    if(!context.valid || !context.receiver)return context.valid?QString("No native Speed Editor receiver."):QString::fromLatin1(context.reason);
    const auto enqueue=reinterpret_cast<void (*)(void *,int,int,int)>(context.entry);
    auto *receiver=reinterpret_cast<void *>(context.receiver);
    try {
        if(button.operation) {
            enqueue(receiver,button.selector,button.operation,0);
            enqueue(receiver,306,button.operation,0);
        } else enqueue(receiver,button.selector,1,0);
        if(!button.operation || button.pairedOperationRelease())enqueue(receiver,button.selector,0,0);
    } catch(...) {return "Native Speed Editor queue submission failed.";}
    return {};
}
inline QString nativeTap(const QString &key) {
    for(const auto &button:speedEditorPhysicalKeys)
        if(key==QLatin1String(button.key))return submitTap(button);
    return "Unknown Speed Editor button.";
}
inline QString invoke(const QString &id) {
    const auto *command=SpeedEditorNativeCommands::find("speed-editor.native."+id);
    if(!command || command->lifecycle!=SpeedEditorNativeCommands::Lifecycle::PressRelease)
        return "Unknown Speed Editor editing command.";
    return nativeTap(command->key);
}
}
