// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/platforms/macos/nativeimageverification.h"
#include "../../../src/platforms/macos/nativepointerlease.h"
#include "../../../src/core/diagnostics.h"
#include <QApplication>
#include <QColor>
#include <QJsonArray>
#include <QPointer>
#include <QRectF>
#include <QThread>
#include <QTimer>
#include <QWidget>
#include <array>
#include <atomic>
#include <dlfcn.h>

namespace Unbound {

// Observe Fairlight's native rectangle and GPU shape submissions. Draw calls
// pass through unchanged and samples are bounded to the disposable project.
class FairlightPaintProbe : public QObject {
  public:
    FairlightPaintProbe(QObject *parent, std::function<bool()> disposableProject)
        : QObject(parent), isDisposable(std::move(disposableProject)) {
        heartbeat.setInterval(180);
        connect(&heartbeat, &QTimer::timeout, this, [this] { tick(); });
        heartbeat.start();
    }

    ~FairlightPaintProbe() override {
        capture().enabled = false;
        shapes().enabled = false;
        if (lease.hasLease() && !lease.release().ok())
            logEvent("lane-color.fairlight.paint-probe.release-failed");
        if (shapeLease.hasLease() && !shapeLease.release().ok())
            logEvent("lane-color.fairlight.shape-probe.release-failed");
    }

  private:
    using Draw = void (*)(void *, const QRectF &, const QColor &, int, const QColor &, bool);
    using DrawShape = void (*)(void *, int, const void *, const void *, const void *,
                               int, int, unsigned, unsigned, unsigned);
    struct Shapes {
        std::atomic<DrawShape> original{nullptr};
        std::atomic<bool> enabled{false};
        std::uintptr_t slide = 0;
        std::atomic<unsigned> count{0};
        std::array<std::atomic<std::uint64_t>, 256> samples{};
        Shapes() {
            for (auto &sample : samples) sample.store(0, std::memory_order_relaxed);
        }
    };
    static Shapes &shapes() {
        static auto *value = new Shapes;
        return *value;
    }

    static void drawShape(void *renderer, int shader, const void *textures, const void *values,
                          const void *uniformBuffers, int primitive, int data,
                          unsigned first, unsigned count, unsigned instances) {
        auto &trace = shapes();
        const auto original = trace.original.load(std::memory_order_acquire);
        if (trace.enabled.load(std::memory_order_relaxed) &&
            trace.count.load(std::memory_order_relaxed) < trace.samples.size()) {
            const auto pc = reinterpret_cast<std::uintptr_t>(__builtin_return_address(0));
            if (pc >= trace.slide && pc - trace.slide < 0x105d208) {
                const auto index = trace.count.fetch_add(1, std::memory_order_relaxed);
                if (index < trace.samples.size())
                    trace.samples[index].store((std::uint64_t(std::uint32_t(shader)) << 32) |
                                               (pc - trace.slide), std::memory_order_release);
            }
        }
        original(renderer, shader, textures, values, uniformBuffers, primitive, data, first, count, instances);
    }
    struct Sample {
        QRectF rect;
        QRgb fill;
        std::uintptr_t caller;
    };
    struct Capture {
        std::atomic<Draw> original{nullptr};
        bool enabled = false;
        std::uintptr_t slide = 0;
        std::array<Sample, 160> samples{};
        std::size_t size = 0;
    };
    static Capture &capture() {
        static auto *value = new Capture;
        return *value;
    }

    static void draw(void *painter, const QRectF &rect, const QColor &fill, int borderWidth,
                     const QColor &border, bool crisp) {
        auto &trace = capture();
        const auto original = trace.original.load(std::memory_order_acquire);
        if (qApp && QThread::currentThread() == qApp->thread() && trace.enabled &&
            trace.size < trace.samples.size() && rect.width() >= 3 && rect.height() >= 3) {
            const auto pc = reinterpret_cast<std::uintptr_t>(__builtin_return_address(0));
            if (pc >= trace.slide && pc - trace.slide < 0x105d208)
                trace.samples[trace.size++] = {rect, fill.rgba(), pc - trace.slide};
        }
        original(painter, rect, fill, borderWidth, border, crisp);
    }

    bool bind() {
        constexpr auto rectangleSlot = 0x1b5cd78ULL;
        constexpr char symbol[] =
            "_ZN8BmdDavUI11UiStyleUtil8DrawRectINS_17UiGraphicsPainterEEEvPT_RK6QRectFRK6QColoriSA_b";
        for (uint32_t index = 0; index < _dyld_image_count(); ++index) {
            const auto path = QString::fromUtf8(_dyld_get_image_name(index));
            if (!path.endsWith("/Contents/Libraries/libFairlightPage.dylib")) continue;
            const auto image = MacNativeImageVerification::verifyImage(
                "a4ad42c46ddc6a6e0ebba382cf039c81fbb3945e6a8e9c36b8c0abef8f84c720", 32353584, index);
            if (!image.valid) return false;
            const auto original = reinterpret_cast<Draw>(dlsym(RTLD_DEFAULT, symbol));
            Dl_info module{};
            if (!original || !dladdr(reinterpret_cast<const void *>(draw), &module) ||
                !dlopen(module.dli_fname, RTLD_LAZY | RTLD_NOLOAD | RTLD_NODELETE)) return false;
            capture().slide = image.slide;
            capture().original.store(original, std::memory_order_release);
            bindShapes(image.slide);
            return lease.acquire(image.slide + rectangleSlot, reinterpret_cast<std::uintptr_t>(original),
                                 reinterpret_cast<std::uintptr_t>(draw)).ok();
        }
        return false;
    }

    void bindShapes(std::uintptr_t slide) {
        constexpr auto shapeSlot = 0x1c9e340ULL;
        constexpr char symbol[] =
            "_ZN8BmdDavUI16GraphicsRenderer15DrawCustomShapeEiRKNSt3__16vectorINS1_4pairINS1_12basic_stringIcNS1_11char_traitsIcEENS1_9allocatorIcEEEENS1_10shared_ptrINS_17UiGraphicsTextureEEEEENS7_ISD_EEEERKNS2_INS3_IS9_8QVariantEENS7_ISJ_EEEERKNS2_INS3_IS9_NSA_INS_26GraphicsShapeUniformBufferEEEEENS7_ISQ_EEEENS_25CustomBufferPrimitiveTypeENS_20CustomBufferDataTypeEjjj";
        const auto original = reinterpret_cast<DrawShape>(dlsym(RTLD_DEFAULT, symbol));
        if (!original) return;
        auto &trace = shapes();
        trace.slide = slide;
        trace.original.store(original, std::memory_order_release);
        const auto attached = shapeLease.acquire(slide + shapeSlot, reinterpret_cast<std::uintptr_t>(original),
                                                  reinterpret_cast<std::uintptr_t>(drawShape)).ok();
        trace.enabled.store(attached, std::memory_order_release);
        logEvent("lane-color.fairlight.shape-probe.bound", {{"attached", attached}});
    }

    void collectShapes(bool pageVisible) {
        if (!shapeLease.hasLease()) return;
        auto &trace = shapes();
        if (!pageVisible) trace.enabled = false;
        const auto count = qMin(trace.count.load(std::memory_order_acquire),
                                unsigned(trace.samples.size()));
        QJsonArray records;
        while (shapesReported < count) {
            const auto packed = trace.samples[shapesReported].load(std::memory_order_acquire);
            if (!packed) break;
            records.append(QJsonObject{{"caller", QString::number(std::uint32_t(packed), 16)},
                                       {"shader", int(packed >> 32)}});
            ++shapesReported;
        }
        if (!records.isEmpty())
            logEvent("lane-color.fairlight.shape-probe", {{"shapes", records}});
        if (!pageVisible || shapesReported == trace.samples.size()) {
            trace.enabled = false;
            if (!shapeLease.release().ok()) logEvent("lane-color.fairlight.shape-probe.release-failed");
        }
    }

    QWidget *fairlight() const {
        if (!isDisposable || !isDisposable()) return nullptr;
        for (auto window : QApplication::topLevelWidgets()) {
            if (window->objectName() != "UiMainWindow") continue;
            const auto page = window->findChild<QWidget *>("WStackPage_Audio");
            if (page && page->isVisible()) return page;
        }
        return nullptr;
    }

    void tick() {
        auto &trace = capture();
        if (trace.size) {
            QJsonArray samples;
            for (std::size_t index = 0; index < trace.size; ++index) {
                const auto &sample = trace.samples[index];
                const auto rect = sample.rect;
                samples.append(QJsonObject{
                    {"caller", QString::number(sample.caller, 16)},
                    {"color", QColor::fromRgba(sample.fill).name(QColor::HexArgb)},
                    {"rect", QJsonArray{rect.x(), rect.y(), rect.width(), rect.height()}}
                });
            }
            logEvent("lane-color.fairlight.paint-probe", {{"rectangles", samples}});
            trace.size = 0;
            ++batches;
        }

        const auto page = fairlight();
        collectShapes(page != nullptr);
        if (page && !attempted) {
            attempted = true;
            bound = bind();
            logEvent("lane-color.fairlight.paint-probe.bound", {{"attached", bound}});
        }
        trace.enabled = bound && page && batches < 8;
        if (bound && (!page || batches >= 8)) {
            bound = false;
            if (!lease.release().ok())
                logEvent("lane-color.fairlight.paint-probe.release-failed");
        }
    }

    std::function<bool()> isDisposable;
    QTimer heartbeat;
    NativePointerLease lease;
    NativePointerLease shapeLease;
    unsigned shapesReported = 0;
    int batches = 0;
    bool attempted = false;
    bool bound = false;
};

} // namespace Unbound
