// SPDX-License-Identifier: MIT
#pragma once
#include "trackpadmonitorfeed.h"
#include "speededitormonitorview.h"
#include <QComboBox>
#include "gesturespeedcontrols.h"
#include "trackpadgestureart.h"
#include "clipcolorarc.h"
#include <QPainter>
#include <QElapsedTimer>
#include <cmath>
#include <algorithm>
#include <QTimer>
#include <QWidget>
#include <QCheckBox>
#include <QResizeEvent>

namespace Unbound {
// A real-time view of the admitted gesture and command. No timer or feed
// subscription survives a hide; paint requests are coalesced only when visible.
class TrackpadGestureMonitor : public QWidget {
public:
    explicit TrackpadGestureMonitor(QWidget *parent):QWidget(parent) {
        device=new QComboBox(this);
        device->setObjectName("openGateMonitorDevice");
        device->addItems({tr("Auto"),tr("Trackpad"),tr("Speed Editor")});
        connect(device,qOverload<int>(&QComboBox::currentIndexChanged),this,[this](int index){
            selectDevice(index==2 || (index==0 && lastWasEditor));
        });
        speeds=new GestureSpeedControls(this);
        setMinimumSize(270,210);setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);sticky=new QCheckBox(tr("Keep last mapped tool visible"),this);sticky->setChecked(true);connect(sticky,&QCheckBox::toggled,this,[this]{update();});redraw.setSingleShot(true);redraw.setInterval(33);
        connect(&redraw,&QTimer::timeout,this,[this]{
            if(animation.isValid()){
                const auto duration = navigating ? 100. : 420.;
                animationPhase=std::min(1.,animation.elapsed()/duration)*6.283185307179586;
                if(animation.elapsed()<duration)redraw.start();else animation.invalidate();
            }
            update();
        });
    }
    QSize sizeHint() const override {return QSize(320,250);}
    ~TrackpadGestureMonitor() override {
        if(subscribed) { TrackpadMonitorFeed::subscribe({}); SpeedEditorMonitorFeed::subscribe({}); ClipColorArc::observe({}); }
    }
protected:
    void showEvent(QShowEvent *) override {
        selectDevice(device->currentIndex()==2 || (device->currentIndex()==0 && lastWasEditor));
        SpeedEditorMonitorFeed::subscribe([this](const auto &event){
            if(!event.key.isEmpty() || event.steps)lastWasEditor=true;
            else if(!lastWasEditor && device->currentIndex()==0)return;
            if(device->currentIndex()==1)return;
            selectDevice(true);
            editor->receive(event);
            speeds->highlight(!event.steps?GestureSpeed::Action::None:
                SpeedEditorDialCommands::drag(event.command)?GestureSpeed::Action::Drag:
                SpeedEditorDialCommands::edit(event.command) || (event.command.isEmpty() &&
                    (event.mode=="jog" || event.mode=="scrl"))?GestureSpeed::Action::Jog:GestureSpeed::Action::None);
        },[this]{
            if(editor && editor->isVisible())editor->refresh();
        });
        ClipColorArc::observe([this](const ClipColorArc::Frame &next) {
            arc = next;
            if(editor && editor->isVisible())editor->color(arc);
            if (!arc.active && arc.index < 0 && colorAction(frame.action))
                frame.action.clear();
            update();
        });
        if (auto display = ColorDisplaySettings::shared(); display && !displayObserved) {
            displayObserved = true;
            display->subscribe(this,[this](bool){if (isVisible() && arc.index >= 0) update();});
        }
        subscribed=true;TrackpadMonitorFeed::subscribe([this](const auto &next){
            // Contact and momentum from an earlier flick must not steal Auto
            // from the wheel. A pinch or a routed gesture is new input.
            const bool gesture=next.fingers>=3 && !next.coasting &&
                (next.delta || next.navigationStep || !next.gesture.isEmpty());
            if(gesture || (next.fingers==2 && next.magnification!=0)) {
                lastWasEditor=false;
                if(!device->currentIndex())selectDevice(false);
            }
            if(editor && editor->isVisible())return;
            if(!next.failure.isEmpty())lastFailure=next.failure;
            else if(next.fingers>=3)lastFailure.clear();
            if(!next.bindingSource.isEmpty())lastSource=next.bindingSource;
            else if(next.fingers>=3)lastSource.clear();
            if(next.fingers>0 && frame.fingers==0){trails={};if(frame.coasting)clickPulse=false;}
            const auto actionName=next.action.toLower();
            const bool select=TrackpadGestureArt::selectionDirection(next.action) && next.failure.isEmpty();
            const bool oneShot= select || actionName.contains("split") || actionName.contains("blade") || actionName.contains("undo") || actionName.contains("redo");
            if(!next.action.isEmpty() && (next.action!=frame.action || next.navigationStep || select)){
                if(next.action!=lastAction)angle=0;
                animation.invalidate();animationPhase=0;
                navigating=next.navigationStep;
                if(oneShot || navigating)animation.start();
            }
            const bool pinch=next.fingers==2 && next.magnification!=0;
            if(pinch && !frame.magnification){trails={};angle=0;}
            speeds->highlight(next.speedAction);
            frame=next;if(!frame.fingers)trails={};const bool jog=actionName.contains("jog") || actionName.contains("scrub");
            angle+=next.delta*(jog?6.283185307179586/32.:.06);
            if(jog && next.delta)clickPulse=true;
            if(pinch){
                angle=std::clamp(angle+next.magnification*3.,-2.,2.);
                if(frame.pointCount!=2){
                    const auto spacing=float(std::clamp(.17*std::exp(angle*.4),.06,.40));
                    frame.points={.5f-spacing,.5f,.5f+spacing,.5f};frame.pointCount=2;
                }
            }
            if(!next.action.isEmpty() && !colorAction(next.action)) {
                lastAction=next.action;
                if (!arc.active) arc = {};
            }
            for(int i=0;frame.fingers && i<frame.pointCount && i<4;++i){auto &trail=trails[i];trail.append(QPointF(frame.points[i*2],1-frame.points[i*2+1]));if(trail.size()>48)trail.removeFirst();}
            if(!redraw.isActive())redraw.start();
        });
        update();
    }
    void hideEvent(QHideEvent *) override {
        SpeedEditorMonitorFeed::subscribe({});
        if(editor)editor->clear(sticky->isChecked());
        if(subscribed){TrackpadMonitorFeed::subscribe({});ClipColorArc::observe({});}arc={};subscribed=false;redraw.stop();clickPulse=false;animation.invalidate();animationPhase=0;frame={};trails={};speeds->highlight(GestureSpeed::Action::None);
    }
    void resizeEvent(QResizeEvent *event) override {
        device->setGeometry(width()-126,3,116,24);
        if(editor)editor->setGeometry(10,32,width()-20,height()-132);
        sticky->setGeometry(10,height()-25,width()-20,22);
        speeds->setGeometry(10,height()-94,width()-20,64);
        QWidget::resizeEvent(event);
    }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);p.fillRect(rect(),palette().color(QPalette::Window));
        const auto fg=palette().color(QPalette::WindowText);
        if(editor && editor->isVisible()) {
            p.setPen(fg);
            p.drawText(QRect(10,4,width()-142,23),Qt::AlignVCenter,tr("Speed Editor"));
            return;
        }
        const QRectF canvas(10,30,std::max(1,width()-20),std::max(1,height()-155));
        p.setPen(QPen(QColor(105,115,126),1));p.setBrush(QColor(19,23,27));p.drawRoundedRect(canvas,5,5);
        if (arc.active || (arc.index >= 0 && sticky->isChecked())) {
            ClipColorArc::draw(p, canvas.adjusted(4,4,-4,-4), arc, arcPaint);
            p.setPen(fg);
            const bool marker=!arc.swatches[arc.index].markerColor.isEmpty();
            p.drawText(QRect(10,4,width()-142,23), Qt::AlignVCenter,
                       p.fontMetrics().elidedText(marker?tr("Marker Color Selector"):tr("Clip Color Selector"),Qt::ElideRight,width()-142));
            p.drawText(QRect(10,height()-117,width()-20,20), Qt::AlignVCenter,
                arc.active ? tr("Right-click to cancel") : arc.swatches[arc.index].paint.name);
            return;
        }
        const bool active=frame.coasting || frame.fingers>=3 || (frame.fingers==2 && frame.magnification!=0);
        const QString action=active && !frame.action.isEmpty()?frame.action:sticky->isChecked()?lastAction:QString();
        const bool assigned=!action.isEmpty() && action!=tr("Unassigned");
        const auto inner=canvas.adjusted(8,8,-8,-8);
        QRectF artwork=inner,surface=inner;
        if(assigned) {
            const bool stacked=inner.height()>inner.width()*1.05;
            const double contactExtent=stacked?std::min(inner.height()*.28,inner.width()*.60):
                std::min(inner.width()*.30,inner.height()*.64);
            if(stacked) {
                artwork.setHeight(std::max(1.,inner.height()-contactExtent));
                surface.setTop(artwork.bottom());
            } else {
                artwork.setWidth(std::max(1.,inner.width()-contactExtent));
                surface.setLeft(artwork.right());
            }
            TrackpadGestureArt::draw(p,artwork,action,animation.isValid() || animationPhase>0?animationPhase:angle,false,clickPulse);
        }
        if(active && frame.fingers)TrackpadGestureArt::drawTouches(p,surface,trails,frame.pointCount);
        p.setPen(fg);
        const auto title=frame.coasting?tr("Jog wheel · Flick"):active?tr("%1-finger · %2").arg(frame.fingers).arg(frame.gesture.isEmpty()?tr("Recognizing gesture"):frame.gesture):tr("Waiting for gesture");
        p.drawText(QRect(10,4,width()-142,23),Qt::AlignLeft|Qt::AlignVCenter,p.fontMetrics().elidedText(title,Qt::ElideRight,width()-142));
        const auto source=active?frame.bindingSource:sticky->isChecked()?lastSource:QString{};
        const auto failure=active?frame.failure:sticky->isChecked()?lastFailure:QString{};
        if(!failure.isEmpty()) {
            p.setPen(QColor("#f6ad84"));
            p.drawText(canvas.adjusted(12,12,-12,-12),Qt::AlignCenter|Qt::TextWordWrap,failure);
        }
        QString details=action;
        if(!source.isEmpty()) {
            auto layer=source.section(':',-1);
            layer.replace("default",tr("No modifier")).replace("shift",tr("Shift")).replace("+"," + ");
            details+="  ·  "+(source.contains(':')?source.section(':',1,1):tr("Application"))+" · "+layer;
        }
        if(frame.delta && failure.isEmpty())details+=tr("  ·  %1 increments").arg(frame.delta);
        p.setPen(fg);
        p.drawText(QRect(10,height()-117,width()-20,20),Qt::AlignLeft|Qt::AlignVCenter,
                   p.fontMetrics().elidedText(details,Qt::ElideRight,width()-20));
        if(clickPulse){clickPulse=false;if(!redraw.isActive())redraw.start();}
    }
private:
    GestureSpeedControls *speeds;
    QComboBox *device;
    SpeedEditorMonitorView *editor=nullptr;
    bool lastWasEditor=false;
    void selectDevice(bool speedEditor) {
        if(!isVisible())return;
        if(editor && editor->isVisible()==speedEditor)return;
        if(speedEditor && !editor) {
            editor=new SpeedEditorMonitorView(this);
            editor->setGeometry(10,32,width()-20,height()-132);
            editor->hide();
        }
        if(editor && editor->isHidden()==speedEditor) {
            editor->setVisible(speedEditor);
            if(speedEditor) {
                editor->refresh();
                editor->color(arc);
            }
            else editor->clear(sticky->isChecked());
        }
        sticky->setVisible(!speedEditor);
        update();
    }
    TrackpadMonitorFeed::Frame frame;TrackpadGestureArt::Trails trails;QCheckBox *sticky;QString lastAction;
    QString lastSource,lastFailure;
    static bool colorAction(const QString &action) {
        return action=="Clip Color Selector" || action=="Add / Edit Marker Color" ||
               action=="Marker Color Selector";
    }
    ClipColorArc::Frame arc;
    ColorPresetPaint arcPaint;
    bool displayObserved=false;
    bool navigating=false;
    QTimer redraw;QElapsedTimer animation;double animationPhase=0;
    bool subscribed=false,clickPulse=false;
    double angle=0;
};
}
