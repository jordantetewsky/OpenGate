// SPDX-License-Identifier: MIT
#pragma once
#include "nativeimageverification.h"
#include <QImage>
#include <dlfcn.h>
#include <memory>

namespace Unbound::MacNativeFairlightPixmap {
// Use the exported graphics API from the loaded Resolve bundle. The Fairlight
// renderer and its private callbacks still require a verified image.
struct Rect { float left, top, right, bottom; };
struct Color { float red, green, blue, alpha; };
struct Pixmap {
    std::shared_ptr<void> storage;
    void *resource = nullptr;
};
static_assert(sizeof(Pixmap) == 24);

struct Api {
    using Create = Pixmap (*)(const QImage &, unsigned);
    using Draw = void (*)(void *, const Rect &, const Pixmap &, const Rect &, bool);
    using Fill = void (*)(void *, const Rect *, int, const void *, const Color &, int, int);
    Create create = nullptr;
    Draw draw = nullptr;
    Fill fill = nullptr;

    bool available() const { return create && draw && fill; }
};

inline Api exportedApi() {
    const auto executable = QString::fromUtf8(_dyld_get_image_name(0));
    const auto library = executable.section("/Contents/MacOS/", 0, 0)
        + "/Contents/Libraries/libBMDDavUI.dylib";
    const auto symbol = [&library](const char *name) -> void * {
        auto address = dlsym(RTLD_DEFAULT, name);
        Dl_info info{};
        if (!address || !dladdr(address, &info) || QString::fromUtf8(info.dli_fname) != library)
            return nullptr;
        return address;
    };
    return {
        reinterpret_cast<Api::Create>(symbol(
            "_ZN8BmdDavUI8UiPixmap9fromImageERK6QImage6QFlagsIN2Qt19ImageConversionFlagEE")),
        reinterpret_cast<Api::Draw>(symbol(
            "_ZN8BmdDavUI16GraphicsRenderer10DrawPixmapERKNS_15UiGraphicsRectfERKNS_8UiPixmapES3_b")),
        reinterpret_cast<Api::Fill>(symbol(
            "_ZN8BmdDavUI16GraphicsRenderer19DrawRoundedRectsImpEPKNS_15UiGraphicsRectfEiRKNS_13UiGraphicsPenERKNS_16UiGraphicsColorfEiNS0_11CornerStyleE"))
    };
}
inline Api api() {
    static Api loaded;
    if (!loaded.available()) loaded = exportedApi();
    return loaded;
}
} // namespace Unbound::MacNativeFairlightPixmap
