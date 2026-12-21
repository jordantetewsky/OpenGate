// SPDX-License-Identifier: MIT
#pragma once
#include "speededitornativedispatchcontext.h"
#include "../../core/pagecontext.h"
#include <QApplication>

namespace Unbound::MacSpeedEditorKeyboardDelivery {
// Discrete native Speed Editor commands use the original verified queue. Both
// press and release are submitted in order, with native non-coalesced payloads.
inline QString invoke(const QString &id) {
    const QPair<QString,int> commands[]={{"smart-insert",308},{"append",309},{"ripple-overwrite",310},
        {"close-up",311},{"place-on-top",312},{"source-overwrite",313}};
    int selector=0;
    for(const auto &command:commands)if(id==command.first){selector=command.second;break;}
    if(!selector)return "Unknown Speed Editor editing command.";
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
        enqueue(receiver,selector,1,0);
        enqueue(receiver,selector,0,0);
    } catch(...) {return "Native Speed Editor queue submission failed.";}
    return {};
}
}
