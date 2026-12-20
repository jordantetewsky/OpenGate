// SPDX-License-Identifier: MIT
#pragma once
#include "dividerinteractionchecks.h"
// Reuse the assembled native-entry fixture and its production controller. These
// checks exercise the public header and actual floating-host attachment callback.
template<class Check>
void checkUnifiedNativeWorkspace(PanelControls &controls,QWidget &main,QWidget *page,
                                QWidget *source,QWidget *timeline,QMenu *ui,Check check) {
    using namespace Unbound;
    auto headers=component<WorkspaceHeaders>(&controls);
    auto binding=component<NativeWorkspaceBinding>(&controls);
    auto header=component<PinnedWorkspaceHeader>(&controls);
    auto nativeReturn=ui->findChild<QAction *>("unboundRestoreNativeWorkspace");
    check(headers && binding && header && nativeReturn,"unified native flow retains existing owners and recovery");
    if(!headers || !binding || !header || !nativeReturn)return;
    QPointer<QWidget> originalToolbar=header->toolbar?header->toolbar():nullptr;
    QPointer<QToolButton> originalDoor=main.findChild<QToolButton *>("openGateToolbarDoor_widgetEditSourcePlayer");
    auto checkHeader=[&] {
        check(originalToolbar && header->toolbar && header->toolbar()==originalToolbar &&
              originalDoor && main.findChild<QToolButton *>("openGateToolbarDoor_widgetEditSourcePlayer")==originalDoor,
              "native and arranged workspaces reuse the identical OpenGate header and its controls");
        if(!originalToolbar)return;
        const auto buttons=originalToolbar->findChildren<QAbstractButton *>();
        for(int i=0;i<buttons.size();++i)if(buttons[i]->isVisible())
            for(int j=i+1;j<buttons.size();++j)if(buttons[j]->isVisible()) {
                const QRect a(buttons[i]->mapToGlobal(QPoint()),buttons[i]->size());
                const QRect b(buttons[j]->mapToGlobal(QPoint()),buttons[j]->size());
                check(!a.intersects(b),"visible OpenGate header buttons and project title do not overlap");
            }
    };
    const auto originalSize=main.size();
    for(int width:{900,1440,originalSize.width()}){main.resize(width,originalSize.height());settle(300);checkHeader();}
    auto original=page->layout();
    const auto margins=original->contentsMargins();
    QWidget strip(&main);strip.setObjectName("UiProjectsMainBarImp");
#ifdef Q_OS_WIN
    new QHBoxLayout(&strip);
#endif
    strip.setGeometry(0,page->mapTo(&main,QPoint()).y(),main.width(),36);strip.show();settle(300);
    check(page->layout()==original && source->parentWidget()==page,
          "native header clearance preserves original layout and panel ownership");
    check(original->contentsMargins().top()>=36,
          "native layout reserves the real header region before any arrangement is loaded");
    check(source->mapTo(&main,QPoint()).y()>=strip.geometry().bottom()+1,
          "native panels cannot overlap the OpenGate header region");
    const auto titlePanelsAvailable = [&] {
#ifdef Q_OS_WIN
        const auto button = strip.findChild<QToolButton *>("openGateTitlePanels", Qt::FindDirectChildrenOnly);
        return button && button->isVisibleTo(&main) && !button->geometry().isEmpty();
#else
        return !nativeHeaderMenuFrameForTest(&main).isEmpty();
#endif
    };
    check(titlePanelsAvailable(),"native workspace exposes OpenGate Panels in its title bar");
    strip.hide();settle(300);
    check(original->contentsMargins()==margins,"header clearance releases only its own reserved space");
#ifdef Q_OS_WIN
    // The Windows title button lives in an actual Resolve project strip.
    // Keep the simulated strip visible above the page for the restore checks.
    strip.move(0, page->mapTo(&main, QPoint()).y() - strip.height());
    strip.show();settle(300);
#endif
    auto toggle=[&](const QString &label) {
        QMenu menu;headers->populate(&menu,&main);
        for(auto action:menu.actions())if(action->text()==label){action->trigger();settle(300);return true;}
        return false;
    };
    const int width=timeline->width();
    check(toggle("Source Monitor") && source->isHidden(),"native header hides the original source panel");
    check(timeline->width()>width && page->layout()==original,"remaining native content fills the hidden panel's space");
    check(toggle("Source Monitor") && source->isVisible(),"same header recalls the original native panel");
    const QList<Qt::Edge> edges{Qt::LeftEdge,Qt::RightEdge,Qt::TopEdge,Qt::BottomEdge};
    for(auto edge:edges) {
        auto door=dynamic_cast<NativeUndockButton *>(main.findChild<QToolButton *>("openGateToolbarDoor_widgetEditSourcePlayer"));
        check(door && bool(door->drag),"native toolbar supplies direct drag without an activation step");
        if(!door || !door->drag)break;
        door->drag(door->mapToGlobal(QPoint()));settle(350);
        auto floating=dynamic_cast<WorkspaceFloatingHost *>(source->window());
        const auto bounds=nativeWorkspaceDockBounds(page);
        QPoint pointer=bounds.center();
        if(edge==Qt::LeftEdge)pointer.setX(bounds.left()+2);
        if(edge==Qt::RightEdge)pointer.setX(bounds.right()-2);
        if(edge==Qt::TopEdge)pointer.setY(bounds.top()+2);
        if(edge==Qt::BottomEdge)pointer.setY(bounds.bottom()-2);
        auto hit=selectNativeDockScope(&main,pointer);
        check(floating && floating!=&main && hit.surface==page && binding->ownsTarget(hit.surface),
              "each native content edge resolves to the existing workspace owner");
        check(!selectNativeDockScope(&main,QPoint(bounds.center().x(),bounds.top()-1)).surface,
              "reserved header space never becomes a native docking target");
        if(floating && floating!=&main && hit.surface && floating->attachRequested)
            floating->attachRequested(hit.surface,edge);
        settle(400);
        check(binding->contains("widgetEditSourcePlayer") && source->window()==&main,
              "native content-edge drop attaches through the production release route");
        if(auto arrangement=component<NativeArrangement>(binding))
            OpenGateTest::continuousDividerChecks(*binding,*arrangement,check);
        checkHeader();
        check(original->parentWidget() && original->parentWidget()->isVisible() && timeline->isVisible(),
              "edge docking retains the visible original native layout and its remaining controls");
        const auto retainedHost=source->window();
        check(toggle("Source Monitor") && !source->isVisible(),"header hides an edge-docked panel");
        check(toggle("Source Monitor") && source->isVisible() && source->window()==retainedHost,
              "header recalls the same edge-docked placement");
        nativeReturn->trigger();settle(500);
        check(page->layout()==original && source->parentWidget()==page && timeline->parentWidget()==page,
              "original native layout restores exact owners after every edge drop");
        check(titlePanelsAvailable(),"OpenGate header remains accessible after native restoration");
        checkHeader();
    }
    // A page with no eligible visible leaves must still offer its content edges.
    auto hideSource=controls.findChild<QPushButton *>("undock_widgetEditSourcePlayer");
    if(hideSource)hideSource->click();settle(300);
    auto floating=dynamic_cast<WorkspaceFloatingHost *>(source->window());
    const auto others=page->findChildren<QWidget *>(QString(),Qt::FindDirectChildrenOnly);
    QList<QPointer<QWidget>> hidden;
    for(auto widget:others)if(widget->isVisible()){hidden.append(widget);widget->hide();}
    binding->refreshNativeTargets(page);settle();
    const auto bounds=nativeWorkspaceDockBounds(page);
    auto hit=selectNativeDockScope(&main,QPoint(bounds.left()+2,bounds.center().y()));
    check(hit.surface==page && hasNativeDockTargets(&main),"vacant native workspace remains a drop destination");
    if(floating && floating!=&main && hit.surface && floating->attachRequested)floating->attachRequested(hit.surface,Qt::LeftEdge);
    settle(350);
    check(binding->contains("widgetEditSourcePlayer"),"panel can return to native space with no visible native leaves");
    nativeReturn->trigger();settle(400);
    for(auto widget:hidden)if(widget)widget->show();
    binding->refreshNativeTargets(page);settle(300);
    check(page->layout()==original && source->parentWidget()==page,"vacant-page drop remains reversible");
}
