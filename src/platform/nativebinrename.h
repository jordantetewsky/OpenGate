// SPDX-License-Identifier: MIT
#pragma once
#include <QGraphicsScene>
#if defined(Q_OS_MAC) && defined(__arm64__)
#include "../platforms/macos/nativebinrename.h"
#endif

namespace Unbound {
inline bool nativeBinRename(const QGraphicsScene &scene)
{
#if defined(Q_OS_MAC) && defined(__arm64__)
    return scene.inherits("UiBin::UiBinScene") && MacNativeBinRename::editing(scene);
#else
    Q_UNUSED(scene)
    return false;
#endif
}
}
