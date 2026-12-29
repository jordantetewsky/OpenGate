// SPDX-License-Identifier: MIT
#pragma once
#include "colorpresetmenu.h"
#include "clipcolorfallback.h"
#include "menutrackingcommand.h"

namespace Unbound {
// A native track choice sets Resolve's stock track color. Keep its target,
// history and inheritance in Resolve, independent of lane and clip paints.
class TrackColorPresetMenu : public QObject {
public:
    explicit TrackColorPresetMenu(QObject *parent)
        : QObject(parent), rows(this, "track-color.native-match.", "openGateTrackMatch_") {}

    void prepare(QMenu *menu, QWidget *origin, const ColorPalette *palette) {
        if (!origin || !palette) {
            rows.hide(menu);
            return;
        }
        QHash<QString,QPointer<QAction>> stock;
        for (auto *action : menu->actions()) {
            if (action->property("openGateCommandId").isValid()) continue;
            const auto name = label(action);
            for (const auto &item : clipColorStockReferences()) {
                if (name != item.first) continue;
                if (stock.contains(name)) stock[name].clear();
                else stock.insert(name, action);
            }
        }
        if (stock.size()!=clipColorStockReferences().size()) {
            rows.hide(menu);
            return;
        }
        if (revision!=palette->revision()) {
            revision=palette->revision();
            matches.clear();
            for (const auto &paint : palette->state().presets)
                if (paint.opaque()) matches.insert(paint.id, ClipColorFallback::nearest(paint));
        }
        rows.prepare(menu, *palette, {}, [stock, matches=matches](const ColorPreset &paint) {
            const auto action=stock.value(matches.value(paint.id));
            return action && action->isEnabled();
        }, [this, origin=QPointer<QWidget>(origin), menu=QPointer<QMenu>(menu), stock, matches=matches](QString id) {
            const auto name=matches.value(id);
            const auto action=stock.value(name);
            MenuTrackingCommand::queue(this, [origin, menu, action, name] {
                if (!origin || !origin->isVisible() || !menu || !action ||
                    !menu->actions().contains(action) || !action->isEnabled() || label(action)!=name) return;
                action->trigger();
            });
        });
        for (auto *action : menu->actions()) {
            const auto id=action->property("openGateCommandId").toString();
            if (!id.startsWith("track-color.native-match.")) continue;
            const auto preset=palette->find(id.mid(QStringLiteral("track-color.native-match.").size()));
            if (!preset) continue;
            const auto name=matches.value(preset->id);
            action->setCheckable(false);
            action->setText(name.isEmpty() ? preset->name : preset->name + "  →  " + name);
            action->setToolTip(name.isEmpty() ? "Choose an opaque color" : "Apply Resolve track color " + name);
        }
    }
private:
    ColorPresetMenu rows;
    quint64 revision=~quint64(0);
    QHash<QString,QString> matches;
    static QString label(QAction *action) {
        return action->text().remove('&').trimmed();
    }
};
}
