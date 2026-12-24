// SPDX-License-Identifier: MIT
#pragma once
#include "atomicjsonfile.h"
#include "clipcolorselectorview.h"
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
        QFile file(path);if(file.open(QIODevice::ReadOnly) && file.size()<8192)
            last=QJsonDocument::fromJson(file.readAll()).object()["last"].toString();
        jogTimer.setInterval(8);jogTimer.setTimerType(Qt::PreciseTimer);
        connect(&jogTimer,&QTimer::timeout,this,[this]{if(jogPort().take)advance(jogPort().take());});
    }
    ~ClipColorSelector() override {close(false, false);}
    static ClipColorSelector *active(){return current().data();}
    static void setPhysicalJogPort(PhysicalJogPort value){jogPort()=std::move(value);}
    static bool invokeHeld(int key,const std::function<bool()> &invoke){QScopedValueRollback<int> held(requestedKey(),key);return invoke && invoke();}
    static bool releaseHeld(int key){auto selector=active();if(!selector || selector->heldKey!=key)return false;selector->releaseKey();return true;}
    struct InputPort {
        std::function<void()> begin;
        std::function<void(bool)> end;
        std::function<bool(const QWheelEvent &)> suppress;
        std::function<bool(QObject *)> stopControl;
    };
    static void setInputPort(InputPort value) { inputPort() = std::move(value); }
    static bool inputActive(){return active()!=nullptr;}
    static bool canOpen(TimelineClipColorPreview *target){return target && target->persistent() && target->hasSelection();}
    bool open(TimelineClipColorPreview *adapter) {
        if(!canOpen(adapter))return false;
        if(active())active()->close(false, true);
        auto *view=adapter->nativeView();if(!view)return false;
        auto *parent=view->parentWidget();
        if(parent && parent->objectName()=="openGateTimelineContentViewport") {
            if(auto *layer=parent->findChild<QWidget *>("openGateTimelineContentLayer",Qt::FindDirectChildrenOnly))parent=layer;
        } else parent=view->viewport();
        if(!parent || !parent->isVisible())return false;
        targets=TimelineClipSelection::selected(view);bindings=TimelineClipColorBindings::find(view);
        if(targets.isEmpty() || !bindings){targets.clear();bindings=nullptr;return false;}
        for (const auto &stock : LaneColor::resolveSwatches())
            swatches.append({stock, "Resolve"});
        QString category;const auto &state=palette.state();
        ColorPresetMenu::addCategoryRows(state.categories,state.presets,state.presets.size(),
            [&](const QString &name){category=name;},[&](int i){swatches.append({state.presets[i],category});});
        if(swatches.isEmpty()){targets.clear();bindings=nullptr;return false;}
        target=adapter;index=0;const auto preferred=last.isEmpty()?adapter->selectedPresetId():last;
        for(int i=0;i<swatches.size();++i)if(swatches[i].paint.id==preferred){index=i;break;}
        heldKey=requestedKey();browsed=false;wheelRemainder=0;opened.start();
        overlay=new ClipColorSelectorView(parent);overlay->setPalette(swatches,index);
        overlay->chosen=[this](int selected){choose(selected);};
        overlay->applied=[this]{confirm();};
        overlay->dismissed=[this]{cancel();};
        position();current()=this;qApp->installEventFilter(this);overlay->show();overlay->raise();
        for(auto *surface:TimelineClipSelection::views(view))if(surface->scene())
            selectionConnections.append(connect(surface->scene(),&QGraphicsScene::selectionChanged,this,[this]{
                QTimer::singleShot(0,this,[this]{if(active()==this && !committing && !validTargets())cancel();});
            }));
        connect(overlay,&QObject::destroyed,this,[this]{if(active()==this && !overlay)cancel();});
        if (inputPort().begin) inputPort().begin();
        if (current() != this) return false;
        if(!preview()){close(false, false);return false;}
        if(jogPort().begin && jogPort().begin()){physicalJog=true;jogTimer.start();}
        return true;
    }
    void advance(int steps){
        if(!overlay || swatches.isEmpty() || !steps)return;
        if(!target || !bindings){cancel();return;}
        steps=qBound(-12,steps,12);index=(index+steps%swatches.size()+swatches.size())%swatches.size();
        browsed=true;overlay->select(index,steps);if(!preview())cancel();
    }
    bool confirm(){
        if(committing)return false;
        if(!overlay || !validTargets()){cancel();return false;}
        QScopedValueRollback<bool> guard(committing,true);
        const auto selected=swatches[index].paint;if(!selected.opaque()){cancel();return false;}
        const int expected=targets.size();
        const bool stock = index < LaneColor::resolveSwatches().size();
        const int applied = stock ? target->assignNative(selected.name) : target->applySelected(selected);
        const bool committed = applied == expected;
        if(committed){last=selected.id;QDir().mkpath(QFileInfo(path).absolutePath());AtomicJsonFile::write(path,{{"last",last}});}
        logEvent("clip-color.selector.finish",{{"committed",committed},{"preset",selected.id},{"clips",expected}});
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
            if(type==QEvent::KeyRelease && code==heldKey)return false;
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
            if (wheel->phase() == Qt::ScrollMomentum ||
                (inputPort().suppress && inputPort().suppress(*wheel))) return true;
            const auto angle = wheel->angleDelta();
            const auto pixels = wheel->pixelDelta();
            const bool notch = wheel->source() == Qt::MouseEventNotSynthesized && !angle.isNull();
            const auto delta = notch || pixels.isNull() ? angle : pixels;
            const int value = std::abs(delta.x()) > std::abs(delta.y()) ? delta.x() : delta.y();
            const int quantum = notch || pixels.isNull() ? 120 : 32;
            if (quantum != wheelQuantum || value * wheelRemainder < 0) wheelRemainder = 0;
            wheelQuantum = quantum;
            wheelRemainder += value;
            const int whole = wheelRemainder / quantum;
            wheelRemainder %= quantum;
            advance(whole);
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
            if (type == QEvent::MouseButtonPress) {
                const bool stop = inputPort().stopControl && inputPort().stopControl(object);
                close(false, !stop);
            }
            return true;
        }
        return false;
    }
private:
    ColorPalette &palette;QString path,last;
    QPointer<ClipColorSelectorView> overlay;QPointer<TimelineClipColorPreview> target;QPointer<TimelineClipColorBindings> bindings;
    QVector<TimelineClipSelection::Clip> targets;QVector<ClipColorSelectorView::Swatch> swatches;
    QVector<QMetaObject::Connection> selectionConnections;
    QTimer jogTimer;QElapsedTimer opened;int index=0,heldKey=0,wheelRemainder=0,wheelQuantum=0;bool browsed=false,physicalJog=false,committing=false;
    static QPointer<ClipColorSelector> &current(){static QPointer<ClipColorSelector> instance;return instance;}
    static PhysicalJogPort &jogPort(){static PhysicalJogPort port;return port;}
    static InputPort &inputPort(){static InputPort port;return port;}
    static int &requestedKey(){static int key=0;return key;}
    bool validTargets()const {
        if(!target || !target->persistent() || !bindings || !target->nativeView() || !target->nativeView()->isVisible())return false;
        const auto selected=TimelineClipSelection::selected(target->nativeView());if(selected.size()!=targets.size())return false;
        QSet<QGraphicsObject *> expected;for(const auto &clip:targets){if(!clip.object || !clip.surface)return false;expected.insert(clip.object);}
        for(const auto &clip:selected)if(!expected.contains(clip.object))return false;
        return true;
    }
    bool preview(){if(!swatches[index].paint.opaque()){bindings->clearPreview();return true;}return bindings->preview(targets,swatches[index].paint);}
    void choose(int selected){if(!overlay || selected==index)return;const int steps=selected-index;index=selected;browsed=true;overlay->select(index,steps);if(!preview())cancel();}
    void releaseKey(){heldKey=0;if(browsed || opened.elapsed()>=180)confirm();}
    void position(){if(!overlay)return;auto *parent=overlay->parentWidget();const int width=qMin(parent->width()-16,640);const int height=qMin(parent->height()-8,172);overlay->setGeometry(qMax(0,(parent->width()-width)/2),4,qMax(1,width),qMax(1,height));}
};
}
