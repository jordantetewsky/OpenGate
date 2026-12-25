// SPDX-License-Identifier: MIT
#pragma once
#include "colorpalette.h"
#include "isolatednativeaction.h"
#include "menuactioncolorswatch.h"
#include "menuscrollablestylelease.h"
#include <QSharedPointer>
namespace Unbound {
// Present committed categories/swatches in an existing native menu. This owns
// only its added rows; assignment, commands and native check state live outside.
class ColorPresetMenu : public QObject {
  public:
    explicit ColorPresetMenu(QObject *owner, QString commandPrefix = "clip-color.timeline.preset.",
                             QString objectPrefix = "openGatePresetColor_")
        : QObject(owner), commandPrefix(std::move(commandPrefix)), objectPrefix(std::move(objectPrefix)) {}
    template <typename Heading, typename Swatch>
    static void addCategoryRows(const QVector<ColorPalette::Category> &categories,
                                const QVector<ColorPreset> &presets, int count,
                                Heading heading, Swatch swatch) {
        for (const auto &category : categories) {
            bool populated = false;
            for (int index = 0; index < count; ++index) {
                if (presets.at(index).category != category.id) continue;
                if (!populated) {
                    heading(category.name);
                    populated = true;
                }
                swatch(index);
            }
        }
    }
    ~ColorPresetMenu() override {
        for (const auto &entry : menus)
            dispose(entry);
    }
    void prepare(QMenu *menu, const ColorPalette &palette, const QString &selected,
                 std::function<bool(const ColorPreset &)> enabled,
                 std::function<void(QString)> invoke, bool documentBacked = false) {
        if (!menus.contains(menu)) {
            menus.insert(menu, {});
            menus[menu].scroll = QSharedPointer<MenuScrollableStyleLease>::create(menu);
            connect(menu, &QObject::destroyed, this, [this, menu] { dispose(menus.take(menu)); });
        }
        auto &entry = menus[menu];
        entry.invoke = std::move(invoke);
        bool intact = !entry.actions.isEmpty();
        for (auto action : entry.actions)
            intact &= action && menu->actions().contains(action);
        if (entry.revision != palette.revision() || !intact) {
            dispose(entry);
            entry.actions.clear();
            entry.colors.clear();
            entry.revision = palette.revision();
            entry.actions.append(menu->addSeparator());
            const auto &presets = palette.state().presets;
            addCategoryRows(palette.state().categories, presets, presets.size(),
                [&](const QString &name) { entry.actions.append(menu->addSection(name)); },
                [&](int index) {
                        const auto &preset = presets.at(index);
                        const auto id = preset.id;
                        auto action =
                            IsolatedNativeAction::create(preset.name, this, [this, menu, id] {
                                const auto callback = menus.value(menu).invoke;
                                if (callback)
                                    callback(id);
                            });
                        action->setCheckable(true);
                        action->setObjectName(objectPrefix + id);
                        action->setProperty("openGateCommandId", commandPrefix + id);
                        action->setToolTip(
                            preset.opaque()
                                ? "Development rendering trial; project saving and native Undo are "
                                  "not connected"
                                : "Translucent native clip rendering is not verified yet");
                        menu->addAction(action);
                        new MenuActionColorSwatch(menu, action, preset);
                        entry.actions.append(action);
                        entry.colors.insert(id, action);
                });
        }
        for (auto action : entry.actions)
            if (action)
                action->setVisible(true);
        if (!entry.colors.isEmpty())
            entry.scroll->acquire();
        for (auto it = entry.colors.cbegin(); it != entry.colors.cend(); ++it)
            if (it.value()) {
                const auto preset = palette.find(it.key());
                it.value()->setVisible(true);
                it.value()->setEnabled(preset && enabled && enabled(*preset));
                it.value()->setChecked(it.key() == selected);
                if (preset)
                    it.value()->setToolTip(!preset->opaque()
                        ? "Translucent native clip rendering is not verified yet"
                        : documentBacked ? "Apply this paint to the selected clips"
                                         : "Temporary rendering trial; project saving and native Undo are not connected");
            }
    }
    void hide(QMenu *menu) {
        const auto entry = menus.value(menu);
        for (auto action : entry.actions)
            if (action)
                action->setVisible(false);
        if (entry.scroll)
            entry.scroll->release();
    }

  private:
    QString commandPrefix, objectPrefix;
    struct Entry {
        quint64 revision = ~quint64(0);
        QVector<QPointer<QAction>> actions;
        QHash<QString, QPointer<QAction>> colors;
        std::function<void(QString)> invoke;
        QSharedPointer<MenuScrollableStyleLease> scroll;
    };
    QHash<QMenu *, Entry> menus;
    static void dispose(const Entry &entry) {
        if (entry.scroll)
            entry.scroll->release();
        for (auto action : entry.actions)
            if (action)
                delete action;
    }
};
} // namespace Unbound
