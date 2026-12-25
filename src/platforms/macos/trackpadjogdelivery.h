// SPDX-License-Identifier: MIT
#pragma once
#include "speededitornativedispatchcontext.h"
#include "trackpadframejog.h"
#include "../../core/pagecontext.h"
#include <QApplication>
#include <QPointer>

namespace Unbound::MacTrackpadJogDelivery {
// Submit ordinary relative jog motion through Resolve's original native queue.
// The caller owns gesture activity and fractional motion; this boundary owns
// the current native context and the final admission checks.
inline bool editVisible() {
    static QPointer<QWidget> editPage;
    if(!editPage) {
        if(auto *main=resolveMainWindow())editPage=main->findChild<QWidget *>("WStackPage_Conform");
    }
    return editPage && editPage->isVisible();
}
inline QString send(int delta, TrackpadFrameJog *steps=nullptr) {
#if defined(__aarch64__)
    if(!delta || delta < -120 || delta > 120)return QStringLiteral("Jog delta is outside the preview range.");
    if(!qApp || QThread::currentThread()!=qApp->thread() || QCoreApplication::closingDown() || QThread::currentThread()->loopLevel()>1 ||
       qApp->applicationState()!=Qt::ApplicationActive || QApplication::activeModalWidget())
        return QStringLiteral("Resolve is not available for jogging.");
    if(!editVisible())return QStringLiteral("Open the Edit timeline to test native jog.");
    const auto &image=MacNativeImageVerification::supportedImage();
    if(!image.valid) {
        if (steps) return steps->move(delta);
        return TrackpadFrameJog{}.move(delta);
    }
    const auto &slide=image.slide;
    const auto context=MacSpeedEditorNativeDispatchContext::resolve(slide);
    if(!context.valid)return QString::fromLatin1(context.reason);
    if(!context.receiver)return QStringLiteral("No active native jog receiver.");
    int busy=0;
    reinterpret_cast<void (*)()>(slide+0x1012f0a34ULL)();
    {
        struct Exit {std::uintptr_t slide;~Exit(){reinterpret_cast<void (*)()>(slide+0x1012f0c40ULL)();}} exit{slide};
        const auto value=reinterpret_cast<void *(*)()>(slide+0x1012f0cd4ULL)();
        if(!value)return QStringLiteral("Native jog state is unavailable.");
        busy=reinterpret_cast<int (*)(void *)>(slide+0x1011b9600ULL)(value);
    }
    unsigned char blocked=0;
    if(busy || !MacNativeImageVerification::copyMemory(slide+0x11df75768ULL,&blocked,1) || (blocked&1))
        return QStringLiteral("Resolve is inhibiting native jog.");
    const auto finalContext=MacSpeedEditorNativeDispatchContext::resolve(slide);
    if(!finalContext.valid || finalContext.receiver!=context.receiver)return QStringLiteral("Native jog receiver changed.");
    // Original ARM64 ordinary jog payload: selector 557, signed delta,
    // coalescing enabled. Resolve owns the native queue and its consumer.
    try {
        reinterpret_cast<void (*)(void *,int,int,int)>(finalContext.entry)(
            reinterpret_cast<void *>(context.receiver),557,delta,1);
    } catch(...) {return QStringLiteral("Native queue submission failed.");}
    return {};
#else
    Q_UNUSED(delta);
    return QStringLiteral("Native jog is unavailable on this platform.");
#endif
}
}
