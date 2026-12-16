// SPDX-License-Identifier: MIT
#pragma once
#include "nativeimageverification.h"
#include "nativepointerlease.h"
#include <QWidget>

namespace Unbound::MacNativeFairlightDrawing {

// Follow the same view connection and dirty-then-update sequence used by
// Fairlight's native timeline updates.
inline bool invalidate(QWidget *page) {
    const auto image = MacNativeImageVerification::supportedFairlightImage();
    if (!page || !image.valid) return false;
    const auto host = page->findChild<QWidget *>("TimelineWidget");
    if (!host || std::uintptr_t(host->metaObject()) != image.slide + 0x1b5f010) return false;
    using MacNativeImageVerification::copyMemory;
    std::uintptr_t view = 0, table = 0, update = 0;
    if (!copyMemory(std::uintptr_t(host) + 0x38, &view, sizeof(view)) ||
        !copyMemory(view, &table, sizeof(table)) || table != image.slide + 0x1b75ed8 ||
        !copyMemory(table + 0x1e0, &update, sizeof(update)) || update != image.slide + 0x38e4c4)
        return false;
    // The native clip-display observer sets this byte when cached clip
    // graphics are invalidated. A QWidget update alone can reuse that cache.
    constexpr std::uintptr_t clipGraphicsDirty = 0x181048;
    quint8 dirty = 0;
    if (!copyMemory(view + clipGraphicsDirty, &dirty, sizeof(dirty)) || dirty > 1) return false;
    __atomic_store_n(reinterpret_cast<quint8 *>(view + clipGraphicsDirty), 1, __ATOMIC_RELEASE);
    using MarkDirty = void (*)(std::uintptr_t, unsigned);
    reinterpret_cast<MarkDirty>(image.slide + 0x338d80)(view, 1);
    reinterpret_cast<void (*)(std::uintptr_t)>(update)(view);
    return true;
}

// Scope a fill to the live VClip passed to EditList::drawClip. The draw call
// keeps its native clip reference alive until the scope exits.
class ClipScope {
  public:
    bool attach(std::uintptr_t slide) {
        if (lease.hasLease()) return true;
        original = reinterpret_cast<Draw>(slide + 0xb0ac3c);
        return lease.acquire(slide + 0x1befec8, std::uintptr_t(original),
            std::uintptr_t(draw)).ok();
    }

    bool release() { return lease.release().ok(); }
    static const void *clip() { return current; }

  private:
    using Draw = bool (*)(void *, unsigned, const void *, const void *, const void *const *,
        const void *, const void *, unsigned, bool, unsigned, const void *, const void *,
        unsigned, const void *, bool, bool);
    static inline Draw original = nullptr;
    static inline thread_local const void *current = nullptr;
    NativePointerLease lease;

    static bool draw(void *self, unsigned color, const void *drawer, const void *context,
                     const void *const *clip, const void *range, const void *geometry,
                     unsigned mode, bool drawBody, unsigned flags, const void *state,
                     const void *selection, unsigned style, const void *options,
                     bool firstChannel, bool lastChannel) {
        struct Restore {
            const void *before;
            ~Restore() { current = before; }
        } restore{current};
        current = clip ? *clip : nullptr;
        return original(self, color, drawer, context, clip, range, geometry, mode, drawBody,
            flags, state, selection, style, options, firstChannel, lastChannel);
    }
};
} // namespace Unbound::MacNativeFairlightDrawing
