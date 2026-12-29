// SPDX-License-Identifier: MIT
#pragma once
#include "trackpadmonitorfeed.h"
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
        if(subscribed) { TrackpadMonitorFeed::subscribe({}); ClipColorArc::observe({}); }
    }
protected:
    void showEvent(QShowEvent *) override {
        ClipColorArc::observe([this](const ClipColorArc::Frame &next) {
            arc = next;
            if (!arc.active && arc.index < 0 && colorAction(frame.action))
                frame.action.clear();
            update();
        });
        if (auto display = ColorDisplaySettings::shared(); display && !displayObserved) {
            displayObserved = true;
            display->subscribe(this,[this](bool){if (isVisible() && arc.index >= 0) update();});
        }
        subscribed=true;TrackpadMonitorFeed::subscribe([this](const auto &next){
            if(!next.failure.isEmpty())lastFailure=next.failure;
            else if(next.fingers>=3)lastFailure.clear();
            if(!next.bindingSource.isEmpty())lastSource=next.bindingSource;
            else if(next.fingers>=3)lastSource.clear();
            if(next.fingers>0 && frame.fingers==0){trails={};if(frame.coasting)clickPulse=false;}
            const auto actionName=next.action.toLower();
            const bool oneShot= actionName.contains("split") || actionName.contains("blade") || actionName.contains("undo") || actionName.contains("redo");
            if(!next.action.isEmpty() && (next.action!=frame.action || next.navigationStep)){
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
        if(subscribed){TrackpadMonitorFeed::subscribe({});ClipColorArc::observe({});}arc={};subscribed=false;redraw.stop();clickPulse=false;animation.invalidate();animationPhase=0;frame={};trails={};speeds->highlight(GestureSpeed::Action::None);
    }
    void resizeEvent(QResizeEvent *event) override {
        sticky->setGeometry(10,height()-25,width()-20,22);
        speeds->setGeometry(10,height()-94,width()-20,64);
        QWidget::resizeEvent(event);
    }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);p.fillRect(rect(),palette().color(QPalette::Window));
        const auto fg=palette().color(QPalette::WindowText);
        const QRectF canvas(10,30,std::max(1,width()-20),std::max(1,height()-155));
        p.setPen(QPen(QColor(105,115,126),1));p.setBrush(QColor(19,23,27));p.drawRoundedRect(canvas,5,5);
        if (arc.active || (arc.index >= 0 && sticky->isChecked())) {
            ClipColorArc::draw(p, canvas.adjusted(4,4,-4,-4), arc, arcPaint);
            p.setPen(fg);
            const bool marker=!arc.swatches[arc.index].markerColor.isEmpty();
            p.drawText(QRect(10,4,width()-20,23), Qt::AlignVCenter,
                       marker?tr("Marker Color Selector"):tr("Clip Color Selector"));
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
        p.setPen(fg);p.drawText(QRect(10,4,width()-20,23),Qt::AlignLeft|Qt::AlignVCenter,frame.coasting?tr("Jog wheel · Flick"):active?tr("%1-finger · %2").arg(frame.fingers).arg(frame.gesture.isEmpty()?tr("Recognizing gesture"):frame.gesture):tr("Waiting for gesture"));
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
