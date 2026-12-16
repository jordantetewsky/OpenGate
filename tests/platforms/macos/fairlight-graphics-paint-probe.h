// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/platforms/macos/nativeimageverification.h"
#include "../../../src/platforms/macos/nativepointerlease.h"
#include "../../../src/core/diagnostics.h"
#include <QApplication>
#include <QJsonArray>
#include <QThread>
#include <QTimer>
#include <QWidget>
#include <array>
#include <cmath>
#include <dlfcn.h>
#include <mutex>

namespace Unbound {
// Sample Fairlight's GraphicsDrawer fill primitives at their native submission
// point. This probe is scoped to a test project and never modifies a draw call.
class FairlightGraphicsPaintProbe : public QObject {
  public:
    FairlightGraphicsPaintProbe(QObject *parent, std::function<bool()> active)
        : QObject(parent), active(std::move(active)) {
        timer.setInterval(180);
        connect(&timer, &QTimer::timeout, this, [this] { update(); });
        timer.start();
    }

    ~FairlightGraphicsPaintProbe() override {
        std::lock_guard<std::mutex> lock(state().mutex);
        state().enabled = false;
        release();
    }

  private:
    struct Edges { float left, top, right, bottom; };
    struct Color { float red, green, blue, alpha; };
    struct Point { float x, y; };
    using Rounded = void (*)(void *, const Edges *, int, const void *, const Color &, int, int);
    using Polygon = void (*)(void *, const Point *, int, const void *, const Color &);
    struct Sample {
        Edges bounds;
        Color fill;
        std::uintptr_t caller;
        int primitiveCount;
    };
    struct State {
        Rounded rounded = nullptr;
        Polygon polygon = nullptr;
        std::uintptr_t slide = 0;
        std::array<Sample, 256> samples;
        std::mutex mutex;
        std::size_t size = 0;
        bool enabled = false;
    };
    static State &state() {
        static auto *value = new State;
        return *value;
    }

    static bool canSample() {
        return state().enabled && state().size < state().samples.size();
    }

    static void record(const Edges &edges, const Color &color, std::uintptr_t pc, int count) {
        auto &trace = state();
        if (pc < trace.slide + 0xc8c834 || pc >= trace.slide + 0xc909c8 ||
            edges.right - edges.left < 8 || edges.bottom - edges.top < 8 ||
            !std::isfinite(edges.left) || !std::isfinite(edges.top) ||
            !std::isfinite(edges.right) || !std::isfinite(edges.bottom) ||
            !std::isfinite(color.red) || !std::isfinite(color.green) ||
            !std::isfinite(color.blue) || !std::isfinite(color.alpha)) return;
        trace.samples[trace.size++] = {edges, color, pc - trace.slide, count};
    }

    static void drawRounded(void *renderer, const Edges *boxes, int count, const void *pen,
                            const Color &fill, int radius, int corners) {
        {
            std::unique_lock<std::mutex> lock(state().mutex, std::try_to_lock);
            if (lock && canSample() && boxes && count == 1)
                record(*boxes, fill, std::uintptr_t(__builtin_return_address(0)), count);
        }
        state().rounded(renderer, boxes, count, pen, fill, radius, corners);
    }

    static void drawPolygon(void *renderer, const Point *points, int count, const void *pen,
                            const Color &fill) {
        if (std::unique_lock<std::mutex> lock(state().mutex, std::try_to_lock);
            lock && canSample() && points && count >= 4 && count <= 8) {
            Edges bounds{points[0].x, points[0].y, points[0].x, points[0].y};
            for (int i = 1; i < count; ++i) {
                bounds.left = qMin(bounds.left, points[i].x);
                bounds.top = qMin(bounds.top, points[i].y);
                bounds.right = qMax(bounds.right, points[i].x);
                bounds.bottom = qMax(bounds.bottom, points[i].y);
            }
            record(bounds, fill, std::uintptr_t(__builtin_return_address(0)), count);
        }
        state().polygon(renderer, points, count, pen, fill);
    }

    bool activePage() const {
        if (!active()) return false;
        for (auto window : QApplication::topLevelWidgets())
            if (window->objectName() == "UiMainWindow")
                if (auto page = window->findChild<QWidget *>("WStackPage_Audio"))
                    return page->isVisible();
        return false;
    }

    void attach() {
        auto &trace = state();
        const auto image = MacNativeImageVerification::supportedFairlightImage();
        if (!image.valid) return;
        Dl_info module{};
        if (!dladdr(reinterpret_cast<const void *>(drawRounded), &module) ||
            !dlopen(module.dli_fname, RTLD_LAZY | RTLD_NOLOAD | RTLD_NODELETE)) return;
        trace.slide = image.slide;
        trace.rounded = reinterpret_cast<Rounded>(dlsym(RTLD_DEFAULT,
            "_ZN8BmdDavUI16GraphicsRenderer19DrawRoundedRectsImpEPKNS_15UiGraphicsRectfEiRKNS_13UiGraphicsPenERKNS_16UiGraphicsColorfEiNS0_11CornerStyleE"));
        trace.polygon = reinterpret_cast<Polygon>(dlsym(RTLD_DEFAULT,
            "_ZN8BmdDavUI16GraphicsRenderer14DrawPolygonImpEPKNS_15UiVector2DPointIfEEiRKNS_13UiGraphicsPenERKNS_16UiGraphicsColorfE"));
        const auto bind = [image](NativePointerLease &lease, std::uintptr_t slot,
                                  auto original, auto sample) {
            return original && lease.acquire(image.slide + slot, std::uintptr_t(original),
                                             std::uintptr_t(sample)).ok();
        };
        const bool rounded = bind(roundedLease, 0x1c9e358, trace.rounded, drawRounded);
        const bool polygon = bind(polygonLease, 0x1c9e338, trace.polygon, drawPolygon);
        logEvent("lane-color.fairlight.graphics-probe.bound", {{"rounded", rounded}, {"polygon", polygon}});
    }

    void release() {
        for (auto lease : {&roundedLease, &polygonLease})
            if (lease->hasLease() && !lease->release().ok())
                logEvent("lane-color.fairlight.graphics-probe.release-failed");
    }

    void update() {
        auto &trace = state();
        std::lock_guard<std::mutex> lock(trace.mutex);
        if (trace.size) {
            QJsonArray samples;
            for (std::size_t i = 0; i < trace.size; ++i) {
                const auto &sample = trace.samples[i];
                const auto &r = sample.bounds;
                const auto &c = sample.fill;
                samples.append(QJsonObject{{"caller", QString::number(sample.caller, 16)},
                    {"edges", QJsonArray{r.left, r.top, r.right, r.bottom}},
                    {"rgba", QJsonArray{c.red, c.green, c.blue, c.alpha}},
                    {"primitives", sample.primitiveCount}});
            }
            logEvent("lane-color.fairlight.graphics-probe", {{"fills", samples}});
            trace.size = 0;
            ++batches;
        }
        if (!activePage() || batches >= 6) {
            trace.enabled = false;
            release();
            return;
        }
        // Lazy imports can remain unresolved until the first real draw.
        if (!attempted && ++visibleTicks >= 3) {
            attempted = true;
            attach();
        }
        trace.enabled = roundedLease.hasLease() || polygonLease.hasLease();
    }

    std::function<bool()> active;
    QTimer timer;
    NativePointerLease roundedLease, polygonLease;
    unsigned visibleTicks = 0, batches = 0;
    bool attempted = false;
};
} // namespace Unbound
