// SPDX-License-Identifier: MIT
#pragma once
#include "nativeimageverification.h"
#include <QImage>
#include <dlfcn.h>
#include <memory>

namespace Unbound::MacNativeFairlightPixmap {
// These ABIs are used only with the verified ARM64 BMDDavUI image.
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

inline Api api() {
    static const auto loaded = [] {
        for (uint32_t index = 0; index < _dyld_image_count(); ++index) {
            const auto path = QString::fromUtf8(_dyld_get_image_name(index));
            if (!path.endsWith("/Contents/Libraries/libBMDDavUI.dylib")) continue;
            const auto image = MacNativeImageVerification::verifyImage(
                "61db26ac5b0b489e075ca6c0c0b11c4894fb12d8b7bd7bca73c112a99677a5e2", 2517920, index);
            if (!image.valid) return Api{};
            return Api{
                reinterpret_cast<Api::Create>(image.slide + 0x42990),
                reinterpret_cast<Api::Draw>(image.slide + 0x61f38),
                reinterpret_cast<Api::Fill>(dlsym(RTLD_DEFAULT,
                    "_ZN8BmdDavUI16GraphicsRenderer19DrawRoundedRectsImpEPKNS_15UiGraphicsRectfEiRKNS_13UiGraphicsPenERKNS_16UiGraphicsColorfEiNS0_11CornerStyleE"))
            };
        }
        return Api{};
    }();
    return loaded;
}
} // namespace Unbound::MacNativeFairlightPixmap
