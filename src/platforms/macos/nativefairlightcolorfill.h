// SPDX-License-Identifier: MIT
#pragma once
#include "nativefairlightcolorimage.h"
#include "nativepointerlease.h"
#include <QApplication>
#include <QColor>
#include <QRectF>
#include <QThread>
#include <dlfcn.h>

namespace Unbound {
// Fairlight's mixer and track headers share a native fill function. Keep
// one lease on that slot, with disjoint callbacks for each surface.
class MacNativeFairlightColorFill {
  public:
    using Fill = void (*)(void *, const QRectF &, const QColor &);
    using Handler = bool (*)(Fill, std::uintptr_t, void *, const QRectF &, const QColor &);

    ~MacNativeFairlightColorFill() { detach(); }

    bool attach(Handler handler, std::uintptr_t slide) {
        if (registered) return registered == handler;
        auto &binding = state();
        auto &slot = binding.handlers[binding.handlers[0] ? 1 : 0];
        if (slot) return false;
        if (!binding.lease.hasLease()) {
            const auto stock = reinterpret_cast<Fill>(dlsym(RTLD_DEFAULT,
                "_ZN8BmdDavUI17UiGraphicsPainter8fillRectERK6QRectFRK6QColor"));
            Dl_info module{};
            if (!stock || !dladdr(reinterpret_cast<const void *>(dispatch), &module) ||
                !dlopen(module.dli_fname, RTLD_LAZY | RTLD_NOLOAD | RTLD_NODELETE)) return false;
            const auto fillSlot = MacNativeFairlightColorImage::importSlot(std::uintptr_t(stock));
            if (!fillSlot) return false;
            binding.original = stock;
            binding.slide = slide;
            if (!binding.lease.acquire(fillSlot,
                    std::uintptr_t(stock), std::uintptr_t(dispatch)).ok()) return false;
        }
        if (binding.slide != slide) return false;
        slot = registered = handler;
        return true;
    }

    bool detach() {
        if (!registered) return true;
        auto &binding = state();
        for (auto &handler : binding.handlers)
            if (handler == registered) handler = nullptr;
        registered = nullptr;
        return binding.handlers[0] || binding.handlers[1] || binding.lease.release().ok();
    }

    static void stock(void *painter, const QRectF &bounds, const QColor &color) {
        state().original(painter, bounds, color);
    }

  private:
    struct Binding {
        NativePointerLease lease;
        Handler handlers[2]{};
        Fill original = nullptr;
        std::uintptr_t slide = 0;
    };

    static Binding &state() {
        static auto *binding = new Binding;
        return *binding;
    }

    Handler registered = nullptr;
    static void dispatch(void *painter, const QRectF &bounds, const QColor &color) {
        auto &binding = state();
        if (qApp && QThread::currentThread() == qApp->thread()) {
            const auto address = std::uintptr_t(__builtin_return_address(0)) - binding.slide;
            for (auto handler : binding.handlers)
                if (handler && handler(binding.original, address, painter, bounds, color)) return;
        }
        binding.original(painter, bounds, color);
    }
};
} // namespace Unbound
