// SPDX-License-Identifier: MIT
#pragma once
#include "speededitormonitorprojection.h"
#include "speededitorassignmentpreview.h"
#include <QElapsedTimer>
#include <QLabel>
#include <QPointer>
#include <QShowEvent>
#include <QTimer>
#include <QTreeWidget>
#include <QVBoxLayout>
namespace Unbound {
// Presents either current-context shortcuts or physical input animation. Timers
// and observation leases exist only while this independent panel is visible.
class SpeedEditorMonitorWidget : public QWidget {
public:
    enum class Kind { Shortcuts, Activity };
    SpeedEditorMonitorWidget(Kind kind,SpeedEditorMonitor::Port port,QWidget *parent=nullptr)
        :QWidget(parent),kind(kind),port(std::move(port)) {
        auto layout=new QVBoxLayout(this);layout->setContentsMargins(12,12,12,12);
        heading=new QLabel(this);heading->setWordWrap(true);layout->addWidget(heading);
        if(kind==Kind::Shortcuts) {
            table=new QTreeWidget(this);table->setObjectName("openGateSpeedEditorShortcutMonitorRows");
            table->setColumnCount(6);table->setHeaderLabels({"Button","Single press / Dial left","Double press / Dial right","Hold","Hold + dial left","Hold + dial right"});
            table->setRootIsDecorated(false);table->setAlternatingRowColors(true);table->setEditTriggers(QAbstractItemView::NoEditTriggers);
            table->setUniformRowHeights(true);layout->addWidget(table,1);
        } else {
            diagram=new SpeedEditorDiagram(this);layout->addWidget(diagram,1);
            diagram->setAttribute(Qt::WA_TransparentForMouseEvents);
            for(const auto &key:diagram->keyIds())diagram->button(key)->setFocusPolicy(Qt::NoFocus);
        }
        notice=new QLabel(this);notice->setWordWrap(true);layout->addWidget(notice);
        timer.setInterval(kind==Kind::Activity?33:250);elapsed.start();
        connect(&timer,&QTimer::timeout,this,[this]{refresh();});
        if(qApp)qApp->installEventFilter(this);
        resize(kind==Kind::Activity?QSize(900,570):QSize(1100,600));
    }
    ~SpeedEditorMonitorWidget() override {if(qApp)qApp->removeEventFilter(this);observe(false);}
    void stop() {stopped=true;timer.stop();observe(false);port={};}
    void refresh() {
        if(!visibleForUpdates())return;
        const QPointer<SpeedEditorMonitorWidget> guard(this);
        const auto source=port;
        auto input=source.input?source.input():SpeedEditorMonitor::Input{};if(!guard)return;
        if(observationEpoch!=input.observationEpoch) {
            observationEpoch=input.observationEpoch;seenPresses=input.presses;pulseUntil.clear();wheelSequence=input.wheelSequence;wheelUntil=0;
        }
        const auto now=elapsed.elapsed();
        // Shortcuts already refreshes on a 250 ms timer. Throttling that same
        // cadence again would skip coarse timer ticks that arrive a little early.
        if(kind==Kind::Shortcuts || lastMapping<0 || now-lastMapping>=250) {
            auto next=source.mapping?source.mapping():SpeedEditorMonitor::Mapping{};if(!guard)return;
            lastMapping=now;
            if(next.reason.isEmpty() && !next.profile.isEmpty()){mapping=std::move(next);reason.clear();}
            else {
                reason=next.reason.isEmpty()?QString("Runtime information is unavailable."):next.reason;
                if(!next.profile.isEmpty()){mapping.profile=next.profile;mapping.labels=next.labels;}
            }
        }
        if(mapping.profile!=drawnProfile || mapping.priority!=drawnContext || input.held!=drawnHeld || mapping.labels!=drawnLabels) {
            const auto projection=SpeedEditorMonitorProjection::make(mapping,input.held);
            projectionReason=projection.reason;
            if(projection.reason.isEmpty()) {
                if(diagram)SpeedEditorAssignmentPreview::apply(diagram,projection.preview,[this](const QString &id){return mapping.labels.value(id);});
                if(table) {
                    table->clear();
                    for(const auto &row:projection.rows) {
                        QStringList values{row.name};values.append(row.assignments);
                        if(row.behavior=="modifier")values.append("Hold as modifier");
                        auto item=new QTreeWidgetItem(table,values);
                        for(int column=0;column<values.size();++column)item->setToolTip(column,values[column]);
                    }
                    for(int i=0;i<5;++i)table->resizeColumnToContents(i);
                }
            } else {
                if(table)table->clear();
                if(diagram)for(const auto &key:diagram->keyIds())diagram->button(key)->setAssignmentPreview("Unavailable",{},projection.reason,false);
            }
            drawnProfile=mapping.profile;drawnContext=mapping.priority;drawnHeld=input.held;drawnLabels=mapping.labels;
        }
        QStringList modifiers;
        const auto controls=mapping.profile.value("controls").toObject();
        for(const auto &key:input.held)if(controls.value(key).toObject().value("behavior")=="modifier")modifiers.append(speedEditorControlName(key));
        heading->setText(mapping.profile.value("name").toString()+" · "+(mapping.context.label.isEmpty()?QString("Waiting for context"):mapping.context.label)+
            (modifiers.isEmpty()?QString():" · Holding "+modifiers.join(" + ")));
        if(diagram) {
            for(auto it=input.presses.begin();it!=input.presses.end();++it)if(seenPresses.value(it.key())!=it.value())pulseUntil[it.key()]=now+160;
            seenPresses=input.presses;
            for(const auto &key:diagram->keyIds())if(auto button=diagram->button(key)) {
                const bool down=input.held.contains(key) || (input.connected && pulseUntil.value(key)>now);
                if(button->isDown()!=down || button->isChecked()!=down){button->setDown(down);button->setChecked(down);button->update();}
                button->setModeActive(input.connected && projectionReason.isEmpty() && input.activeCustomModes.contains(key));
            }
            if(input.wheelSequence!=wheelSequence){wheelSequence=input.wheelSequence;wheelUntil=now+200;wheelDirection=input.wheelDirection;}
            if(auto dial=diagram->button("dial"))dial->setChecked(input.connected && now<wheelUntil);
        }
        const auto activity=!input.connected?QString("Speed Editor input is not connected to this monitor."):
            !input.known?QString("Waiting for physical input."):
            kind==Kind::Activity && now<wheelUntil?(wheelDirection<0?QString("Dial left"):wheelDirection>0?QString("Dial right"):QString("Dial movement")):
            kind==Kind::Activity?QString("Red: active custom dial mode. Outline: assigned dial mode."):QString("Saved assignments for the active native context. Hold a modifier to see its alternate functions.");
        notice->setText(!reason.isEmpty()?reason:!projectionReason.isEmpty()?projectionReason:!input.reason.isEmpty()?input.reason:activity);
    }
protected:
    bool eventFilter(QObject *object,QEvent *event) override {
        if(event->type()==QEvent::WindowStateChange && object==window())syncVisibility();
        return false;
    }
    void showEvent(QShowEvent *event) override {QWidget::showEvent(event);syncVisibility();}
    void hideEvent(QHideEvent *event) override {timer.stop();observe(false);QWidget::hideEvent(event);}
private:
    Kind kind;SpeedEditorMonitor::Port port;SpeedEditorMonitor::Mapping mapping;
    QLabel *heading,*notice;QTreeWidget *table=nullptr;SpeedEditorDiagram *diagram=nullptr;
    QTimer timer;QElapsedTimer elapsed;bool observing=false,stopped=false;qint64 lastMapping=-1,wheelUntil=0;int wheelDirection=0;quint64 wheelSequence=0;
    QJsonObject drawnProfile;QStringList drawnContext,drawnHeld;QHash<QString,QString> drawnLabels;
    QHash<QString,quint64> seenPresses;QHash<QString,qint64> pulseUntil;QString reason,projectionReason;
    quint64 observationEpoch=0;
    bool visibleForUpdates() const {return !stopped && isVisible() && window() && !window()->isMinimized();}
    void syncVisibility() {
        const auto visible=visibleForUpdates();const QPointer<SpeedEditorMonitorWidget> guard(this);
        observe(visible);if(!guard)return;
        if(visible){lastMapping=-1;timer.start();refresh();}else timer.stop();
    }
    void observe(bool value){if(observing==value)return;observing=value;if(port.observing)port.observing(value);}
};
}
