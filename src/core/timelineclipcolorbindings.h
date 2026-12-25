// SPDX-License-Identifier: MIT
#pragma once
#include "clipfillregionmap.h"
#include "cliplabelregions.h"
#include "colordisplaysettings.h"
#include "nativecommandactivity.h"
#include "timelineclipselection.h"
#include <QGraphicsObject>
#include <QGraphicsProxyWidget>
#include <QGraphicsView>
#include <QHash>
#include <QPointer>
#include <QSet>
#include <functional>
namespace Unbound {
// One native root view owns weak clip/color bindings and their scene geometry.
// No painter, project writer, command handler or second scene is owned here.
class TimelineClipColorBindings : public QObject {
  public:
    // Coalesce display damage only. This is not a project/Undo transaction.
    class RepaintBatch {
      public:
        explicit RepaintBatch(TimelineClipColorBindings *owner) : owner(owner) {
            if (owner)
                ++owner->batchDepth;
        }
        RepaintBatch(const RepaintBatch &) = delete;
        RepaintBatch &operator=(const RepaintBatch &) = delete;
        ~RepaintBatch() {
            if (owner)
                owner->finishBatch();
        }

      private:
        QPointer<TimelineClipColorBindings> owner;
    };
    ~TimelineClipColorBindings() override {
        if (auto activity = NativeCommandActivity::existing())
            activity->unsubscribe(activityToken);
    }
    static TimelineClipColorBindings *find(QGraphicsView *root) {
        return root ? dynamic_cast<TimelineClipColorBindings *>(root->findChild<QObject *>(
                          QStringLiteral("openGateClipColorBindings"), Qt::FindDirectChildrenOnly))
                    : nullptr;
    }
    static TimelineClipColorBindings *ensure(QGraphicsView *root) {
        if (auto existing = find(root))
            return existing;
        return new TimelineClipColorBindings(root);
    }
    bool apply(QGraphicsView *surface, QGraphicsObject *clip, QColor color) {
        if (!color.isValid() || !surface || !clip || clip->scene() != surface->scene() ||
            clip->graphicsEffect() || surface->graphicsEffect() ||
            surface->viewport()->graphicsEffect())
            return false;
        observeClip(clip);
        auto &entry = entries[clip];
        entry.clip = clip;
        entry.surface = surface;
        entry.color = color;
        entry.style.clear();
        changed();
        return true;
    }
    bool apply(QGraphicsView *surface, QGraphicsObject *clip, const ColorPreset &style) {
        return apply(surface, clip, QSharedPointer<const ColorPreset>::create(style));
    }
    bool apply(QGraphicsView *surface, QGraphicsObject *clip,
               QSharedPointer<const ColorPreset> style) {
        if (!style || !style->opaque())
            return false;
        if (!style->color.isValid() || !apply(surface, clip, style->color))
            return false;
        ensureStyledPaint();
        auto &entry = entries[clip];
        entry.style = style;
        entry.labelSize = {};
        return true;
    }
    bool preview(const QVector<TimelineClipSelection::Clip> &targets,const ColorPreset &style) {
        if(targets.isEmpty() || !style.opaque() || !style.color.isValid())return false;
        for(const auto &target:targets)
            if(!target.object || !target.surface || target.object->scene()!=target.surface->scene() ||
               target.object->graphicsEffect() || target.surface->graphicsEffect() ||
               target.surface->viewport()->graphicsEffect())return false;
        ensureStyledPaint();
        QHash<QGraphicsObject *,Entry> next;
        const auto definition=QSharedPointer<const ColorPreset>::create(style);
        for(const auto &target:targets) {
            observeClip(target.object);
            Entry entry;entry.clip=target.object;entry.surface=target.surface;entry.color=style.color;entry.style=definition;
            next.insert(target.object,entry);
        }
        auto damage=previewBounds(previews);damage+=previewBounds(next);
        previews=std::move(next);changed(damage);return true;
    }
    QList<QRectF> temporaryBounds() const { return previewBounds(previews); }
    void clearPreview(){if(!previews.isEmpty()){const auto damage=previewBounds(previews);previews.clear();changed(damage);}}
    QString presetId(QGraphicsObject *clip) const {
        const auto entry = entries.constFind(clip);
        if (entry != entries.cend() && entry->style)
            return entry->style->id;
        return {};
    }
    void restore(QGraphicsView *surface, QGraphicsObject *clip, const ColorPreset *paint) {
        const auto existing = entries.constFind(clip);
        if (existing == entries.cend() && !paint) return;
        if (existing != entries.cend() && paint && existing->surface == surface &&
            existing->style && *existing->style == *paint) return;
        if (!surface || !clip || clip->scene() != surface->scene()) return;
        if (paint && (!paint->opaque() || !paint->color.isValid() || clip->graphicsEffect() ||
                      surface->graphicsEffect() || surface->viewport()->graphicsEffect())) return;
        auto &entry = entries[clip];
        const auto oldBounds = entry.surface ? inRootScene(entry, clip->sceneBoundingRect()) : QRectF{};
        if (paint) {
            observeClip(clip);
            ensureStyledPaint();
            entry = {clip, surface, paint->color, QSharedPointer<const ColorPreset>::create(*paint)};
        }
        QList<QRectF> damage;
        if (!oldBounds.isEmpty()) damage.append(oldBounds);
        if (paint) {
            const auto bounds = inRootScene(entry, clip->sceneBoundingRect());
            if (!bounds.isEmpty() && bounds != oldBounds) damage.append(bounds);
        } else {
            entries.remove(clip);
        }
        if (!damage.isEmpty()) changed(damage);
    }
    int refreshDefinitions(const QVector<ColorPreset> &presets) {
        QHash<QString, const ColorPreset *> definitions;
        for (const auto &preset : presets)
            definitions.insert(preset.id, &preset);
        QHash<QString, QSharedPointer<const ColorPreset>> shared;
        int count = 0;
        for (auto &entry : entries) {
            if (!entry.clip || !entry.style)
                continue;
            const auto preset = definitions.value(entry.style->id);
            // Removed definitions retain their last assigned appearance. Alpha
            // remains unsupported by the native rendering trial.
            if (!preset || !preset->opaque() || *entry.style == *preset)
                continue;
            if (!shared.contains(preset->id))
                shared.insert(preset->id, QSharedPointer<const ColorPreset>::create(*preset));
            entry.style = shared.value(preset->id);
            entry.color = preset->color;
            // The native clip lives inside an embedded view. Root-only damage
            // can leave its proxy pixels cached with the preceding definition.
            entry.clip->update();
            ++count;
        }
        if (count)
            changed();
        return count;
    }
    void clear(const QSet<QGraphicsObject *> &selected = {}) {
        const auto before = entries.size();
        if (selected.isEmpty())
            entries.clear();
        else
            for (auto clip : selected)
                entries.remove(clip);
        if (before != entries.size())
            changed();
    }
    QVector<ClipFillRegion> regions(const QRectF &capture = {}) const {
        QVector<ClipFillRegion> result;
        QHash<QGraphicsView *, QRectF> exposures;
        const auto append=[&](Entry &entry) {
            if (entry.clip && entry.surface && entry.clip->isVisible() &&
                entry.clip->scene() == entry.surface->scene()) {
                const auto full = entry.clip->sceneBoundingRect();
                auto exposure = exposures.find(entry.surface);
                if (exposure == exposures.end())
                    exposure = exposures.insert(
                        entry.surface, entry.surface->mapToScene(entry.surface->viewport()->rect())
                                           .boundingRect());
                const auto exposed = full.intersected(exposure.value());
                if (exposed.isEmpty())
                    return;
                const auto bounds = inRootScene(entry, full), visible = inRootScene(entry, exposed);
                if (!bounds.isEmpty() && !visible.isEmpty() &&
                    (capture.isEmpty() || capture.intersects(visible))) {
                    ClipFillRegion region{bounds, entry.color, visible, entry.style};
                    region.graphicsIdentity = quintptr(entry.clip.data());
                    if (entry.style) {
                        if (entry.labelSize != full.size() || entry.labelEpoch != labelEpoch) {
                            entry.labels = clipLabelRegions(entry.clip);
                            entry.labelSize = full.size();
                            entry.labelEpoch = labelEpoch;
                        }
                        for (auto label : entry.labels)
                            region.labels.append(
                                inRootScene(entry, label.translated(full.topLeft())));
                    }
                    result.append(region);
                }
            }
        };
        for(auto it=entries.begin();it!=entries.end();++it)if(!previews.contains(it.key()))append(it.value());
        for(auto &entry:previews)append(entry);
        return result;
    }
    void subscribe(QObject *owner,std::function<void(const QList<QRectF> &)> changed) {
        if(owner && changed)listeners.append({owner,std::move(changed)});
    }
    quint64 revision() const {
        return version;
    }
    bool texturesEnabled() const {
        return !display || display->texturesEnabled();
    }

  private:
    struct Entry {
        QPointer<QGraphicsObject> clip;
        QPointer<QGraphicsView> surface;
        QColor color;
        QSharedPointer<const ColorPreset> style{};
        QSizeF labelSize{};
        QVector<QRectF> labels{};
        quint64 labelEpoch = 0;
    };
    struct Listener { QPointer<QObject> owner;std::function<void(const QList<QRectF> &)> changed; };
    QVector<Listener> listeners;
    QPointer<QGraphicsView> root;
    QPointer<ColorDisplaySettings> display;
    mutable QHash<QGraphicsObject *, Entry> entries,previews;
    QSet<QGraphicsObject *> observed;
    quint64 version = 0, activityToken = 0, labelEpoch = 1;
    int batchDepth = 0;
    bool pendingDamage = false;
    explicit TimelineClipColorBindings(QGraphicsView *root) : QObject(root), root(root) {
        setObjectName(QStringLiteral("openGateClipColorBindings"));
    }
    void ensureStyledPaint() {
        if(!display){display=ColorDisplaySettings::shared();if(display)display->subscribe(this,[this](bool){changed();});}
        if(!activityToken)if(auto activity=NativeCommandActivity::shared())
            activityToken=activity->subscribe(this,[this](const QString &){++labelEpoch;});
    }
    void observeClip(QGraphicsObject *clip) {
        if(observed.contains(clip))return;
        observed.insert(clip);
        connect(clip,&QObject::destroyed,this,[this,clip]{
            observed.remove(clip);
            const bool removed=entries.remove(clip)>0;
            if(previews.remove(clip) || removed)changed();
        });
    }
    QList<QRectF> previewBounds(const QHash<QGraphicsObject *,Entry> &values)const {
        QList<QRectF> result;
        for(const auto &entry:values)if(entry.clip && entry.surface){
            const auto bounds=inRootScene(entry,entry.clip->sceneBoundingRect());
            if(!bounds.isEmpty() && !result.contains(bounds))result.append(bounds);
        }
        return result;
    }
    void changed(const QList<QRectF> &damage={}) {
        if (batchDepth) {
            pendingDamage = true;
            return;
        }
        ++version;
        // A projected viewport may cover the native viewport entirely. Its
        // retained raster must receive assignment damage even if Qt suppresses
        // painting the covered native view. Keep native invalidation too.
        for(int i=listeners.size()-1;i>=0;--i)if(!listeners[i].owner)listeners.removeAt(i);
        const auto current=listeners;
        for(const auto &listener:current)if(listener.owner)listener.changed(damage);
        // QObject children can clear bindings during QWidget destruction,
        // after the graphics-view subclass and its viewport have gone away.
        if (auto view = qobject_cast<QGraphicsView *>(root.data())) {
            if (auto scene = view->scene()) {
                if(damage.isEmpty())scene->invalidate();
                else for(const auto &area:damage)scene->invalidate(area);
            }
            if (auto viewport = view->viewport()) {
                if(damage.isEmpty())viewport->update();
                else for(const auto &area:damage)viewport->update(view->viewportTransform().mapRect(area).toAlignedRect());
            }
        }
    }
    void finishBatch() {
        if (--batchDepth == 0 && pendingDamage) {
            pendingDamage = false;
            changed();
        }
    }
    QRectF inRootScene(const Entry &entry, QRectF bounds) const {
        if (!root)
            return {};
        auto surface = entry.surface.data();
        for (int depth = 0; surface && depth < 16; ++depth) {
            if (surface->scene() == root->scene())
                return bounds;
            bounds = surface->viewportTransform().mapRect(bounds);
            QWidget *host = surface;
            while (host && !host->graphicsProxyWidget())
                host = host->parentWidget();
            if (!host)
                return {};
            auto proxy = host->graphicsProxyWidget();
            bounds.translate(surface->viewport()->mapTo(host, QPoint()));
            bounds = proxy->mapRectToScene(bounds);
            if (proxy->scene() == root->scene())
                return bounds;
            const auto parents =
                proxy->scene() ? proxy->scene()->views() : QList<QGraphicsView *>();
            if (parents.size() != 1)
                return {};
            surface = parents.front();
        }
        return {};
    }
};
} // namespace Unbound
