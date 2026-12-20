// SPDX-License-Identifier: MIT
#pragma once
#include "nativefairlightprofile.h"
#include "windowsheaders.h"
#include <QtGlobal>
#include <limits>
#include <optional>

namespace Unbound::WindowsNativeImageIdentity {
template <typename T>
bool read(quintptr base, size_t offset, T &value) {
    if (!base || offset > std::numeric_limits<quintptr>::max() - base) return false;
    SIZE_T copied = 0;
    return ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void *>(base + offset),
                             &value, sizeof(value), &copied) && copied == sizeof(value);
}

inline std::optional<WindowsNativeLaneProfile::Image> identify(quintptr base) {
    IMAGE_DOS_HEADER dos{};
    IMAGE_NT_HEADERS64 pe{};
    if (!read(base, 0, dos) || dos.e_magic != IMAGE_DOS_SIGNATURE || dos.e_lfanew <= 0 ||
        dos.e_lfanew > 4096 || !read(base, dos.e_lfanew, pe) || pe.Signature != IMAGE_NT_SIGNATURE ||
        pe.FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64 || pe.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC)
        return {};
    return WindowsNativeLaneProfile::Image{
        pe.FileHeader.TimeDateStamp, pe.OptionalHeader.SizeOfImage, pe.OptionalHeader.CheckSum
    };
}

struct DocumentImage {
    quintptr base = 0;
    const WindowsNativeLaneProfile::Document *profile = nullptr;
    explicit operator bool() const { return profile != nullptr; }
};

inline DocumentImage document() {
    static const auto result = [] {
        const auto base = reinterpret_cast<quintptr>(GetModuleHandleW(nullptr));
        const auto id = identify(base);
        return DocumentImage{base, id ? WindowsNativeLaneProfile::document(*id) : nullptr};
    }();
    return result;
}
struct FairlightImage {
    quintptr base = 0;
    const WindowsNativeFairlightProfile::Profile *profile = nullptr;
    explicit operator bool() const { return profile != nullptr; }
};

inline FairlightImage fairlight() {
    const auto native = document();
    if (!native) return {};
    const auto base = quintptr(GetModuleHandleW(L"FairlightPage.dll"));
    const auto id = identify(base);
    if (!id) return {};
    using namespace WindowsNativeFairlightProfile;
    for (const auto *profile : {&studio2111, &studio2033, &studio2122, &studio2100, &studio2000,
                                &studio2112, &studio2104, &studio2120, &studio2121})
        if (profile->document == native.profile && profile->fairlight == *id) return {base, profile};
    return {};
}

} // namespace Unbound::WindowsNativeImageIdentity
