// SPDX-License-Identifier: MIT
#pragma once

namespace OpenGateTest {
template<class Check,class Settle>
void checkNativeDockParity(PanelControls &controls,QWidget *page,QAction *nativeReturn,
                           bool restart,Check check,Settle settle) {
    using namespace Unbound;
    auto binding=component<NativeWorkspaceBinding>(&controls);
    check(binding && nativeReturn,"dock parity uses the assembled native workspace commands");
    if (!binding || !nativeReturn) return;
    auto nativeLeaf=[&](const QString &name) { return page->findChild<QWidget *>(name); };
    auto destination=[&](const QPoint &point) { return windowDockDestination(page->window(),point,nullptr,DropPlacement::None); };
    const auto attach=[&](const QString &id,const std::function<QPoint()> &point) {
        auto floatButton=controls.findChild<QPushButton *>("undock_"+id);
        if (!floatButton) return false;
        floatButton->click(); settle(400);
        auto host=dynamic_cast<WorkspaceFloatingHost *>(page->window()->findChild<QWidget *>("unboundFloating_"+id));
        auto drop=destination(point());
        if (!host || !host->attachRequested || !drop.surface || drop.drop.placement==DropPlacement::None) return false;
        const auto edge=drop.drop.placement==DropPlacement::Tab ? Qt::Edge(0) :
            drop.drop.placement==DropPlacement::Left ? Qt::LeftEdge :
            drop.drop.placement==DropPlacement::Right ? Qt::RightEdge :
            drop.drop.placement==DropPlacement::Above ? Qt::TopEdge : Qt::BottomEdge;
        host->attachRequested(drop.surface,edge);
        settle(500);
        return binding->contains(id);
    };
    if (!restart) {
        nativeReturn->trigger();settle(400);
        auto source=nativeLeaf("widgetEditSourcePlayer");
        check(source && attach("widgetEditTimelinePlayer",[source] {return source->mapToGlobal(source->rect().center());}),
              "Program Monitor tabs into Source Monitor through the shared drop policy");
        auto index=nativeLeaf("frameEditPageEditIndex");
        check(index && attach("widgetEditInspector",[index] {return index->mapToGlobal(index->rect().center());}),
              "the untouched native Index shell still takes a drop after a different pane has tabs");
        check(attach("frameEditAudioMeter",[page] {
            const auto bounds=nativeWorkspaceDockBounds(page);
            return QPoint(bounds.left()+2,bounds.center().y());
        }),
              "a workspace edge accepts Mixer while both native regions remain docked");
    }
    const auto plans=NativeWorkspaceLayoutPlan::layouts(binding->saved());
    bool viewers=false,index=false,edge=false;
    for (const auto &region:plans) {
        const auto names=NativeWorkspaceLayoutPlan::members(region);
        viewers|=region["anchor"]=="widgetEditSourcePlayer" && names.contains("widgetEditTimelinePlayer");
        index|=region["anchor"]=="frameEditPageEditIndex" && names.contains("widgetEditInspector");
        edge|=region["anchor"].toString().isEmpty() && names.contains("frameEditAudioMeter");
    }
    check(plans.size()==3 && viewers && index && edge,
          "each native group and the workspace edge keep independent ownership and saved membership");
    auto timeline=nativeLeaf("frameConformTimelines");
    check(timeline && destination(timeline->mapToGlobal(timeline->rect().center())).surface==timeline,
          "an untouched pane inside the native remainder still exposes its tab zone");
    if (!restart) return;
    nativeReturn->trigger();settle(650);
    QWidget *indexShell=nativeLeaf("frameEditPageEditIndex");
    auto source=nativeLeaf("widgetEditSourcePlayer");
    check(!binding->active() && indexShell && indexShell->layout() &&
          indexShell->parentWidget()->objectName()=="frameEditPageWidgetsContainer" &&
          indexShell->findChild<QPushButton *>("fixtureNativeIndex") && source && source->parentWidget()==page &&
          timeline && timeline->parentWidget()==page,
          "Original UI returns every region to its actual native owner after a fresh-process restore");
}
}
