// SPDX-License-Identifier: MIT
#pragma once
#include "markerpaint.h"
#include "markerpaintstore.h"
#include "markercolorcommands.h"
#include "colordisplaysettings.h"
#include <QPaintEvent>
#include <QWidget>

namespace Unbound {
struct MarkerProjection {
    MarkerAnchor anchor;
    QRectF head;
    QString native;
    QRectF duration{};
    QRectF visibleDuration{};
    bool operator==(const MarkerProjection &other) const {
        return anchor.timeline==other.anchor.timeline && anchor.key()==other.anchor.key() &&
               head==other.head && native==other.native && duration==other.duration &&
               visibleDuration==other.visibleDuration;
    }
};
struct MarkerPresentation {
    QRect tracks;
    QRegion clips,playhead;
    QVector<MarkerProjection> markers;
    bool fairlight=false;
    bool fairlightLines=true;

    QSet<QString> markerKeys() const {
        QSet<QString> keys;
        for(const auto &marker:markers)keys.insert(marker.anchor.key());
        return keys;
    }
    std::optional<MarkerAnchor> addedMarker(const QSet<QString> &before,const QString &color) const {
        std::optional<MarkerAnchor> added;
        for(const auto &marker:markers) {
            if(before.contains(marker.anchor.key()))continue;
            if(!marker.native.isEmpty() && marker.native!=color)return {};
            if(added && added->key()!=marker.anchor.key())return {};
            added=marker.anchor;
        }
        return added;
    }
};

// A transparent child follows the existing presentation. Only marker pixels
// are damaged when the view changes. Native input and scene ownership stay put.
class MarkerPaintLayer : public QWidget {
public:
    explicit MarkerPaintLayer(QWidget *parent,MarkerPaintStore &records)
        :QWidget(parent),records(records) {
        setObjectName("openGateMarkerPaint");
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setFocusPolicy(Qt::NoFocus);
        hide();
    }
    void present(MarkerPresentation next,bool changed=false) {
        if(geometry()!=parentWidget()->rect())setGeometry(parentWidget()->rect());
        if(!changed && next.tracks==presentation.tracks && next.clips==presentation.clips &&
           next.fairlightLines==presentation.fairlightLines && next.markers==presentation.markers &&
           next.fairlight==presentation.fairlight) {
            if(next.playhead==presentation.playhead)return;
            const auto exposed=coverage.intersected(presentation.playhead).subtracted(next.playhead);
            const auto covered=damage.intersected(next.playhead);
            presentation.playhead=std::move(next.playhead);
            if(exposed.isEmpty() && covered.isEmpty())return;
            damage=coverage.subtracted(presentation.playhead)+heads;
            if(damage.isEmpty()){hide();return;}
            setMask(damage);
            if(isHidden()){show();raise();}
            if(!exposed.isEmpty())update(exposed);
            return;
        }
        const auto old=damage;
        damage={};
        heads={};
        presentation=std::move(next);
        for(const auto &marker:presentation.markers) {
            const auto record=paintFor(marker);
            if(!record)continue;
            if(!record->usesNativeHead()) {
                heads+=marker.head.toAlignedRect();
                heads+=marker.visibleDuration.toAlignedRect();
            }
            const auto line=style(*record);
            if(line.visible && marker.anchor.clip.isEmpty() && !marker.head.isEmpty())
                damage+=QRect(qRound(marker.head.center().x()-line.thickness*.5),presentation.tracks.top(),
                              line.thickness,presentation.tracks.height());
        }
        damage &= rect();
        coverage=damage;
        damage-=presentation.playhead;
        heads &= rect();
        damage+=heads;
        if(damage.isEmpty()){hide();return;}
        if(mask()!=damage)setMask(damage);
        if(isHidden()){show();raise();}
        update(old+damage);
    }
    std::optional<MarkerProjection> markerAt(QPoint global) const {
        const auto at=mapFromGlobal(global);
        for(const auto &marker:presentation.markers)
            if(marker.head.contains(at) || marker.visibleDuration.contains(at))return marker;
        return {};
    }
    void preview(const MarkerAnchor &anchor,const ColorPreset *paint) {
        if(paint)temporary=Preview{anchor,*paint};
        else temporary.reset();
        present(presentation,true);
    }
    bool updatePreview(const ColorPreset &paint) {
        if(!temporary)return false;
        temporary->paint=paint;
        present(presentation,true);
        return true;
    }
protected:
    void paintEvent(QPaintEvent *event) override {
        QPainter painter(this);
        painter.setClipRegion(event->region());
        const auto occluded=presentation.clips+presentation.playhead;
        const bool textures=ColorDisplaySettings::showTextures();
        for(const auto &marker:presentation.markers) {
            const auto record=paintFor(marker);
            if(!record)continue;
            auto line=style(*record);
            if(!marker.anchor.clip.isEmpty())line.visible=false;
            renderer.render(painter,record->paint,marker.head,presentation.tracks,line,occluded,textures,
                            !record->usesNativeHead(),marker.duration,marker.visibleDuration);
        }
    }
private:
    MarkerPaintStore &records;
    MarkerPresentation presentation;
    MarkerPaint renderer;
    struct Preview {MarkerAnchor anchor;ColorPreset paint;};
    std::optional<Preview> temporary;
    QRegion coverage,damage,heads;
    std::optional<MarkerPaintRecord> paintFor(const MarkerProjection &marker) {
        if(temporary && temporary->anchor.timeline==marker.anchor.timeline &&
           temporary->anchor.key()==marker.anchor.key()) {
            const auto *saved=records.find(marker.anchor,marker.native);
            return MarkerPaintRecord{temporary->paint,marker.native,saved?saved->line:MarkerLineOverrides{}};
        }
        if(const auto *record=records.find(marker.anchor,marker.native))return *record;
        if(presentation.fairlight || !marker.anchor.clip.isEmpty())return {};
        if(const auto stock=MarkerColorCommands::reference(marker.native))
            return MarkerPaintRecord{*stock,marker.native,{}};
        return {};
    }
    MarkerLine style(const MarkerPaintRecord &record) const {
        if(presentation.fairlight)return {presentation.fairlightLines,1,MarkerLine::Solid};
        const auto display=ColorDisplaySettings::shared();
        return record.line.resolve(display?display->markerLine():MarkerLine{});
    }
};
}
