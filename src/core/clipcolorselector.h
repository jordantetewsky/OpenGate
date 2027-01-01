// SPDX-License-Identifier: MIT
#pragma once
#include "atomicjsonfile.h"
#include "clipcolorselectorview.h"
#include "clipcolorplacement.h"
#include "markercolorselection.h"
#include "timelinecontentviewport.h"
#include "timelinemovingdamage.h"
#include <QCursor>
#include "colorpresetmenu.h"
#include "lanecolor.h"
#include "timelineclipcolorpreview.h"
#include <QApplication>
#include <QElapsedTimer>
#include <QKeyEvent>
#include <QPointer>
#include <QScopedValueRollback>
#include <QTimer>
#include <QWheelEvent>

namespace Unbound {
// One temporary selection session. The palette owns definitions, bindings own
// temporary paint, and the existing document adapter owns the sole Undo commit.
class ClipColorSelector : public QObject {
public:
    struct PhysicalJogPort {std::function<bool()> begin;std::function<int()> take;std::function<void()> end;};
    explicit ClipColorSelector(QObject *owner,ColorPalette &palette,QString settings={})
        :QObject(owner),palette(palette),path(settings.isEmpty()?settingsProfilePath("ClipColorSelector.json"):std::move(settings)) {
        QFile file(path);
        if(file.open(QIODevice::ReadOnly) && file.size()<8192) {
            const auto saved=QJsonDocument::fromJson(file.readAll()).object();
            last=saved["last"].toString();
            lastMarker=saved["lastMarker"].toString();
        }
        jogTimer.setInterval(8);jogTimer.setTimerType(Qt::PreciseTimer);
        connect(&jogTimer,&QTimer::timeout,this,[this]{if(jogPort().take)advance(jogPort().take());});
    }
    ~ClipColorSelector() override {close(false, false);}
    static ClipColorSelector *active(){return current().data();}
    static void setPhysicalJogPort(PhysicalJogPort value){jogPort()=std::move(value);}
    static bool invokeHeld(int key,const std::function<bool()> &invoke){QScopedValueRollback<int> held(requestedKey(),key);return invoke && invoke();}
    static bool invokeDeviceWheel(const std::function<bool()> &invoke) {
        if(active())return false;
        QScopedValueRollback<bool> held(deviceWheel(),true);
        return invoke && invoke() && active();
    }
    static bool invokeGesture(const std::function<bool()> &invoke) {
        QScopedValueRollback<bool> gesture(requestedGesture(), true);
        return invoke && invoke();
    }
    void gestureMotion(int steps, bool lift) {
        if (steps) { gestureBrowsed = true; advance(steps); }
        if (lift && gestureOpened && gestureBrowsed && !heldKey) confirm();
    }
    static bool releaseHeld(int key){auto selector=active();if(!selector || selector->heldKey!=key)return false;selector->releaseKey();return true;}
    struct InputPort {
        std::function<void()> begin;
        std::function<void(bool)> end;
        std::function<bool(const QWheelEvent &)> suppress;
        std::function<bool(QObject *)> stopControl;
    };
    static void setInputPort(InputPort value) { inputPort() = std::move(value); }
    static bool inputActive(){return active()!=nullptr;}
    bool pickingMarker() const {return marker.has_value();}
    // A particular opening owns the release, even if the same selector
    // instance is subsequently reused for a different wheel.
    std::function<bool(int,bool)> deviceInput() {
        if(!overlay || active()!=this)return {};
        return [owner=QPointer<ClipColorSelector>(this),view=overlay](int steps,bool commit) {
            if(!owner || !view || active()!=owner || owner->overlay!=view)return false;
            if(steps) {
                owner->advance(steps);
                return active()==owner && owner->overlay==view;
            }
            if(commit)return owner->confirm();
            owner->cancel();
            return true;
        };
    }
    bool flickEnabled() const {return wheelInput.flick;}
    ColorPalette &colorPalette() const {return palette;}
    static bool canOpen(TimelineClipColorPreview *target){return target && target->persistent() && target->hasSelection();}
    bool openMarker(MarkerColorSelection selection) {
        if(active() || !selection.valid())return false;
        swatches=selection.swatches(palette);
        if(swatches.isEmpty())return false;
        const auto name=selection.command.mid(QStringLiteral("markAddMarker").size());
        auto initial=name.isEmpty() || name=="CurrentSelected" ? lastMarker : "resolve-marker-"+name.toLower();
        if(selection.currentPaint) {
            const auto current=selection.currentPaint(selection.surface);
            if(current) {
                initial=current->id;
                const auto found=std::find_if(swatches.cbegin(),swatches.cend(),
                    [&](const auto &swatch){return swatch.paint==*current;});
                if(found==swatches.cend()) {
                    const auto fallback=ClipColorFallback::nearest(*current,MarkerColorCommands::stock());
                    swatches.prepend({*current,"Current",fallback});
                }
            }
        }
        marker=std::move(selection);
        return begin(marker->surface,nullptr,initial);
    }
    bool openDocument(ClipColorAssignmentBackend::Selection selection) {
        if (!selection.surface || !selection.surface->isVisible() || !selection.valid ||
            (!selection.preview && !selection.sourceDefault) || !selection.apply ||
            selection.records.isEmpty() || !selection.valid()) return false;
        if (active()) active()->close(false,true);
        document=std::move(selection);
        return begin(document.surface,nullptr,{});
    }
    bool open(TimelineClipColorPreview *adapter) {
        if(!canOpen(adapter))return false;
        if(active())active()->close(false, true);
        auto *view=adapter->nativeView();if(!view)return false;
        auto *parent=TimelineContentViewport::displayFor(view);
        if(!parent || !parent->isVisible())return false;
        targets=TimelineClipSelection::selected(view);bindings=TimelineClipColorBindings::find(view);
        if(targets.isEmpty() || !bindings){targets.clear();bindings=nullptr;return false;}
        target=adapter;
        return begin(parent,view,adapter->selectedPresetId());
    }
private:
    bool begin(QWidget *parent,QGraphicsView *view,QString initial) {
        if(!marker) {
            for (const auto &stock : LaneColor::resolveSwatches())
                swatches.append({stock, "Resolve"});
            QString category;const auto &state=palette.state();
            ColorPresetMenu::addCategoryRows(state.categories,state.presets,state.presets.size(),
                [&](const QString &name){category=name;},[&](int i){swatches.append({state.presets[i],category});});
        }
        if(swatches.isEmpty()){targets.clear();bindings=nullptr;return false;}
        index=0;const auto preferred=marker || last.isEmpty()?initial:last;
        for(int i=0;i<swatches.size();++i)if(swatches[i].paint.id==preferred){index=i;break;}
        heldKey=requestedKey();gestureOpened=requestedGesture();gestureBrowsed=false;
        anchor=parent->mapFromGlobal(QCursor::pos());
        browsed=false;wheelRemainder=0;opened.start();
        previousNotch=0;
        previousScroll=-1;
        wheelInput=ColorDisplaySettings::shared()->wheelInput(marker.has_value());
        overlay=new ClipColorSelectorView(parent);overlay->setPalette(swatches,index);
        if(marker)overlay->setObjectName("openGateMarkerColorSelector");
        overlay->chosen=[this](int selected){choose(selected);};
        overlay->applied=[this]{confirm();};
        overlay->dismissed=[this]{cancel();};
        current()=this;qApp->installEventFilter(this);
        if(view) for(auto *surface:TimelineClipSelection::views(view))if(surface->scene())
            selectionConnections.append(connect(surface->scene(),&QGraphicsScene::selectionChanged,this,[this]{
                QTimer::singleShot(0,this,[this]{if(active()==this && !committing && !validTargets())cancel();});
            }));
        connect(overlay,&QObject::destroyed,this,[this]{if(active()==this && !overlay)cancel();});
        if (inputPort().begin) inputPort().begin();
        if (current() != this) return false;
        if(!preview()){close(false, false);return false;}
        position();
        overlay->show();
        overlay->raise();
        if(!deviceWheel() && jogPort().begin && jogPort().begin()){physicalJog=true;jogTimer.start();}
        return true;
    }
public:
    void advance(int steps){
        if(!overlay || swatches.isEmpty() || !steps)return;
        if(!marker && !document.surface && (!target || !bindings)){cancel();return;}
        steps=qBound(-12,steps,12);index=(index+steps%swatches.size()+swatches.size())%swatches.size();
        browsed=true;overlay->select(index,steps);if(!preview())cancel();
    }
    bool confirm(){
        if(committing)return false;
        if(!overlay || !validTargets()){cancel();return false;}
        QScopedValueRollback<bool> guard(committing,true);
        const auto selected=swatches[index].paint;if(!selected.opaque()){cancel();return false;}
        const int expected=document.surface ? document.records.size() : targets.size();
        const bool stock = index < LaneColor::resolveSwatches().size();
        bool committed=false;
        const bool isMarker=marker.has_value();
        if (isMarker) {
            marker->editAfterCommit=ColorDisplaySettings::shared()->openMarkerDialog();
            const auto name=swatches[index].markerColor;
            committed=marker->commit ? marker->commit(*marker,swatches[index])
                                     : marker->commands.apply(MarkerColorCommands::id(name));
            logEvent("marker-color.selector.finish",{{"committed",committed},{"preset",selected.id},{"native",name}});
        } else if (document.surface) {
            const ClipColorAssignment assignment{selected,stock ? selected.name : ClipColorFallback::nearest(selected)};
            // Source defaults need a record even for a stock swatch. An empty
            // record means "clear" to the Media Pool adapter.
            committed=document.apply(stock && !document.sourceDefault ? QByteArray{} : assignment.encode(),assignment.fallback,
                                     "Set Clip Color: "+selected.name);
        } else {
            const int applied=stock ? target->assignNative(selected.name) : target->applySelected(selected);
            committed=applied==expected;
        }
        if(committed){
            if(isMarker)lastMarker=selected.id;
            else last=selected.id;
            QDir().mkpath(QFileInfo(path).absolutePath());
            AtomicJsonFile::write(path,{{"last",last},{"lastMarker",lastMarker}});
        }
        if(!isMarker)logEvent("clip-color.selector.finish",{{"committed",committed},{"preset",selected.id},{"clips",expected}});
        close(committed, true);
        return committed;
    }
    void cancel(){ close(false, true); }
private:
    void close(bool applied, bool resume){
        const bool wasActive = current() == this;
        if(current()==this){if(qApp)qApp->removeEventFilter(this);current()=nullptr;}
        for(const auto &connection:selectionConnections)disconnect(connection);selectionConnections.clear();
        jogTimer.stop();if(physicalJog && jogPort().end)jogPort().end();physicalJog=false;
        if(document.preview) document.preview(nullptr);
        if(marker && marker->preview)marker->preview(*marker,nullptr);
        document={};marker.reset();
        if(bindings)bindings->clearPreview();bindings=nullptr;target=nullptr;targets.clear();swatches.clear();heldKey=0;
        if(overlay){overlay->finish(applied);overlay->hide();overlay->deleteLater();overlay=nullptr;}
        if (wasActive && inputPort().end) inputPort().end(resume);
    }
protected:
    bool eventFilter(QObject *object,QEvent *event) override {
        if(!overlay)return false;
        if(committing)return false;
        const auto type=event->type();
        if(type==QEvent::ApplicationDeactivate || ((object==overlay->parentWidget() || (target && object==target->nativeView())) && type==QEvent::Hide)){close(false, false);return false;}
        if(object==overlay->parentWidget() && type==QEvent::Resize)position();
        if(type==QEvent::ShortcutOverride || type==QEvent::KeyPress || type==QEvent::KeyRelease){
            auto *key=static_cast<QKeyEvent *>(event);const int code=key->key();
            if(type==QEvent::KeyRelease && code==heldKey) {
                if(!key->isAutoRepeat()) releaseKey();
                return false;
            }
            if(code==heldKey)return true;
            const bool navigation=code==Qt::Key_Left || code==Qt::Key_Right || code==Qt::Key_Up || code==Qt::Key_Down || code==Qt::Key_Escape || code==Qt::Key_Return || code==Qt::Key_Enter;
            if (!navigation) {
                if (type == QEvent::KeyPress && (code == Qt::Key_Space || code == Qt::Key_K))
                    close(false, false);
                event->accept();
                return true;
            }
            if(type==QEvent::ShortcutOverride){event->accept();return true;}
            if(type==QEvent::KeyPress){
                if(code==Qt::Key_Left)advance(-1);else if(code==Qt::Key_Right)advance(1);
                else if(code==Qt::Key_Up || code==Qt::Key_Escape)cancel();else if(!key->isAutoRepeat())confirm();
            }
            return true;
        }
        if (type == QEvent::Wheel) {
            auto *wheel = static_cast<QWheelEvent *>(event);
            event->accept();
            if ((!wheelInput.flick && wheel->phase() == Qt::ScrollMomentum) ||
                (inputPort().suppress && inputPort().suppress(*wheel))) return true;
            const auto angle = wheel->angleDelta();
            const auto pixels = wheel->pixelDelta();
            const bool notch = wheel->source() == Qt::MouseEventNotSynthesized && !angle.isNull() &&
                               wheel->phase()==Qt::NoScrollPhase;
            const auto delta = notch || pixels.isNull() ? angle : pixels;
            const int direction = std::abs(delta.x()) > std::abs(delta.y()) ? delta.x() : delta.y();
            const int value = notch && wheelInput.reversed ? -direction : direction;
            const int quantum = notch || pixels.isNull() ? 120 : 32;
            if (quantum != wheelQuantum || value * wheelRemainder < 0) wheelRemainder = 0;
            wheelQuantum = quantum;
            wheelRemainder += value;
            const int whole = wheelRemainder / quantum;
            wheelRemainder %= quantum;
            int steps=whole;
            if(notch && wheelInput.flick && whole) {
                const auto time=opened.elapsed();
                if(previousScroll>=0 && time-previousScroll<55 && previousNotch*whole>0)
                    steps+=whole>0?1:-1;
                previousScroll=time;
                previousNotch=whole;
            }
            advance(steps);
            return true;
        }
        if (type == QEvent::NativeGesture || type == QEvent::Shortcut ||
            type == QEvent::ContextMenu || type == QEvent::TabletMove) return true;
        if (type == QEvent::MouseButtonPress || type == QEvent::MouseButtonDblClick ||
            type == QEvent::MouseButtonRelease || type == QEvent::MouseMove) {
            auto *widget = qobject_cast<QWidget *>(object);
            auto *mouse = static_cast<QMouseEvent *>(event);
            if (type == QEvent::MouseButtonPress && mouse->button() == Qt::RightButton) {
                cancel();
                return true;
            }
            if (widget && (widget == overlay || overlay->isAncestorOf(widget))) return false;
            if (mouse->button()==Qt::LeftButton &&
                (type==QEvent::MouseButtonPress || type==QEvent::MouseButtonDblClick)) {
                const auto point=overlay->mapFromGlobal(mouse->globalPos());
                if (overlay->clickAt(point,type==QEvent::MouseButtonDblClick)) return true;
            }
            if (type == QEvent::MouseButtonPress) {
                const bool stop = inputPort().stopControl && inputPort().stopControl(object);
                close(false, !stop);
            }
            return true;
        }
        return false;
    }
private:
    ClipColorAssignmentBackend::Selection document;
    std::optional<MarkerColorSelection> marker;
    ColorDisplaySettings::Wheel wheelInput;
    qint64 previousScroll=-1;
    int previousNotch=0;
    ColorPalette &palette;QString path,last,lastMarker;
    QPointer<ClipColorSelectorView> overlay;QPointer<TimelineClipColorPreview> target;QPointer<TimelineClipColorBindings> bindings;
    QVector<TimelineClipSelection::Clip> targets;QVector<ClipColorSelectorView::Swatch> swatches;
    QVector<QMetaObject::Connection> selectionConnections;
    QTimer jogTimer;QElapsedTimer opened;int index=0,heldKey=0,wheelRemainder=0,wheelQuantum=0;bool browsed=false,physicalJog=false,committing=false;
    static QPointer<ClipColorSelector> &current(){static QPointer<ClipColorSelector> instance;return instance;}
    static PhysicalJogPort &jogPort(){static PhysicalJogPort port;return port;}
    static InputPort &inputPort(){static InputPort port;return port;}
    QPoint anchor;
    bool gestureOpened=false, gestureBrowsed=false;
    static bool &requestedGesture(){static bool value=false;return value;}
    static int &requestedKey(){static int key=0;return key;}
    static bool &deviceWheel(){static bool value=false;return value;}
    bool validTargets()const {
        if(marker)return marker->valid();
        if(document.surface) return document.surface->isVisible() && document.valid();
        if(!target || !target->persistent() || !bindings || !target->nativeView() || !target->nativeView()->isVisible())return false;
        const auto selected=TimelineClipSelection::selected(target->nativeView());if(selected.size()!=targets.size())return false;
        QSet<QGraphicsObject *> expected;for(const auto &clip:targets){if(!clip.object || !clip.surface)return false;expected.insert(clip.object);}
        for(const auto &clip:selected)if(!expected.contains(clip.object))return false;
        return true;
    }
    bool preview() {
        if(marker) {
            if(!marker->valid())return false;
            if(marker->preview)marker->preview(*marker,&swatches[index].paint);
            return true;
        }
        const auto &paint=swatches[index].paint;
        if (document.surface) return !document.preview || document.preview(paint.opaque()?&paint:nullptr);
        if (!bindings) return false;
        if (!paint.opaque()) { bindings->clearPreview(); return true; }
        return bindings->preview(targets,paint);
    }
    void choose(int selected){if(!overlay || selected==index)return;const int steps=selected-index;index=selected;browsed=true;overlay->select(index,steps);if(!preview())cancel();}
    void releaseKey(){
        heldKey=0;
        if(physicalJog && jogPort().take)advance(jogPort().take());
        if(marker || browsed || opened.elapsed()>=180)confirm();
    }
    void position() {
        if (!overlay) return;
        const auto *display=ColorDisplaySettings::shared();
        const int clipMode=display?display->clipWheel():-1;
        if(marker) {
            const auto area=marker->area();
            const auto mode=display?display->markerLine().placement:MarkerLine::Playhead;
            const auto x=mode==MarkerLine::Playhead && marker->playhead?
                         marker->playhead(marker->surface):std::optional<int>{};
            overlay->setGeometry(ClipColorPlacement::wheel(area,mode,anchor,x));
            return;
        }
        if (document.surface) {
            const auto area=document.surface->rect();
            if(clipMode>=0) {
                overlay->setGeometry(ClipColorPlacement::wheel(area,MarkerLine::Placement(clipMode),anchor,{}));
                return;
            }
            const auto point=heldKey || gestureOpened || !area.contains(anchor) ? area.center() : anchor;
            overlay->setGeometry(ClipColorPlacement::place(area,point,{}));
            return;
        }
        if (!target || !bindings) return;
        auto *view=target->nativeView();
        if (!view) return;
        auto *surface=dynamic_cast<TimelineContentViewport *>(view->parentWidget());
        auto area=surface ? surface->visibleTracks() : view->viewport()->rect();
        if (!surface) {
            const auto layout=TimelineTrackHeaderLayout::discover(view);
            area.setLeft(qRound(layout.nativeWidth));
            if (!layout.sectionTops.isEmpty()) area.setTop(qRound(layout.firstTrackTop));
            if (!layout.horizontalBar.isEmpty()) area.setBottom(qRound(layout.horizontalBar.top())-1);
        }
        const auto project=[&](const QRectF &bounds) {
            return surface ? surface->projectBounds(bounds)
                           : QRegion(view->viewportTransform().mapRect(bounds).toAlignedRect());
        };
        QRegion clips;
        if(clipMode<0)for (const auto &bounds:bindings->temporaryBounds()) clips+=project(bounds);
        QPoint center=anchor;
        std::optional<int> playhead;
        if (clipMode==MarkerLine::Playhead || (clipMode<0 && (heldKey || gestureOpened || !area.contains(anchor)))) {
            center=area.center();
            if (view->scene()) {
                const auto items=view->scene()->items(view->mapToScene(view->viewport()->rect()).boundingRect());
                for (auto *item:items) {
                    if (!TimelineMovingDamage::isCursorCandidate(*view,*item)) continue;
                    const auto visible=project(item->sceneBoundingRect()).intersected(area);
                    if (!visible.isEmpty()) {
                        playhead=visible.boundingRect().center().x();
                        center.setX(*playhead);
                        break;
                    }
                }
            }
        }
        overlay->setGeometry(clipMode<0?ClipColorPlacement::place(area,center,clips):
                             ClipColorPlacement::wheel(area,MarkerLine::Placement(clipMode),anchor,playhead));
    }
};
}
