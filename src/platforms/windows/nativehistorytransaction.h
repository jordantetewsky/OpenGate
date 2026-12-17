// SPDX-License-Identifier: MIT
#pragma once
#include "nativeedittrackidentity.h"
#include <array>
#include <cstddef>
#include <cstring>
#include <functional>
#include <new>

namespace Unbound::WindowsNativeHistory {
struct UiActUpdates;

inline QObject *stack(WindowsNativeImageIdentity::DocumentImage native) {
    using WindowsNativeImageIdentity::read;
    if (!native || !qApp || QThread::currentThread() != qApp->thread()) return nullptr;
    const auto &profile = *native.profile;
    auto *object = reinterpret_cast<QObject *(*)()>(native.base + profile.historyGetter)();
    quintptr table = 0;
    return quintptr(object) == native.base + profile.historyObject && read(quintptr(object), 0, table) &&
        table == native.base + profile.historyTable && quintptr(object->metaObject()) == native.base + profile.historyMeta
        ? object : nullptr;
}

inline QObject *stack() {
    const auto native = WindowsNativeImageIdentity::document();
    return native.profile == &WindowsNativeLaneProfile::studio2111 ? stack(native) : nullptr;
}

// Resolve aborts an unfinished compound and disposes the native actions.
class Transaction {
  public:
    Q_DISABLE_COPY(Transaction)
    Transaction() = default;
    ~Transaction() { finish(); }

    bool begin(const QString &name, const QString &label) {
        if (begun) return false;
        const auto owner = stack();
        if (!owner) return false;
        using Construct = void (*)(void *, QObject *, const QString &, const QString &, bool);
        reinterpret_cast<Construct>(image() + 0x1127950)(storage.data(), owner, name, label, false);
        begun = true;
        quintptr actual = 0, compound = 0;
        using WindowsNativeEditTrackIdentity::read;
        return read(quintptr(storage.data()), 0, actual) && actual == quintptr(owner) &&
            read(quintptr(storage.data()), 8, compound) && compound;
    }

    bool commit() {
        if (!begun) return false;
        reinterpret_cast<void (*)(void *)>(image() + 0x10d9920)(storage.data());
        return storage[16] == std::byte{1};
    }

    void finish() {
        if (!begun) return;
        begun = false;
        reinterpret_cast<void (*)(void *)>(image() + 0x10d6110)(storage.data());
    }

  private:
    alignas(8) std::array<std::byte, 24> storage{};
    bool begun = false;
    static quintptr image() { return WindowsNativeEditTrackIdentity::supportedImageBase(); }
};

// MSVC inlines construction of UiCustomAction in the supported Resolve build.
// Match that sequence using its native allocator and base constructor, plus a
// real MSVC callable at the offset used by both the native Undo and Redo slots.
class Action {
  public:
    using Callback = std::function<void(UiActUpdates &)>;
    Q_DISABLE_COPY(Action)
    Action() = default;
    ~Action() {
        if (control) reinterpret_cast<void (*)(quintptr *)>(image() + 0xf13c40)(&control);
    }

    bool create(const QString &name, const QString &label, const Callback &callback) {
        static_assert(sizeof(Callback) == 64, "Native action requires the MSVC x64 callable layout");
        const auto base = image();
        if (!base || control || !callback || label.isEmpty() || !pin()) return false;
        void *const object = reinterpret_cast<void *(*)(size_t)>(base + 0xe9fde0)(0x78);
        if (!object) return false;
        using Construct = void *(*)(void *, const QString &, const QString &, quintptr);
        reinterpret_cast<Construct>(base + 0x131c120)(object, name, label, 0xd0);
        auto *const address = static_cast<std::byte *>(object);
        try {
            new (address + 0x38) Callback(callback);
        } catch (...) {
            reinterpret_cast<void (*)(void *)>(base + 0x131c4b0)(object);
            reinterpret_cast<void (*)(void *, size_t)>(base + 0xe9fe1c)(object, 0x78);
            return false;
        }
        const auto vtable = base + 0x7b168b8;
        std::memcpy(object, &vtable, sizeof(vtable));
        quintptr candidate = 0, owner = 0;
        quint64 count = 0;
        using WindowsNativeEditTrackIdentity::read;
        if (!read(quintptr(object), 0x18, candidate) || !read(candidate, 0, owner) ||
            owner != quintptr(object) || !read(candidate, 0x10, count) || count != 1) {
            reinterpret_cast<void (*)(void *, int)>(base + 0x112c1f0)(object, 1);
            return false;
        }
        reinterpret_cast<quint64 (*)(quintptr, quint64)>(base + 0x5777450)(candidate + 0x10, 0x100000001ULL);
        control = candidate;
        return true;
    }

    bool submit(QObject *owner) {
        if (!control || !owner || owner != stack()) return false;
        using Retain = quint64 (*)(quintptr, quint64);
        auto retained = control;
        reinterpret_cast<Retain>(image() + 0x5777450)(retained + 0x10, 0x100000001ULL);
        using Submit = bool (*)(QObject *, quintptr *);
        const bool done = reinterpret_cast<Submit>(image() + 0x10d7920)(owner, &retained);
        reinterpret_cast<void (*)(quintptr *)>(image() + 0xf13c40)(&retained);
        return done;
    }

  private:
    quintptr control = 0;
    static quintptr image() { return WindowsNativeEditTrackIdentity::supportedImageBase(); }
    static bool pin() {
        static const bool pinned = [] {
            HMODULE handle = nullptr;
            return GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                                      reinterpret_cast<LPCWSTR>(&pin), &handle) != 0;
        }();
        return pinned;
    }
};
} // namespace Unbound::WindowsNativeHistory
