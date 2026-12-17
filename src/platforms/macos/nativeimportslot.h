// SPDX-License-Identifier: MIT
#pragma once

#include "nativeimageverification.h"
#include <array>
#include <cstring>

namespace Unbound::MacNativeImportSlot {
// Only search dyld's import-pointer sections. A missing or ambiguous result
// cannot be leased. The pointer lease checks the expected value again.
inline std::uintptr_t find(uint32_t imageIndex, std::uintptr_t expected) {
    using MacNativeImageVerification::copyMemory;
    const auto image = std::uintptr_t(_dyld_get_image_header(imageIndex));
    mach_header_64 header{};
    if (!expected || !copyMemory(image, &header, sizeof(header)) ||
        header.magic != MH_MAGIC_64 || header.cputype != CPU_TYPE_ARM64 ||
        header.sizeofcmds > 65536) return 0;
    const auto slide = std::uintptr_t(_dyld_get_image_vmaddr_slide(imageIndex));
    QByteArray commands(int(header.sizeofcmds), Qt::Uninitialized);
    if (!copyMemory(image + sizeof(header), commands.data(), std::size_t(commands.size()))) return 0;

    std::uintptr_t match = 0;
    std::size_t position = 0;
    for (uint32_t index = 0; index < header.ncmds; ++index) {
        const auto remaining = std::size_t(commands.size()) - position;
        load_command command{};
        const auto *entry = commands.constData() + position;
        if (remaining < sizeof(command)) return 0;
        std::memcpy(&command, entry, sizeof(command));
        if (command.cmdsize < sizeof(command) || command.cmdsize > remaining) return 0;
        position += command.cmdsize;
        if (command.cmd != LC_SEGMENT_64) continue;

        segment_command_64 segment{};
        if (command.cmdsize < sizeof(segment)) return 0;
        std::memcpy(&segment, entry, sizeof(segment));
        if (segment.nsects > (command.cmdsize - sizeof(segment)) / sizeof(section_64)) return 0;
        for (uint32_t number = 0; number < segment.nsects; ++number) {
            section_64 section{};
            std::memcpy(&section, entry + sizeof(segment) + number * sizeof(section), sizeof(section));
            const auto type = section.flags & SECTION_TYPE;
            if (type != S_LAZY_SYMBOL_POINTERS && type != S_NON_LAZY_SYMBOL_POINTERS) continue;
            if (section.addr < segment.vmaddr || section.addr - segment.vmaddr > segment.vmsize ||
                section.size > segment.vmsize - (section.addr - segment.vmaddr) ||
                section.size > 65536 || section.size % sizeof(std::uintptr_t) ||
                section.addr > std::numeric_limits<std::uintptr_t>::max() - slide) return 0;
            const auto address = slide + std::uintptr_t(section.addr);
            if (address % alignof(std::uintptr_t)) return 0;
            if (!section.size) continue;
            std::array<std::uintptr_t, 65536 / sizeof(std::uintptr_t)> values{};
            if (!copyMemory(address, values.data(), std::size_t(section.size))) return 0;
            for (std::size_t slot = 0; slot < section.size / sizeof(std::uintptr_t); ++slot) {
                if (values[slot] != expected) continue;
                if (match) return 0;
                match = address + slot * sizeof(std::uintptr_t);
            }
        }
    }
    return match;
}
} // namespace Unbound::MacNativeImportSlot
