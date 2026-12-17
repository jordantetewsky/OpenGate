// SPDX-License-Identifier: MIT
#pragma once
#include "nativefairlightrows.h"
#include <QImage>
#include <array>
#include <cstddef>
#include <memory>

namespace Unbound::WindowsFairlightGraphics {
struct Rect {
    float left, top, right, bottom;
    QRectF qt() const { return {left, top, right - left, bottom - top}; }
    static Rect from(QRectF rect) {
        return {float(rect.left()), float(rect.top()), float(rect.right()), float(rect.bottom())};
    }
};
struct Color { float red, green, blue, alpha; };
using Fill = void (*)(void *, const Rect &, const Color &);

class Slot {
  public:
    Slot() = default;
    Slot(const Slot &) = delete;
    Slot &operator=(const Slot &) = delete;
    ~Slot() {
        if (address) replace(address, callback, original);
    }

    bool attach(quintptr slot, quintptr expected, quintptr replacement) {
        if (address) return address == slot;
        if (!expected) return false;
        HMODULE self = nullptr;
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                                reinterpret_cast<LPCWSTR>(replacement), &self) ||
            !replace(slot, expected, replacement)) return false;
        address = slot;
        original = expected;
        callback = replacement;
        return true;
    }

  private:
    quintptr address = 0, original = 0, callback = 0;

    static bool replace(quintptr location, quintptr expected, quintptr value) {
        auto slot = reinterpret_cast<PVOID volatile *>(location);
        DWORD protection = 0, unused = 0;
        if (!VirtualProtect(reinterpret_cast<void *>(location), sizeof(void *), PAGE_READWRITE, &protection))
            return false;
        const auto previous = InterlockedCompareExchangePointer(slot, reinterpret_cast<void *>(value),
                                                                 reinterpret_cast<void *>(expected));
        VirtualProtect(reinterpret_cast<void *>(location), sizeof(void *), protection, &unused);
        return quintptr(previous) == expected;
    }
};

struct Pixmap {
    using Destroy = void (*)(void *);
    explicit Pixmap(Destroy destroy) : destroy(destroy) {}
    ~Pixmap() { destroy(storage.data()); }
    Pixmap(const Pixmap &) = delete;
    Pixmap &operator=(const Pixmap &) = delete;
    alignas(8) std::array<std::byte, 24> storage{};
    Destroy destroy;
};

inline HMODULE verifiedImage() {
    using WindowsNativeEditTrackIdentity::read;
    const auto image = GetModuleHandleW(L"BMDDavUI.dll");
    const auto base = quintptr(image);
    IMAGE_DOS_HEADER dos{};
    IMAGE_NT_HEADERS64 pe{};
    if (!read(base, 0, dos) || dos.e_magic != IMAGE_DOS_SIGNATURE || dos.e_lfanew <= 0 ||
        dos.e_lfanew > 4096 || !read(base, dos.e_lfanew, pe) || pe.Signature != IMAGE_NT_SIGNATURE ||
        pe.FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64 || pe.FileHeader.TimeDateStamp != 0x6a9e7b3e ||
        pe.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC ||
        pe.OptionalHeader.SizeOfImage != 0x2bb000 || pe.OptionalHeader.CheckSum != 0x2c637e) return nullptr;
    return image;
}

struct Api {
    using Create = void *(*)(void *, const QImage &, unsigned);
    using Draw = void (*)(void *, const Rect &, const void *, const Rect &, bool);
    using PainterDraw = void (*)(void *, const QRectF &, const void *, const QRectF &, bool);
    Fill fill = nullptr;
    Create create = nullptr;
    Pixmap::Destroy destroy = nullptr;
    Draw draw = nullptr;
    PainterDraw painterDraw = nullptr;

    std::shared_ptr<Pixmap> image(const QImage &source) const {
        if (!create || !destroy || source.isNull()) return {};
        auto result = std::make_shared<Pixmap>(destroy);
        create(result->storage.data(), source, 0);
        return result;
    }

    static Api load() {
        const auto image = verifiedImage();
        if (!image) return {};
        return {
            reinterpret_cast<Fill>(GetProcAddress(image, "?FillRect@GraphicsRenderer@BmdDavUI@@QEAAXAEBUUiGraphicsRectf@2@AEBUUiGraphicsColorf@2@@Z")),
            reinterpret_cast<Create>(GetProcAddress(image, "?fromImage@UiPixmap@BmdDavUI@@SA?AV12@AEBVQImage@@V?$QFlags@W4ImageConversionFlag@Qt@@@@@Z")),
            reinterpret_cast<Pixmap::Destroy>(GetProcAddress(image, "??1UiPixmap@BmdDavUI@@QEAA@XZ")),
            reinterpret_cast<Draw>(GetProcAddress(image, "?DrawPixmap@GraphicsRenderer@BmdDavUI@@QEAAXAEBUUiGraphicsRectf@2@AEBVUiPixmap@2@0_N@Z")),
            reinterpret_cast<PainterDraw>(GetProcAddress(image, "?drawPixmap@UiGraphicsPainter@BmdDavUI@@QEAAXAEBVQRectF@@AEBVUiPixmap@2@0_N@Z"))
        };
    }
};
} // namespace Unbound::WindowsFairlightGraphics
