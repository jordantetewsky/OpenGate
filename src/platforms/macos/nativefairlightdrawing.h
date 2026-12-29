// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/diagnostics.h"
#include "nativefairlightlanebinding.h"
#include "nativepointerlease.h"
#include <QColor>
#include <QJsonArray>
#include <QSet>
#include <QWidget>
#include <atomic>

namespace Unbound::MacNativeFairlightDrawing {

// Trace distinct native fill submissions near a timeline or header row without
// polling the UI or accessing Qt widgets from the render thread.
inline void traceFill(std::uintptr_t call, float left, float top, float right, float bottom,
                      float red, float green, float blue, float alpha, bool guiThread) {
    static const bool enabled = qEnvironmentVariableIntValue("OPENGATE_FAIRLIGHT_PAINT_PROBE") == 1;
    if (!enabled || left < -1 || left > 5 || right - left < 120 || bottom - top < 12 ||
        !qIsFinite(top) || !qIsFinite(bottom)) return;
    static std::atomic<unsigned> samples{0};
    static thread_local QSet<quint64> signatures;
    if (samples.load(std::memory_order_relaxed) >= 80) return;
    const auto color = QColor::fromRgbF(qBound(0.f, red, 1.f), qBound(0.f, green, 1.f),
        qBound(0.f, blue, 1.f), qBound(0.f, alpha, 1.f));
    const auto signature = (quint64(call) << 32) | color.rgba();
    if (signatures.contains(signature)) return;
    signatures.insert(signature);
    if (samples.fetch_add(1, std::memory_order_relaxed) >= 80) return;
    logEvent("lane-color.fairlight.native-fill-trace",
        {{"call", QString::number(call, 16)}, {"rect", QJsonArray{left, top, right, bottom}},
         {"color", color.name(QColor::HexArgb)}, {"gui_thread", guiThread}});
}

// The wrapper frame also contains controls and can move independently of
// the GL render surface. Resolve geometry and repaint against the actual view.
inline QWidget *timelineView(QWidget *page) {
    if (!page) return nullptr;
    const auto binding = MacNativeFairlightLaneBinding::resolve();
    if (!binding) return nullptr;
    const auto host = page->findChild<QWidget *>("TimelineWidget");
    if (!host || !host->inherits("FLTimelineWidget")) return nullptr;
    using MacNativeImageVerification::copyMemory;
    std::uintptr_t view = 0, table = 0;
    if (copyMemory(std::uintptr_t(host) + 0x38, &view, sizeof(view)) &&
        copyMemory(view, &table, sizeof(table)) && table == binding->slide + binding->viewVtable)
        return reinterpret_cast<QWidget *>(view);
    for (auto *child : host->findChildren<QWidget *>())
        if (copyMemory(std::uintptr_t(child), &table, sizeof(table)) &&
            table == binding->slide + binding->viewVtable) return child;
    return nullptr;
}

enum class Damage { ClipGraphics, LaneBackground };

inline bool invalidate(QWidget *viewport, Damage damage) {
    if (!viewport) return false;
    const auto binding = MacNativeFairlightLaneBinding::resolve();
    if (!binding || (damage == Damage::ClipGraphics && !binding->clipPaint)) return false;
    using MacNativeImageVerification::copyMemory;
    const auto view = std::uintptr_t(viewport);
    std::uintptr_t table = 0, update = 0;
    const auto expectedUpdate = binding->update ? binding->slide + binding->update :
        std::uintptr_t(dlsym(RTLD_DEFAULT, "_ZN8BmdDavUI22UiGraphicsRenderWidget6UpdateEv"));
    if (!copyMemory(view, &table, sizeof(table)) || table != binding->slide + binding->viewVtable ||
        !expectedUpdate || !copyMemory(table + binding->updateSlot, &update, sizeof(update)) ||
        update != expectedUpdate)
        return false;
    // The resize path sets this byte before the next frame. The native
    // frame builder checks it before rebuilding the cached timeline background
    // and clears it after that pass. A normal QWidget update reuses the layer.
    constexpr std::uintptr_t clipGraphicsDirty = 0x181048;
    const auto offset = damage == Damage::LaneBackground ? binding->backgroundDirty : clipGraphicsDirty;
    quint8 dirty = 0;
    if (!copyMemory(view + offset, &dirty, sizeof(dirty)) || dirty > 1) return false;
    __atomic_store_n(reinterpret_cast<quint8 *>(view + offset), 1, __ATOMIC_RELEASE);
    using MarkDirty = void (*)(std::uintptr_t, unsigned);
    if (binding->markDirty) reinterpret_cast<MarkDirty>(binding->slide + binding->markDirty)(view, 1);
    reinterpret_cast<void (*)(std::uintptr_t)>(update)(view);
    // This exact view is the QWidget passed to the native update path. The
    // surrounding frame is a separate widget and cannot flush the GL view.
    if (viewport->isVisible()) viewport->repaint();
    return true;
}

// Scope the fill to the timeline entry's VClip. Fairlight can substitute a
// channel-specific clip during drawing, which has no document-model mapping.
class ClipScope {
  public:
    bool attached() const { return lease.hasLease(); }
    bool attach(const MacNativeFairlightLaneBinding::Binding &binding) {
        if (lease.hasLease()) return true;
        if (!binding.clipPaint) return false;
        original = reinterpret_cast<Draw>(binding.slide + binding.clipPaint->entry);
        return lease.acquire(binding.slide + binding.clipPaint->slot, std::uintptr_t(original),
            std::uintptr_t(draw)).ok();
    }

    bool release() { return lease.release().ok(); }
    static const void *clip() { return current; }

  private:
    using Draw = bool (*)(void *, const void *, const void *, const void *, const void *,
        const void *const *, const void *, const void *, unsigned, const void *, unsigned,
        const void *, const void *, const void *, bool, bool);
    static inline Draw original = nullptr;
    static inline thread_local const void *current = nullptr;
    NativePointerLease lease;

    static bool draw(void *self, const void *view, const void *bounds, const void *context,
                     const void *range, const void *const *entry, const void *state, const void *layout,
                     unsigned mode, const void *drawer, unsigned flags, const void *selection,
                     const void *colors, const void *options,
                     bool firstChannel, bool lastChannel) {
        struct Restore {
            const void *before;
            ~Restore() { current = before; }
        } restore{current};
        current = nullptr;
        if (entry && *entry)
            MacNativeImageVerification::copyMemory(std::uintptr_t(*entry) + 0x18, &current, sizeof(current));
        return original(self, view, bounds, context, range, entry, state, layout, mode, drawer,
            flags, selection, colors, options, firstChannel, lastChannel);
    }
};
} // namespace Unbound::MacNativeFairlightDrawing
