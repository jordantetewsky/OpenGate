// SPDX-License-Identifier: MIT
#pragma once
#include "nativefairlightclipidentity.h"
#include "../../core/clipcolorassignment.h"
#include <QMutex>
#include <QMutexLocker>

namespace Unbound {
// The renderer reads only the temporary paint and verified clip identities.
// No document metadata or native color changes are made while browsing.
class MacNativeFairlightClipPreview {
public:
    static void show(QWidget *page,const QVector<MacClipColor::Target> &targets,
                     const ColorPreset *paint) {
        auto &preview=state();
        {
            QMutexLocker lock(&preview.mutex);
            preview.clips.clear();
            preview.paint.reset();
            if (paint) {
                preview.paint=ClipColorAssignment{*paint,{}};
                for (const auto &target:targets) preview.clips.insert(target.weak,target.id);
            }
        }
        if (page) page->setProperty("openGateFairlightClipPaintRevision",
            page->property("openGateFairlightClipPaintRevision").toULongLong()+1);
    }
    static std::optional<ClipColorAssignment> forClip(const MacClipColor::Target &target) {
        auto &preview=state();
        QMutexLocker lock(&preview.mutex);
        if (preview.paint && preview.clips.contains(target.weak) &&
            preview.clips.value(target.weak)==target.id) return preview.paint;
        return {};
    }
private:
    static MacNativeFairlightClipPreview &state() {
        static MacNativeFairlightClipPreview current;
        return current;
    }
    QMutex mutex;
    QHash<quintptr,QString> clips;
    std::optional<ClipColorAssignment> paint;
};
}
