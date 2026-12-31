// SPDX-License-Identifier: MIT
#pragma once
#include "markerpaint.h"
#include "markertext.h"
#include "markerpaintstore.h"
#include "markerpaintaudit.h"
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
    std::optional<MarkerAnchor> paintSource{};
    MarkerText text{};
    int frameCount=1;
    QString endTime{};
    QColor swatch{};
    bool selected=false;
    bool floatingGlyph=false;
    QRectF labelBounds() const {
        if(duration.isEmpty() || (text.name.isEmpty() && text.notes.isEmpty()))return {};
        // The projected range already starts and ends at the handle edges.
        const auto inset=qMin(2.,duration.width()*.05);
        return visibleDuration.intersected(duration.adjusted(inset,1,-inset,-1));
    }
    static MarkerProjection fromBounds(MarkerAnchor anchor,QString native,QRectF full,QRect visible,qreal scale) {
        MarkerProjection marker{std::move(anchor),{},std::move(native)};
        if(full.isEmpty() || visible.isEmpty())return marker;
        const qreal height=qMin(full.height(),16*scale);
        const qreal width=qMin(full.width(),height*.8);
        const bool range=full.width()>full.height()*2;
        const auto left=range?full.left():full.center().x()-width*.5;
        const QRectF head(left,full.bottom()-height,width,height);
        if(visible.contains(head.center().toPoint()))marker.head=head;
        if(range) {
            marker.duration=full;
            marker.visibleDuration=visible;
        }
        return marker;
    }
    void translatePreview(int dx,const QRect &tracks) {
        head.translate(dx,0);
        if(duration.isEmpty())return;
        duration.translate(dx,0);
        visibleDuration=duration.intersected(QRectF(tracks.left(),duration.top(),tracks.width(),duration.height()));
    }
    MarkerSpan span() const {return {head,duration,visibleDuration};}
    bool operator==(const MarkerProjection &other) const {
        return anchor.timeline==other.anchor.timeline && anchor.key()==other.anchor.key() &&
               head==other.head && native==other.native && duration==other.duration &&
               visibleDuration==other.visibleDuration && text==other.text && frameCount==other.frameCount &&
               endTime==other.endTime && swatch==other.swatch && selected==other.selected &&
               floatingGlyph==other.floatingGlyph &&
               paintSource.has_value()==other.paintSource.has_value() &&
               (!paintSource || paintSource->key()==other.paintSource->key());
    }
};
struct MarkerPresentation {
    QRect tracks;
    QRegion clips,playhead;
    QRegion scrollbars;
    QVector<MarkerProjection> markers;
    bool fairlight=false;
    bool fairlightLines=true;

    QSet<QString> markerKeys() const {
        QSet<QString> keys;
        for(const auto &marker:markers)keys.insert(marker.anchor.key());
        return keys;
    }
    // While Resolve is editing, the document still owns the paint at the
    // original frame. Resolve each destination against that frame exactly once.
    void previewRuler(const RulerMarkerChanges &change) {
        if(change.moves.isEmpty())return;
        QHash<qint64,qint64> owners;
        for(auto it=change.moves.cbegin();it!=change.moves.cend();++it)owners.insert(it.value(),it.key());
        for(auto &marker:markers) {
            if(!marker.anchor.clip.isEmpty() || !owners.contains(marker.anchor.frame))continue;
            marker.paintSource=MarkerAnchor{marker.anchor.timeline,{},owners.value(marker.anchor.frame)};
        }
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
    enum class CursorClip {WidgetMask,PaintOnly};
    explicit MarkerPaintLayer(QWidget *parent,MarkerPaintStore &records,MarkerPaintAudit *audit=nullptr,
                              CursorClip clip=CursorClip::WidgetMask)
        :QWidget(parent),cursorClip(clip),records(records),audit(audit) {
        setObjectName("openGateMarkerPaint");
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setFocusPolicy(Qt::NoFocus);
        hide();
    }
    void movePlayhead(QRegion next) {
        if(next==presentation.playhead)return;
        const auto changed=presentation.playhead.xored(next);
        presentation.playhead=std::move(next);
        if(!changed.intersects(coverage) && !changed.intersects(foreground) && !changed.intersects(highlights))return;
        refreshMask(changed);
    }
    void setPreviewOrder(bool notesFirst) { previewNotesFirst=notesFirst; }
    void present(MarkerPresentation next,bool changed=false) {
        if(geometry()!=parentWidget()->rect())setGeometry(parentWidget()->rect());
        if(!changed && next.tracks==presentation.tracks && next.clips==presentation.clips &&
           next.scrollbars==presentation.scrollbars &&
           next.fairlightLines==presentation.fairlightLines && next.markers==presentation.markers &&
           next.fairlight==presentation.fairlight) {
            movePlayhead(std::move(next.playhead));
            return;
        }
        const auto old=damage;
        damage={};
        foreground={};
        highlights={};
        presentation=std::move(next);
        for(const auto &marker:presentation.markers) {
            foreground+=marker.labelBounds().toAlignedRect();
            if(marker.selected)highlights+=selectionBounds(marker);
            const auto record=paintFor(marker);
            if(!record)continue;
            const auto span=marker.span();
            if(marker.floatingGlyph || !record->usesNativeHead()) {
                foreground+=marker.head.toAlignedRect();
                foreground+=marker.visibleDuration.toAlignedRect();
                if(!marker.visibleDuration.isEmpty()) {
                    if(marker.visibleDuration.left()<=marker.duration.left()+.5)
                        foreground+=span.handle(0).toAlignedRect();
                    if(marker.visibleDuration.right()>=marker.duration.right()-.5)
                        foreground+=span.handle(1).toAlignedRect();
                }
            }
            if(!marker.anchor.clip.isEmpty())continue;
            const auto line=style(*record);
            if(line.tint && line.opacity>0)
                damage+=QRegion(span.tintBounds(presentation.tracks).toAlignedRect()).subtracted(presentation.clips);
            span.strokes(presentation.tracks,line,[&](const QRect &rect,int){
                if(line.layer==MarkerLine::AbovePlayhead)foreground+=rect;
                else if(line.layer==MarkerLine::BehindClips)damage+=QRegion(rect).subtracted(presentation.clips);
                else damage+=rect;
            });
        }
        const QRect rulerClip(presentation.tracks.left(),0,presentation.tracks.width(),height());
        if(!presentation.tracks.isEmpty())foreground&=rulerClip;
        damage &= rect();
        damage-=presentation.scrollbars;
        coverage=damage;
        if(cursorClip==CursorClip::WidgetMask)damage-=presentation.playhead;
        foreground &= rect();
        damage+=foreground+highlights;
        damage-=presentation.scrollbars;
        if(audit)for(const auto &marker:presentation.markers) {
            if(!audit->matches(marker.anchor))continue;
            QRegion expected;
            const auto saved=records.find(marker.anchor,marker.native);
            if(saved && !saved->usesNativeHead()) {
                expected+=marker.head.toAlignedRect();
                expected+=marker.visibleDuration.toAlignedRect();
            }
            if(saved && marker.anchor.clip.isEmpty())
                marker.span().strokes(presentation.tracks,style(*saved),[&](const QRect &rect,int){expected+=rect;});
            audit->projected(expected.intersected(damage));
            break;
        }
        const auto exposed=old.subtracted(damage);
        if(!exposed.isEmpty())parentWidget()->update(exposed);
        if(damage.isEmpty()){hide();return;}
        if(mask()!=damage)setMask(damage);
        reveal();
        update(damage);
    }
    std::optional<MarkerProjection> markerAt(QPoint global) const {
        const auto at=mapFromGlobal(global);
        if(!presentation.tracks.isEmpty() &&
           (at.x()<presentation.tracks.left() || at.x()>presentation.tracks.right()))return {};
        for(const auto &marker:presentation.markers)
            if(marker.head.contains(at))return marker;
        for(const auto &marker:presentation.markers)
            if(marker.visibleDuration.contains(at))return marker;
        return {};
    }
    const MarkerPresentation &current() const {return presentation;}
    void selectRuler(const QString &timeline,const QSet<qint64> &frames) {
        QRegion changed;
        for(auto &marker:presentation.markers) {
            const bool selected=marker.anchor.clip.isEmpty() && marker.anchor.timeline==timeline &&
                                frames.contains(marker.anchor.frame);
            if(marker.selected==selected)continue;
            marker.selected=selected;
            const auto bounds=selectionBounds(marker);
            changed+=bounds;
            if(selected)highlights+=bounds;
            else highlights-=bounds;
        }
        if(changed.isEmpty())return;
        refreshMask(changed);
    }
    void helpText(const MarkerAnchor &anchor,const MarkerText &text) {
        for(auto &marker:presentation.markers) {
            if(marker.anchor.timeline!=anchor.timeline || marker.anchor.key()!=anchor.key())continue;
            if(marker.text==text)return;
            marker.text=text;
            const auto band=marker.labelBounds().toAlignedRect();
            if(!band.isEmpty())present(presentation,true);
            return;
        }
    }
    ColorPreset boxPaint(const MarkerProjection &marker) {
        const auto record=paintFor(marker);
        return record?record->paint:MarkerColorCommands::unknown();
    }
    QColor accent(const MarkerProjection &marker) {
        const auto record=paintFor(marker);
        if(!record)return QColor(140,144,152);
        return record->paint.stops.isEmpty()?record->paint.color:record->paint.stops.first().color;
    }
    std::optional<int> playheadX() const {
        const auto visible=presentation.playhead.intersected(presentation.tracks);
        if(visible.isEmpty())return {};
        return visible.boundingRect().center().x();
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
            if(!marker.anchor.clip.isEmpty() || marker.duration.isEmpty())continue;
            const auto record=paintFor(marker);
            if(!record)continue;
            const auto line=style(*record);
            if(line.tint)renderer.tint(painter,record->paint,marker.span(),presentation.tracks,line.opacity,occluded);
        }
        for(int depth=MarkerLine::BehindClips;depth<=MarkerLine::AbovePlayhead;++depth) {
            for(const auto &marker:presentation.markers) {
                if(!marker.anchor.clip.isEmpty())continue;
                const auto record=paintFor(marker);
                if(!record)continue;
                const auto line=style(*record);
                if(line.layer!=depth || !line.visible)continue;
                const QRegion blocked=depth==MarkerLine::BehindClips?occluded:
                                     depth==MarkerLine::AboveClips?presentation.playhead:QRegion{};
                renderer.strokes(painter,record->paint,marker.span(),presentation.tracks,line,blocked);
            }
        }
        for(const auto &marker:presentation.markers) {
            painter.setClipRegion(marker.duration.isEmpty()?event->region():event->region().subtracted(presentation.playhead));
            if(!presentation.tracks.isEmpty())
                painter.setClipRect(QRect(presentation.tracks.left(),0,presentation.tracks.width(),height()),Qt::IntersectClip);
            const auto record=paintFor(marker);
            if(record && (marker.floatingGlyph || !record->usesNativeHead()))
                renderer.glyph(painter,record->paint,marker.span(),textures);
            if(!marker.duration.isEmpty())marker.text.drawBand(painter,marker.labelBounds(),previewNotesFirst);
            if(marker.selected)renderer.highlight(painter,marker.span());
        }
        if(audit)audit->painted(event->region());
    }
private:
    const CursorClip cursorClip;
    void reveal() {
        if(!isHidden())return;
        show();
        // Direct children are ordered back to front. Keep the annotations'
        // relative order intact when the paint layer regains coverage.
        const auto boxes=parentWidget()->findChildren<QWidget *>("openGateMarkerBox",Qt::FindDirectChildrenOnly);
        for(auto *box:boxes) {
            if(box->isWindow())continue;
            stackUnder(box);
            return;
        }
        raise();
    }
    void refreshMask(const QRegion &changed) {
        // On a managed canvas the playhead is already in the scene image.
        // Keep the widget mask stable and clip in paintEvent. Otherwise a
        // later zoom can reuse the backing-store hole at the old cursor.
        if(cursorClip==CursorClip::PaintOnly) {
            const auto strips=changed.intersected(damage);
            if(!strips.isEmpty()) {
                parentWidget()->update(strips);
                update(strips);
            }
            return;
        }
        const auto previous=damage;
        damage=coverage.subtracted(presentation.playhead)+foreground+highlights;
        damage-=presentation.scrollbars;
        const auto removed=previous.subtracted(damage);
        if(!removed.isEmpty())parentWidget()->update(removed);
        if(damage.isEmpty()){hide();return;}
        if(mask()!=damage)setMask(damage);
        reveal();
        update(changed.intersected(damage));
    }
    QRegion highlights;
    QRegion selectionBounds(const MarkerProjection &marker) const {
        QRegion result;
        const auto span=marker.span();
        if(span.duration.isEmpty())result+=span.head.toAlignedRect();
        else if(!span.visible.isEmpty()) {
            if(span.visible.left()<=span.duration.left()+.5)result+=span.handle(0).toAlignedRect();
            if(span.visible.right()>=span.duration.right()-.5)result+=span.handle(1).toAlignedRect();
        }
        if(!presentation.tracks.isEmpty())
            result&=QRect(presentation.tracks.left(),0,presentation.tracks.width(),height());
        return result.intersected(rect());
    }
    MarkerPaintStore &records;
    bool previewNotesFirst=false;
    MarkerPaintAudit *audit;
    MarkerPresentation presentation;
    MarkerPaint renderer;
    struct Preview {MarkerAnchor anchor;ColorPreset paint;};
    std::optional<Preview> temporary;
    QRegion coverage,damage,foreground;
    std::optional<MarkerPaintRecord> paintFor(const MarkerProjection &marker) {
        auto result=basePaint(marker);
        if(result)if(auto value=records.previewOpacity(marker.anchor))result->line.opacity=value;
        return result;
    }
    std::optional<MarkerPaintRecord> basePaint(const MarkerProjection &marker) {
        if(temporary && temporary->anchor.timeline==marker.anchor.timeline &&
           temporary->anchor.key()==marker.anchor.key()) {
            const auto *saved=records.find(marker.anchor,marker.native);
            return MarkerPaintRecord{temporary->paint,marker.native,saved?saved->line:MarkerLineOverrides{}};
        }
        const auto &owner=marker.paintSource?*marker.paintSource:marker.anchor;
        if(const auto *record=records.find(owner,marker.paintSource?QString{}:marker.native))return *record;
        if(marker.swatch.isValid())return MarkerPaintRecord{
            MarkerColorCommands::stockPreset("Native",marker.swatch),"Native",{}};
        if(!marker.anchor.clip.isEmpty() || (presentation.fairlight && marker.native.isEmpty()))return {};
        if(const auto stock=MarkerColorCommands::reference(marker.native))
            return MarkerPaintRecord{*stock,marker.native,{}};
        return MarkerPaintRecord{MarkerColorCommands::unknown(),"Unknown",{}};
    }
    MarkerLine style(const MarkerPaintRecord &record) const {
        const auto display=ColorDisplaySettings::shared();
        auto line=record.line.resolve(display?display->markerLine():MarkerLine{});
        if(presentation.fairlight) {
            line.visible=presentation.fairlightLines;
            line.thickness=1;
            line.style=MarkerLine::Solid;
            if(!record.line.layer)line.layer=MarkerLine::BehindClips;
        }
        return line;
    }
};
}
