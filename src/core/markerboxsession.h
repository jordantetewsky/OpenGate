// SPDX-License-Identifier: MIT
#pragma once
#include "rulermarkerchanges.h"
#include "markerbox.h"
#include "markerpaintlayer.h"
#include "markerframeaxis.h"
#include "markerboxlayoutstore.h"
#include <QTimer>
#include <QPointer>
#include <QHash>
#include <utility>
#include <memory>

namespace Unbound {
class MarkerBoxSession : public QObject {
public:
    using Placement=MarkerBox::Placement;
    std::function<void(MarkerAnchor)> edit;
    std::function<void()> previewChanged;
    std::function<void(MarkerAnchor,const MarkerText &,const MarkerText &)> commit;
    explicit MarkerBoxSession(QString path=settingsProfilePath("MarkerBoxFields.json"))
        :MarkerBoxSession(std::make_shared<MarkerBoxFields>(std::move(path))) {}
    explicit MarkerBoxSession(std::shared_ptr<MarkerBoxFields> preferences)
        :fields(std::move(preferences)),layouts(fields->layoutPath()) {
        saveTimer.setSingleShot(true);
        connect(&saveTimer,&QTimer::timeout,this,[this]{save();});
    }
    ~MarkerBoxSession() override {clear();}
    bool empty() const {return entries.isEmpty();}
    void setPreviewOrder(bool first) {
        if(notesFirst==first)return;
        notesFirst=first;
        for(auto &entry:entries)if(entry.box)entry.box->setPreviewOrder(first);
    }
    int count() const {return entries.size();}
    QString timeline() const {return sequence;}
    bool contains(qint64 frame) const {return entries.contains(frame) && !suppressed.contains(frame);}
    MarkerBox *existing(const MarkerAnchor &anchor) const {
        if(!anchor.clip.isEmpty() || anchor.timeline!=sequence || !contains(anchor.frame))return nullptr;
        return boxAt(anchor.frame);
    }
    void repin(const MarkerAnchor &anchor,MarkerBox *original,QPoint global) {
        if(!surface || !original || existing(anchor)!=original || original->moving())return;
        auto &entry=entries[anchor.frame];
        entry.mode=Placement::Pinned;
        entry.floating=false;
        placeAt(entry,surface->mapFromGlobal(global));
        arrange();
        original->raise();
        saveTimer.start(180);
    }
    bool reveal(qint64 frame) {
        if(!surface || !contains(frame) || !boxAt(frame))return false;
        auto &entry=entries[frame];
        entry.revealed=true;
        arrange();
        entry.box->raise();
        return entry.box->isVisible();
    }
    bool suppressedFrame(qint64 frame) const {return suppressed.contains(frame);}
    void suppress(const QSet<qint64> &frames) {
        if(suppressed==frames)return;
        suppressed=frames;
        needsArrange=true;
        for(auto frame:frames)if(auto *box=boxAt(frame)) {
            entries[frame].onScreen=false;
            box->hide();
        }
    }
    MarkerBox *boxAt(qint64 frame) const {return entries.value(frame).box.data();}
    QList<qint64> savedFrames() const {return pending.keys();}
    bool dragging() const {
        for(const auto &entry:entries)if(entry.box && entry.box->moving())return true;
        return false;
    }
    void suspend() {
        for(auto &entry:entries)if(entry.box) {
            entry.box->hide();
            if(entry.box->parentWidget())entry.box->setParent(nullptr);
        }
        surface=nullptr;
    }
    void clear() {
        if(saveTimer.isActive())save();
        pending.clear();
        markerWidths.clear();
        suppressed.clear();
        const auto old=std::exchange(entries,{});
        for(const auto &entry:old)if(entry.box)delete entry.box.data();
        sequence.clear();
        surface=nullptr;
    }
    void present(QWidget *parent,const QString &timeline,const QRect &tracks,const MarkerFrameAxis &next,
                 const QSet<qint64> &moving={},int offset=0,const QHash<qint64,int> &widths={},
                 const QHash<qint64,qint64> &destinations={}) {
        if(sequence!=timeline) {
            clear();
            if(!timeline.isEmpty())pending=layouts.load(timeline);
        }
        const bool axisChanged=!(axis==next);
        bool changed=std::exchange(needsArrange,false) || surface!=parent || area!=tracks || axisChanged ||
                     markerWidths!=widths;
        markerWidths=widths;
        sequence=timeline;
        surface=parent;
        area=tracks;
        axis=next;
        for(auto it=entries.begin();it!=entries.end();++it) {
            if(axisChanged)it->revealed=false;
            int dx=0;
            if(it->mode==Placement::Pinned && !it->floating) {
                if(moving.contains(it.key()))dx=offset;
                else if(destinations.contains(it.key()) && axis.step>0)
                    dx=qRound((destinations.value(it.key())-it.key())*axis.step);
            }
            if(it->previewOffset!=dx)changed=true;
            it->previewOffset=dx;
        }
        if(changed)arrange();
    }
    void setAxis(const MarkerFrameAxis &next){axis=next;}
    void setMarkerWidth(qint64 frame,int width){markerWidths.insert(frame,width);}
    MarkerBox *createBox(QWidget *parent) {
        return new MarkerBox(parent,*fields);
    }
    void occlusion(const QRegion &cursor,const QRegion &items,const QRegion &scrollbars={}) {
        if(entries.isEmpty() || (cursor==playhead && items==clips && scrollbars==controls))return;
        playhead=cursor;
        clips=items;
        controls=scrollbars;
        for(auto &entry:entries)if(entry.onScreen)clip(entry);
    }
    MarkerBox *open(const MarkerAnchor &anchor,const MarkerBoxContent &content,const QColor &accent,
                    std::optional<QPoint> destination={},MarkerBox *existing=nullptr) {
        if(!surface || anchor.timeline!=sequence || !anchor.clip.isEmpty() || suppressedFrame(anchor.frame))return nullptr;
        auto &entry=entries[anchor.frame];
        if(!entry.box) {
            entry.box=existing?existing:createBox(surface);
            entry.box->setPreviewOrder(notesFirst);
            entry.box->engaged={};
            entry.frame=anchor.frame;
            entry.y=area.top()+8;
            entry.box->place=[this,box=entry.box](Placement mode){place(box,mode);};
            entry.box->dropped=[this,box=entry.box](QPoint global){drop(box,global);};
            entry.box->dismissed=[this,box=entry.box]{close(box);};
            entry.box->previewChanged=[this]{if(previewChanged)previewChanged();};
            if(commit)entry.box->commit=[this,box=entry.box](const MarkerText &before,const MarkerText &next){
                for(auto it=entries.cbegin();it!=entries.cend();++it)
                    if(it->box==box){commit({sequence,{},it.key()},before,next);return;}
            };
            entry.box->resized=[this]{arrange();if(!arranging)saveTimer.start(180);};
            entry.box->scaleChanged=[this]{arrange();saveTimer.start(180);};
            entry.box->edit=[this,box=entry.box]{
                if(!edit)return;
                for(auto it=entries.cbegin();it!=entries.cend();++it)
                    if(it->box==box){edit({sequence,{},it.key()});return;}
            };
            entry.box->selectField=[this](QString field,bool checked) {
                fields->set(field,checked);
            };
        }
        entry.box->showContent(content,accent);
        if(destination)pending.remove(anchor.frame);
        const auto restored=pending.contains(anchor.frame);
        if(restored) {
            const auto item=pending.take(anchor.frame);
            entry.frame=item.frame;
            entry.mode=Placement(item.placement);
            entry.placed=true;
            entry.floating=item.floating;
            entry.x=qBound(area.left(),item.position.x(),qMax(area.left(),area.right()-24));
            entry.y=qBound(area.top(),item.position.y(),qMax(area.top(),area.bottom()-24));
            entry.box->restoreSize(item.size,item.referenceZoom,item.followsZoom);
            if(entry.floating) {
                entry.box->attach(surface,entry.mode,true);
                if(QGuiApplication::screenAt(item.window))entry.box->move(item.window);
            }
        } else if(destination)placeAt(entry,surface->mapFromGlobal(*destination));
        if(!existing)arrange();
        else entry.box->applyZoom(axis.step,markerWidths.value(anchor.frame));
        if(!restored)saveTimer.start(180);
        entry.box->raise();
        return entry.box;
    }
    void update(qint64 frame,const MarkerBoxContent &content,const QColor &accent) {
        auto it=entries.find(frame);
        if(it!=entries.end() && it->box)it->box->showContent(content,accent);
    }
    void setPaint(qint64 frame,const ColorPreset &paint) {
        auto it=entries.find(frame);
        if(it==entries.end() || !it->box)return;
        // A text-only read outside the viewport carries no native swatch.
        // Keep the last resolved color until a real paint is available.
        if(it->box->hasPaint() && paint.id==MarkerColorCommands::unknown().id)return;
        it->box->setPaint(paint);
    }
    QList<qint64> frames() const {return entries.keys();}
    void remove(qint64 frame,bool commitDraft=true) {
        if(auto *box=boxAt(frame))box->finishEdit(commitDraft);
        pending.remove(frame);
        const auto item=entries.take(frame);
        if(item.box) {
            item.box->hide();
            item.box->deleteLater();
        }
        arrange();
        saveTimer.start(180);
    }
    void relocate(const MarkerAnchor &from,const MarkerAnchor &to) {
        if(from.timeline!=sequence || to.timeline!=sequence || !from.clip.isEmpty() ||
           entries.contains(to.frame) || pending.contains(to.frame))return;
        RulerMarkerChanges change;
        change.moves.insert(from.frame,to.frame);
        rebind(change,{});
    }
    std::optional<MarkerBoxLayoutStore::Layout> layout(qint64 frame) const {
        if(pending.contains(frame))return pending.value(frame);
        const auto it=entries.constFind(frame);
        if(it==entries.cend() || !it->box)return {};
        return layoutFor(*it);
    }
    void rebind(const RulerMarkerChanges &change,const MarkerBoxLayoutStore::Layouts &restored) {
        if(sequence.isEmpty())return;
        QHash<qint64,Entry> moved;
        MarkerBoxLayoutStore::Layouts saved=restored;
        for(auto frame:change.removed)
            if(entries.contains(frame) || pending.contains(frame))remove(frame,false);
        for(auto it=change.moves.cbegin();it!=change.moves.cend();++it) {
            const auto from=it.key(),to=it.value();
            if(entries.contains(from)) {
                auto entry=entries.take(from);
                entry.frame+=to-from;
                moved.insert(to,entry);
            }
            if(pending.contains(from)) {
                auto item=pending.take(from);
                item.frame+=to-from;
                saved.insert(to,item);
            }
        }
        if(moved.isEmpty() && saved.isEmpty())return;
        for(auto it=moved.cbegin();it!=moved.cend();++it)entries.insert(it.key(),it.value());
        for(auto it=saved.cbegin();it!=saved.cend();++it)pending.insert(it.key(),it.value());
        needsArrange=true;
        saveTimer.start(180);
    }
    void addManager(QMenu &parent) {
        if(empty())return;
        auto *manager=parent.addMenu("Marker Boxes");
        manager->setProperty("unboundOwnMenu",true);
        for(auto it=entries.cbegin();it!=entries.cend();++it) {
            if(!it->box)continue;
            auto *action=manager->addAction(it->box->windowTitle());
            connect(action,&QAction::triggered,this,[this,frame=it.key(),box=it->box]{
                if(box && boxAt(frame)==box)reveal(frame);
            });
        }
        manager->addSeparator();
        connect(manager->addAction("Close All Marker Boxes"),&QAction::triggered,this,[this]{
            for(auto frame:frames())remove(frame);
        });
        connect(&parent,&QMenu::aboutToHide,manager,&QObject::deleteLater);
    }
private:
    struct Entry {
        QPointer<MarkerBox> box;
        Placement mode=Placement::Pinned;
        bool floating=false;
        qint64 frame=0;
        int y=0;
        int x=0;
        bool placed=false;
        bool revealed=false;
        int previewOffset=0;
        bool waitingForScale=false;
        std::optional<qreal> pointOffset;
        bool onScreen=true;
    };
    std::shared_ptr<MarkerBoxFields> fields;
    MarkerBoxLayoutStore layouts;
    MarkerBoxLayoutStore::Layouts pending;
    QHash<qint64,int> markerWidths;
    QTimer saveTimer;
    QString sequence;
    QPointer<QWidget> surface;
    QRect area;
    QRegion playhead,clips;
    QRegion controls;
    MarkerFrameAxis axis;
    QHash<qint64,Entry> entries;
    QSet<qint64> suppressed;
    bool arranging=false;
    bool notesFirst=false;
    bool needsArrange=false;
    static MarkerBoxLayoutStore::Layout layoutFor(const Entry &entry) {
        return {entry.frame,{entry.x,entry.y},entry.box->pos(),entry.box->fullSize(),
                int(entry.mode),entry.floating,entry.box->referenceZoom(),entry.box->followsZoom()};
    }
    void save() {
        saveTimer.stop();
        auto items=pending;
        for(auto it=entries.cbegin();it!=entries.cend();++it) {
            const auto &entry=it.value();
            if(!entry.box)continue;
            items.insert(it.key(),layoutFor(entry));
        }
        layouts.save(sequence,items);
    }
    void arrange() {
        if(!surface || arranging || entries.isEmpty())return;
        arranging=true;
        auto order=entries.keys();
        std::sort(order.begin(),order.end(),[this](qint64 a,qint64 b){
            if(entries.value(a).placed!=entries.value(b).placed)return entries.value(a).placed;
            return a<b;
        });
        QRegion occupied;
        for(auto frame:order) {
            if(suppressed.contains(frame))continue;
            auto &entry=entries[frame];
            position(frame,entry,occupied);
            if(entry.box && entry.onScreen && !entry.floating)
                occupied+=entry.box->geometry().adjusted(-4,-4,4,4);
        }
        arranging=false;
    }
    Entry *find(MarkerBox *box) {
        for(auto &entry:entries)if(entry.box==box)return &entry;
        return nullptr;
    }
    void close(MarkerBox *box) {
        for(auto it=entries.begin();it!=entries.end();++it)
            if(it->box==box){remove(it.key());return;}
    }
    void place(MarkerBox *box,Placement mode) {
        auto *entry=find(box);
        if(!entry || !surface)return;
        if(mode==Placement::Floating) {
            if(!entry->floating)placeAt(*entry,surface->mapFromGlobal(box->mapToGlobal({})));
            entry->floating=true;
        } else if(entry->floating) {
            entry->mode=mode;
            entry->floating=box->keepAbove() && mode!=Placement::Docked;
            if(mode==Placement::Pinned && entry->floating)placeAt(*entry,{entry->x,entry->y});
        } else {
            entry->mode=mode;
            placeAt(*entry,surface->mapFromGlobal(box->mapToGlobal({})));
        }
        arrange();
        box->raise();
        saveTimer.start(180);
    }
    void placeAt(Entry &entry,QPoint local) {
        entry.revealed=false;
        entry.placed=true;
        entry.y=qBound(area.top(),local.y(),qMax(area.top(),area.bottom()+1-entry.box->height()));
        entry.x=entry.mode==Placement::Pinned && axis.step>0?local.x():
            qBound(area.left(),local.x(),qMax(area.left(),area.right()-24));
        entry.waitingForScale=false;
        entry.pointOffset.reset();
        if(entry.mode==Placement::Pinned) {
            if(auto frame=axis.frame(entry.x))entry.frame=*frame;
            else if(axis.valid) {
                // Capture the offset in the view where the drop occurred.
                // The first usable scale may arrive after a pan.
                entry.frame=axis.origin;
                entry.pointOffset=entry.x-axis.x;
                entry.waitingForScale=true;
            }
        }
    }
    void drop(MarkerBox *box,QPoint global) {
        auto *entry=find(box);
        if(!entry || !surface)return;
        saveTimer.start(180);
        if(entry->floating)return;
        if(entry->mode==Placement::Docked)entry->mode=Placement::Unpinned;
        placeAt(*entry,surface->mapFromGlobal(global));
        arrange();
    }
    void position(qint64 ownerFrame,Entry &entry,const QRegion &occupied) {
        auto *box=entry.box.data();
        if(!box || !surface || box->moving())return;
        box->attach(surface,entry.mode,entry.floating);
        const bool pinned=entry.mode==Placement::Pinned && !entry.floating;
        box->applyZoom(pinned?axis.step:0,pinned?markerWidths.value(ownerFrame):0);
        entry.onScreen=true;
        if(entry.floating) {
            box->clearMask();
            if(box->isHidden())box->show();
            return;
        }
        if(entry.mode==Placement::Pinned) {
            if(entry.waitingForScale && axis.valid && axis.step>0) {
                const auto origin=axis.position(entry.frame);
                if(auto frame=axis.frame(*origin+*entry.pointOffset)) {
                    entry.frame=*frame;
                    entry.waitingForScale=false;
                    saveTimer.start(180);
                }
            }
            auto x=axis.position(entry.frame);
            if(entry.waitingForScale && x)*x+=*entry.pointOffset;
            // One point supplies an origin but no scale. Retain the last
            // measured offset until another point or duration supplies a step.
            if(axis.step>0)entry.pointOffset=(entry.frame-ownerFrame)*axis.step;
            else if(axis.valid && axis.origin==ownerFrame && entry.frame!=ownerFrame && !entry.waitingForScale) {
                if(!entry.pointOffset) {
                    const auto reference=box->referenceZoom();
                    entry.pointOffset=reference>0?(entry.frame-ownerFrame)*reference:entry.x-axis.x;
                }
                x=axis.x+*entry.pointOffset;
            }
            if(x)*x+=entry.previewOffset;
            if(entry.revealed && (!x || *x>area.right() || *x+box->width()<=area.left())) {
                const auto anchor=axis.position(ownerFrame);
                x=qBound<qreal>(area.left(),anchor.value_or(entry.x),
                                qMax(area.left(),area.right()+1-box->width()));
            }
            if(!x || *x>area.right() || *x+box->width()<=area.left()) {
                entry.onScreen=false;
                box->hide();
                return;
            }
            QRect at(QPoint(qRound(*x),entry.y),box->size());
            if(entry.revealed && area.width()>=at.width())
                at.moveLeft(qBound(area.left(),at.left(),area.right()+1-at.width()));
            if(entry.revealed)
                at.moveTop(qBound(area.top(),at.top(),qMax(area.top(),area.bottom()+1-at.height())));
            if((!entry.placed || box->isCompact()) && occupied.intersects(at)) {
                const auto band=occupied.intersected(QRect(at.left(),area.top(),at.width(),area.height()));
                if(box->isCompact()) {
                    const int initial=at.top();
                    while(at.bottom()<=area.bottom() && band.intersects(at))
                        at.moveTop(band.intersected(at).boundingRect().bottom()+1);
                    if(at.bottom()>area.bottom()) {
                        at.moveTop(initial);
                        while(at.top()>=area.top() && band.intersects(at))
                            at.moveBottom(band.intersected(at).boundingRect().top()-1);
                        if(at.top()<area.top())at.moveTop(initial);
                    }
                } else {
                    const auto below=band.boundingRect().bottom()+1;
                    const auto above=band.boundingRect().top()-at.height();
                    if(below+at.height()<=area.bottom()+1)at.moveTop(below);
                    else if(above>=area.top())at.moveTop(above);
                }
            }
            box->moveTo(at.topLeft());
        } else if(entry.mode==Placement::Unpinned) {
            box->moveTo({entry.x,entry.y});
        } else if(entry.mode==Placement::Docked) {
            box->moveTo({qMax(area.left(),area.right()+1-box->width()),entry.y});
        }
        clip(entry);
    }
    void clip(Entry &entry) {
        auto *box=entry.box.data();
        if(!box || !surface || box->moving() || !entry.onScreen)return;
        QRegion visible(box->geometry());
        if(!entry.floating) {
            visible&=area;
            visible-=controls;
            visible-=playhead;
            if(box->behindClips)visible-=clips;
        }
        if(visible.isEmpty() && entry.revealed && !entry.floating) {
            const auto available=QRegion(area).subtracted(controls+playhead);
            for(const auto &rect:available) {
                if(rect.width()<24 || rect.height()<24)continue;
                box->moveTo(rect.topLeft());
                visible=QRegion(box->geometry()).intersected(available);
                break;
            }
        }
        if(visible.isEmpty()){box->hide();return;}
        visible.translate(-box->pos());
        if(visible==QRegion(box->rect()))visible={};
        if(box->mask()!=visible) {
            const auto before=box->mask().isEmpty()?QRegion(box->rect()):box->mask();
            const auto after=visible.isEmpty()?QRegion(box->rect()):visible;
            box->setMask(visible);
            const auto exposed=before.subtracted(after).translated(box->pos());
            if(!exposed.isEmpty())surface->update(exposed);
            box->update(after.subtracted(before));
        }
        if(box->isHidden())box->show();
    }
};
}
