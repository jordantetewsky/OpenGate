// SPDX-License-Identifier: MIT
#pragma once
#include "speededitormonitorfeed.h"
#include "speededitorprecisioncontrols.h"
#include "speededitorassignmentpreview.h"
#include "markercolorcommands.h"
#include "trackpadgestureart.h"
#include "clipcolorarc.h"
#include <QLabel>
#include <QBoxLayout>
#include <QSplitter>
#include <QTimer>
#include <QElapsedTimer>

namespace Unbound {
// The right pane draws only the delivered action. Preview artwork and
// swatches come from the same renderers used by the trackpad monitor.
class SpeedEditorActionView : public QWidget {
public:
    explicit SpeedEditorActionView(QWidget *parent):QWidget(parent) {
        setObjectName("openGateSpeedEditorAction");
        setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Ignored);
        timer.setInterval(16);
        connect(&timer,&QTimer::timeout,this,[this]{
            if(!animation.isValid() || animation.elapsed()>=420)timer.stop();
            update();
        });
    }
    void showAction(const QString &name,int steps,double dialAngle) {
        if(name!=action) {
            phase=0;
            timer.stop();
            animation.invalidate();
        }
        action=name;
        if(steps && (name=="JOG" || name=="SCRL" || name=="SHTL")) {
            phase=SpeedEditorKey::gripAngle(dialAngle);
        } else if(steps) {
            phase+=steps*.06;
            if(action.contains("Zoom"))phase=qBound(-1.5,phase,1.5);
            if(action.startsWith("Vertical Drag"))phase=steps<0?-6.28:6.28;
        } else if(action.contains("Split") || action.contains("Blade") || TrackpadGestureArt::selectionDirection(action)) {
            animation.start();
            timer.start();
        }
        update();
    }
    void color(const ClipColorArc::Frame &frame) {
        arc=frame;
        update();
    }
    void clear() {
        timer.stop();
        animation.invalidate();
        action.clear();
        arc={};
        phase=0;
        update();
    }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const auto area=QRectF(rect()).adjusted(2,2,-2,-2);
        if(area.width()<30 || area.height()<30)return;
        if(arc.index>=0 && action.contains("Color")) {
            ClipColorArc::draw(painter,area,arc,paint);
            return;
        }
        const auto progress=animation.isValid()?qMin(1.,animation.elapsed()/420.)*6.283185307179586:phase;
        TrackpadGestureArt::draw(painter,area,action,progress);
    }
private:
    QString action;
    double phase=0;
    QTimer timer;
    QElapsedTimer animation;
    ClipColorArc::Frame arc;
    ColorPresetPaint paint;
};

// The left pane is a read-only copy of the assignment diagram. Its labels
// update on saved profile/context changes, never on individual wheel ticks.
class SpeedEditorMonitorView : public QWidget {
public:
    explicit SpeedEditorMonitorView(QWidget *parent):QWidget(parent) {
        auto *layout=new QVBoxLayout(this);
        layout->setContentsMargins(0,0,0,0);
        auto *split=new QSplitter(Qt::Horizontal,this);
        split->setObjectName("openGateSpeedEditorMonitorSplit");
        split->setChildrenCollapsible(false);
        layout->addWidget(split,1);
        auto *left=new QWidget;
        auto *device=new QVBoxLayout(left);
        device->setContentsMargins(0,0,0,0);
        profile=new QLabel(left);
        profile->setObjectName("openGateSpeedEditorMonitorProfile");
        profile->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
        device->addWidget(profile);
        diagram=new SpeedEditorDiagram(left);
        diagram->makeMonitor();
        device->addWidget(diagram,1);
        auto *right=new QWidget;
        auto *result=new QVBoxLayout(right);
        result->setContentsMargins(0,0,0,0);
        details=new QLabel(tr("Waiting for Speed Editor"),right);
        details->setObjectName("openGateSpeedEditorMonitorInput");
        details->setTextFormat(Qt::PlainText);
        details->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
        result->addWidget(details);
        lastCommand=new QLabel(right);
        lastCommand->setObjectName("openGateSpeedEditorLastCommand");
        lastCommand->setTextFormat(Qt::PlainText);
        lastCommand->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
        result->addWidget(lastCommand);
        action=new SpeedEditorActionView(right);
        result->addWidget(action,1);
        split->addWidget(left);
        split->addWidget(right);
        precision=new SpeedEditorPrecisionControls(this);
        split->addWidget(precision->makePane(split));
        layout->addWidget(precision);
        split->setStretchFactor(0,3);
        split->setStretchFactor(1,2);
        split->setSizes({300,200,160});
        redraw.setSingleShot(true);
        connect(&redraw,&QTimer::timeout,this,[this]{present();});
        dialPulse.setSingleShot(true);
        connect(&dialPulse,&QTimer::timeout,this,[this]{present();});
    }
    void refresh() {
        precision->refresh();
        auto saved=SpeedEditorMonitorFeed::profile();
        const auto name=saved.value("name").toString(tr("Speed Editor"));
        profile->setText(profile->fontMetrics().elidedText(name,Qt::ElideRight,qMax(100,profile->width())));
        profile->setToolTip(name);
        if(!context.isEmpty() && context!="Application")
            saved["controls"]=SpeedEditorProfile::previewControls(saved["controls"].toObject(),context);
        SpeedEditorAssignmentPreview::apply(diagram,saved,title,SpeedEditorMonitorFeed::unavailable);
    }
    void color(const ClipColorArc::Frame &frame) {action->color(frame);}
    void receive(const SpeedEditorMonitorFeed::Frame &next) {
        if(context!=next.context) {
            context=next.context;
            refresh();
        }
        input=next;
        if(!next.steps && !next.key.isEmpty() && next.key!="dial")last=next.key;
        if(next.steps) {
            // The device diagram follows the physical turn for every command.
            angle=std::fmod(angle+next.steps*6.283185307179586/72.,6.283185307179586);
            dialPulse.start(100);
        }
        if(!next.command.isEmpty() && next.result!="Cancelled" && next.result!="Selector unavailable" &&
           (next.result=="invoked" || !TrackpadGestureArt::selectionDirection(next.command)) &&
           next.result!="Selector inactive") {
            command=title(next.command);
            if(next.command==SpeedEditorDialCommands::zoomBoth && next.steps)
                command=next.steps>0?"Timeline Zoom In":"Timeline Zoom Out";
            if(next.command==SpeedEditorDialCommands::move || next.command.startsWith("horizontal-drag-"))
                command="Drag Selected Clips";
            if(next.command.startsWith("vertical-drag-"))command=next.command.endsWith("up")?"Vertical Drag Up":"Vertical Drag Down";
            action->showAction(command,next.steps,angle);
        } else if(next.result=="Native Resolve input" && next.gesture!="Release" && !next.key.isEmpty()) {
            const auto *held=next.steps && next.held.size()==1?SpeedEditorNativeCommands::forKey(next.held.first()):nullptr;
            command=held && held->lifecycle==SpeedEditorNativeCommands::Lifecycle::BeginDialEnd?
                held->name:speedEditorControlName(next.steps?next.mode:next.key);
            action->showAction(command,next.steps,angle);
        }
        if(!redraw.isActive())redraw.start(16);
    }
    void clear(bool retainCommand=false) {
        redraw.stop();
        dialPulse.stop();
        input={};
        angle=0;
        last.clear();
        diagram->showInput({},{},{},0,false);
        if(!retainCommand) {
            command.clear();
            lastCommand->clear();
            action->clear();
        }
        details->setText(tr("Waiting for Speed Editor"));
    }
private:
    QLabel *profile,*details,*lastCommand;
    SpeedEditorDiagram *diagram;
    SpeedEditorActionView *action;
    SpeedEditorPrecisionControls *precision;
    QTimer redraw,dialPulse;
    SpeedEditorMonitorFeed::Frame input;
    QString last,command,context;
    double angle=0;
    static QString title(const QString &id) {
        if(SpeedEditorDialCommands::clipColor(id))return tr("Clip Color Selector");
        if(MarkerColorCommands::isSelector(id))return tr("Marker Color");
        for(const auto &pair:SpeedEditorDialCommands::additions())if(pair.first==id)return pair.second;
        if(const auto *native=SpeedEditorNativeCommands::find(id))return native->name;
        if(id=="vertical-drag-up")return tr("Move Up");
        if(id=="vertical-drag-down")return tr("Move Down");
        if(TrackpadGestureArt::selectionDirection(id)>0)return tr("Forward on All Tracks");
        if(TrackpadGestureArt::selectionDirection(id)<0)return tr("Backward on All Tracks");
        if(id=="viewZoomSubZoomIn")return tr("Zoom In");
        if(id=="viewZoomSubZoomOut")return tr("Zoom Out");
        if(id=="editM2SplitClip")return tr("Split Clip");
        return QString(id).remove("OpenGate - ");
    }
    void present() {
        diagram->showInput(input.held,last,input.mode,angle,dialPulse.isActive());
        QStringList held;
        for(const auto &key:input.held)held.append(speedEditorControlName(key));
        if(held.isEmpty() && !input.key.isEmpty())held.append(speedEditorControlName(input.key));
        lastCommand->setText(lastCommand->fontMetrics().elidedText(command,Qt::ElideRight,qMax(60,lastCommand->width())));
        lastCommand->setToolTip(command);
        const QStringList lines{held.join(" + "),input.gesture,input.result};
        const auto text=lines.join(" · ");
        details->setText(details->fontMetrics().elidedText(text,Qt::ElideRight,qMax(60,details->width())));
        details->setToolTip(text);
    }
};
}
