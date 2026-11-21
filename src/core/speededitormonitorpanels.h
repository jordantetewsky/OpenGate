// SPDX-License-Identifier: MIT
#pragma once
#include "speededitormonitorwidget.h"
#include "ownedpanelsurfaces.h"
namespace Unbound {
// Lazily creates two independent monitor surfaces. No keyboard editor ownership;
// their normal panel sessions own geometry, visibility and workspace placement.
class SpeedEditorMonitorPanels {
public:
    explicit SpeedEditorMonitorPanels(SpeedEditorMonitor::Port port={}):port(std::move(port)){}
    ~SpeedEditorMonitorPanels(){if(!abandoned)for(auto &surface:surfaces){delete surface.content;delete surface.parking;}}
    void registerWith(OwnedPanelSurfaces &registry) {
        for(int i=0;i<2;++i)registry.add({id(i),label(i),true,
            [this,i](QWidget *page,QString &error){return ensure(i,page,error);},{},true});
    }
    static QString id(int index){return index==0?QString("openGateSpeedEditorShortcutsMonitor"):QString("openGateSpeedEditorInputMonitor");}
    static QString label(int index){return index==0?QString("Speed Editor Shortcuts"):QString("Speed Editor Input");}
    void abandonForQuit(){abandoned=true;for(auto &surface:surfaces)if(surface.content)surface.content->stop();}
private:
    struct Surface {QPointer<QWidget> parking;QPointer<SpeedEditorMonitorWidget> content;};
    Surface surfaces[2];SpeedEditorMonitor::Port port;bool abandoned=false;
    QWidget *ensure(int index,QWidget *page,QString &error) {
        auto &surface=surfaces[index];if(surface.content)return surface.content;
        if(!page){error="The workspace is not available.";return nullptr;}
        surface.parking=new QWidget(page);surface.parking->hide();
        surface.content=new SpeedEditorMonitorWidget(index==0?SpeedEditorMonitorWidget::Kind::Shortcuts:SpeedEditorMonitorWidget::Kind::Activity,port,surface.parking);
        surface.content->setObjectName(id(index));surface.content->setProperty("openGateReachableOverflow",true);
        surface.content->setProperty("openGateMinimumContentScale",1.0);surface.content->hide();return surface.content;
    }
};
}
