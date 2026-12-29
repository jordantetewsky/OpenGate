// SPDX-License-Identifier: MIT
#pragma once
#include "nativecolordocumenttypes.h"
#include <QGraphicsScene>

namespace Unbound::MacNativeBinRename {
// UiBinScene::SetCurrentEditor and RemoveEditor write and clear this slot.
// The view can keep focus throughout. Only test for presence, never follow
// the editor pointer or read the contents of the name field.
inline bool editing(const QGraphicsScene &scene)
{
    using namespace MacNativeColorDocumentTypes;
    static const auto types = resolve();
    if (!types) return false;
    std::uintptr_t table = 0;
    switch (types->layout) {
    case Layout::Baseline:   table = 0x11d48d038; break;
    case Layout::Studio2122: table = 0x11d5a8020; break;
    case Layout::Studio2121: table = 0x11d573d00; break;
    case Layout::Studio2120: table = 0x11d571a30; break;
    case Layout::Studio2104: table = 0x11b722828; break;
    case Layout::Studio2100: table = 0x11b70c3c8; break;
    case Layout::Beta21:     table = 0x11b59c700; break;
    case Layout::Studio20:   return false;
    }
    const auto address = reinterpret_cast<std::uintptr_t>(&scene);
    std::uintptr_t actual = 0, editor = 0;
    using MacNativeImageVerification::copyMemory;
    return table && copyMemory(address, &actual, sizeof(actual)) &&
           actual == types->slide + table &&
           copyMemory(address + 0x188, &editor, sizeof(editor)) && editor != 0;
}
}
