// SPDX-License-Identifier: MIT
#pragma once
#include <QWidget>
#include <objc/message.h>
#include <objc/runtime.h>
namespace OpenGateTest {
inline bool nativeSurfaceClips(QWidget *widget) {
    if(!widget || !widget->testAttribute(Qt::WA_NativeWindow))return false;
    const auto view=reinterpret_cast<id>(widget->winId());
    return reinterpret_cast<bool (*)(id,SEL)>(objc_msgSend)(view,sel_registerName("clipsToBounds"));
}
}
