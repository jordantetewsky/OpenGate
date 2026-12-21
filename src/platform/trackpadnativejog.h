// SPDX-License-Identifier: MIT
#pragma once
#include <QtGlobal>
#include <QString>
#if defined(Q_OS_MAC) && defined(__arm64__)
#include "../platforms/macos/trackpadjogdelivery.h"
#endif

namespace Unbound {
inline QString trackpadNativeJogSend(int delta) {
#if defined(Q_OS_MAC) && defined(__arm64__)
    return MacTrackpadJogDelivery::send(delta);
#else
    Q_UNUSED(delta);
    return QStringLiteral("Native jog is unavailable on this platform.");
#endif
}
inline QString trackpadNativeJogReadiness() {
#if defined(Q_OS_MAC) && defined(__arm64__)
    const auto &image=MacNativeImageVerification::supportedImage();
    if(!image.valid)return QString::fromLatin1(image.status);
    const auto result=MacSpeedEditorNativeDispatchContext::resolve(image.slide);
    if(!result.valid)return QString::fromLatin1(result.reason);
    if(!result.receiver)return QStringLiteral("No active native jog receiver. Open a timeline first.");
    return QStringLiteral("Native jog queue verified. Motion delivery still requires a live test.");
#else
    return QStringLiteral("Native jog verification is unavailable on this platform.");
#endif
}
}
