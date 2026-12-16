// SPDX-License-Identifier: MIT
#pragma once

namespace OpenGateTest {
template<class Check,class Settle>
void checkNativeViewerGap(PanelControls &controls,QWidget *page,QWidget *program,QAction &nativeReturn,
                          Check check,Settle settle) {
    auto binding=component<Unbound::NativeWorkspaceBinding>(&controls);
    auto layout=page->layout();
    QWidget row(page);
    row.setObjectName("frameEditPageWidgetsContainer");
    row.setMinimumSize(700,220);
    auto slot=layout->replaceWidget(program,&row,Qt::FindDirectChildrenOnly);
    check(slot && binding,"the native-gap fixture can use the real Program Monitor and dock handler");
    if (!slot || !binding) return;
    delete slot;

    QWidget index(&row),keyframes(&row),viewer(&row),inspectorHolder(&row),divider(&row);
    index.setObjectName("frameEditPageEditIndex");
    index.setGeometry(0,0,199,220);
    keyframes.setObjectName("frameEditPageKeyframeEditor");
    const QRect keyframeBounds(200,0,199,220);
    keyframes.setGeometry(keyframeBounds);
    viewer.setObjectName("frameEditPageVideoPlayers");
    const QRect viewerBounds(400,0,200,220);
    viewer.setGeometry(viewerBounds);
    (new QHBoxLayout(&viewer))->addWidget(program);
    inspectorHolder.setObjectName("frameEditPageInspector");
    inspectorHolder.setGeometry(601,0,99,220);
    auto inspector=new QWidget(&inspectorHolder);
    inspector->setObjectName("widgetEditInspector");
    (new QVBoxLayout(&inspectorHolder))->addWidget(inspector);
    divider.setObjectName("leftSideBarAnchor_Splitter");
    divider.setGeometry(397,0,7,220);
    index.show();keyframes.show();viewer.show();program->show();inspectorHolder.show();inspector->show();divider.show();row.show();
    nativeReturn.trigger();
    settle(500);
    auto drag=[&] {
        auto door=dynamic_cast<Unbound::NativeUndockButton *>(
            page->window()->findChild<QToolButton *>("openGateToolbarDoor_widgetEditTimelinePlayer"));
        if (!door || !door->drag) return false;
        door->drag(door->mapToGlobal(QPoint()));
        settle(450);
        return true;
    };
    auto fillsGap=[&] {
        return viewer.isHidden() && keyframes.geometry()==keyframeBounds.united(viewerBounds) &&
            divider.isHidden() && index.geometry()==QRect(0,0,199,220);
    };
    check(drag() && fillsGap(),"floating Program Monitor from Original UI expands Keyframes into the vacant native viewer rectangle");
    auto floated=dynamic_cast<Unbound::WorkspaceFloatingHost *>(program->window());
    if (floated && floated->attachRequested) floated->attachRequested(inspector,Qt::LeftEdge);
    settle(500);
    check(binding->scoped() && binding->contains("widgetEditTimelinePlayer") && fillsGap(),
          "scoped docking beside Inspector keeps the old viewer rectangle filled");
    check(drag() && !binding->contains("widgetEditTimelinePlayer") && fillsGap(),
          "floating Program Monitor again leaves the scoped native row filled");
    floated=dynamic_cast<Unbound::WorkspaceFloatingHost *>(program->window());
    if (floated) floated->close();
    settle(400);
    check(floated && fillsGap(),"closing the floating Program Monitor preserves the reclaimed native row");

    nativeReturn.trigger();
    settle(500);
    check(program->parentWidget()==&viewer && program->isVisible() && keyframes.geometry()==keyframeBounds &&
          !divider.isHidden(),"Original UI restores the native viewer and the former row geometry");
    program->setParent(page);
    delete layout->replaceWidget(&row,program,Qt::FindDirectChildrenOnly);
    program->show();
}
}
