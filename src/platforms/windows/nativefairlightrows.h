// SPDX-License-Identifier: MIT
#pragma once
#include "nativeedittrackidentity.h"
#include <QRect>
#include <QVector>
#include <QWidget>
#include <optional>

namespace Unbound::WindowsNativeFairlightRows {
struct Row {
    quintptr track = 0;
    QRect bounds;
    QString busKey;
    int audioIndex = -1;
    bool selected = false;
};

inline QWidget *controls(QWidget &origin) {
    for (auto widget = &origin; widget; widget = widget->parentWidget())
        if (widget->objectName() == "FL TrackControls" && widget->inherits("UiFLGLViewAdaptor")) return widget;
    return nullptr;
}

inline quintptr imageBase() {
    using WindowsNativeEditTrackIdentity::read;
    const auto base = quintptr(GetModuleHandleW(L"FairlightPage.dll"));
    IMAGE_DOS_HEADER dos{};
    IMAGE_NT_HEADERS64 pe{};
    if (!read(base, 0, dos) || dos.e_magic != IMAGE_DOS_SIGNATURE || dos.e_lfanew <= 0 ||
        dos.e_lfanew > 4096 || !read(base, dos.e_lfanew, pe) || pe.Signature != IMAGE_NT_SIGNATURE ||
        pe.FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64 || pe.FileHeader.TimeDateStamp != 0x6abca13b ||
        pe.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC ||
        pe.OptionalHeader.SizeOfImage != 0x3d23000 || pe.OptionalHeader.CheckSum != 0x1fcba22) return 0;
    return base;
}

inline QString busKey(int dspKind, int id) {
    if (id < 0) return {};
    switch (dspKind) {
    case 25: return QStringLiteral("fairlight-flexbus-") + QString::number(id);
    case 1: case 3: case 5: case 6: case 7:
        return QStringLiteral("fairlight-bus-%1-%2").arg(dspKind).arg(id);
    default: return {};
    }
}

inline void identify(Row &row, quintptr image) {
    using WindowsNativeEditTrackIdentity::read;
    quintptr table = 0, kind = 0, ordinal = 0, channel = 0;
    if (!read(row.track, 0, table) || !read(table, 0x1b8, kind)) return;
    const bool audio = table == image + 0x1879cf8 && kind == image + 0x7e58a0;
    const bool group = table == image + 0x186cf68 && kind == image + 0x7e0e70;
    const bool mixer = table == image + 0x18a1830 && kind == image + 0xb8aad0;
    if (!audio && !group && !mixer) return;
    using Getter = int (*)(quintptr);
    const int trackKind = reinterpret_cast<Getter>(kind)(row.track);
    if ((audio || group) && trackKind == 0 && read(table, 0x388, ordinal) &&
        ordinal == image + (audio ? 0x7d8e00 : 0x7dff20)) {
        row.audioIndex = reinterpret_cast<Getter>(ordinal)(row.track);
        return;
    }
    if ((!mixer && !(group && trackKind == 9)) || !read(table, 0x390, channel) ||
        channel != image + (group ? 0x7dffc0 : 0xb8ab20)) return;
    const auto dspKind = reinterpret_cast<int (*)(int)>(image + 0xb3f080)(trackKind);
    const auto id = reinterpret_cast<Getter>(channel)(row.track);
    row.busKey = busKey(dspKind, id);
}

inline std::optional<QVector<Row>> snapshot(const QPointer<QWidget> &widget) {
    using WindowsNativeEditTrackIdentity::read;
    const auto image = imageBase();
    if (!image || !qApp || QThread::currentThread() != qApp->thread() || !widget ||
        !widget->isVisible() || controls(*widget) != widget.data()) return {};
    quintptr type = 0, part = 0, delegate = 0;
    const auto view = quintptr(widget.data());
    if (!read(view, 0, type) || type != image + 0x12e0780 ||
        !read(view, 0xc0, part) || !read(part, 0, type)) return {};
    if (type == image + 0x12e0998) delegate = part;
    else if (type == image + 0x12e09f8) delegate = part - 0x10;
    else if (type == image + 0x12e0a70) delegate = part - 0x18;
    else if (type == image + 0x12e0a98) delegate = part - 0x30;
    struct Range { quintptr begin, end, capacity; } range{}, after{};
    if (!read(delegate, 0, type) || type != image + 0x12e0998 || !read(delegate, 0x48, range) ||
        range.end < range.begin || range.capacity < range.end || (range.end - range.begin) % sizeof(quintptr)) return {};
    const auto count = (range.end - range.begin) / sizeof(quintptr);
    if (count > 512) return {};
    QVector<Row> result;
    for (size_t i = 0; i < count; ++i) {
        quintptr pointer = 0;
        qint32 edges[4]{};
        quint8 flags[2]{};
        Row row;
        if (!read(range.begin, i * sizeof(quintptr), pointer) || !read(pointer, 0x110, row.track) ||
            !row.track || !read(pointer, 0x100, edges) || !read(pointer, 0x128, flags) ||
            flags[0] > 1 || flags[1] > 1) return {};
        if (flags[1] && edges[2] > edges[0] && edges[3] > edges[1])
            row.bounds = QRect(edges[0], edges[1], edges[2] - edges[0], edges[3] - edges[1]);
        row.selected = flags[0];
        identify(row, image);
        result.append(row);
    }
    quintptr current = 0;
    if (!widget || !read(view, 0xc0, current) || part != current || !read(delegate, 0x48, after) ||
        range.begin != after.begin || range.end != after.end || range.capacity != after.capacity) return {};
    return result;
}
} // namespace Unbound::WindowsNativeFairlightRows
