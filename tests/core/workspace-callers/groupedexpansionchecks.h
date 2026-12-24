// SPDX-License-Identifier: MIT
#pragma once
#include <QSlider>
#include "../../../src/core/panelsession.h"
#ifdef Q_OS_MACOS
#include "../../platforms/macos/nativeclippingcheck.h"
#endif

namespace OpenGateTest {
// Simulate the native presentation callback at the actual ownership boundary.
// This does not assert that Resolve uses this callback in every reported case.
class SourceTransferFixture : public QStackedWidget {
public:
    using QStackedWidget::QStackedWidget;
    QPointer<QWidget> transport;
    bool hideOnTransfer=false,changeModeOnTransfer=false;
    bool event(QEvent *event) override {
        const bool result=QStackedWidget::event(event);
        if(event->type()==QEvent::ParentChange && transport) {
            if(hideOnTransfer)transport->hide();
            if(changeModeOnTransfer)if(auto stack=qobject_cast<QStackedWidget *>(transport.data()))stack->setCurrentIndex(1);
        }
        return result;
    }
};
template<class Turn,class Check>
void groupedExpansionChecks(QWidget *page,QBoxLayout *original,Turn turn,Check check) {
    using namespace Unbound;
    auto source=new SourceTransferFixture(page);source->setObjectName("stackedEditSourceOfflinePlayers");
    auto selected=new QWidget;auto selectedLayout=new QVBoxLayout(selected);
    selectedLayout->addWidget(new QLabel("Source picture"));
    auto transport=new QStackedWidget(selected);transport->setObjectName("transportSliderStackedWidget");
    auto scrub=new QSlider(Qt::Horizontal);scrub->setObjectName("transportSliderWidget");
    auto alternative=new QLabel("Other transport mode");transport->addWidget(scrub);transport->addWidget(alternative);
    selectedLayout->addWidget(transport);source->addWidget(selected);source->addWidget(new QLabel("Offline"));
    original->addWidget(source);source->transport=transport;source->show();turn();
    ManagedPanelSession session;check(session.undock(source,page,"Source Monitor").isEmpty(),"transport fixture acquires real Source session");
    QWidget destination(page->window(),Qt::Tool);destination.setAttribute(Qt::WA_DontShowOnScreen);destination.resize(800,600);
    auto layout=new QVBoxLayout(&destination);auto split=new QSplitter(Qt::Vertical,&destination);layout->addWidget(split);
    auto cell=new QWidget;cell->setObjectName("unboundGroupCell_transportFixture");split->addWidget(cell);split->addWidget(new QLabel("Sibling"));
    setNativeGroupSurfaceClipping(cell);
    check(session.attachToGroup(cell).isEmpty(),"transport fixture uses nested retained cell");
    destination.show();session.finishGroupTransfer();turn();source->hideOnTransfer=true;
    QPointer<QWidget> retainedExpansion;
    for(bool initiallyVisible:{true,false}) {
        transport->setVisible(initiallyVisible);turn();
        check(session.beginGroupedExpansion(),"nested source starts grouped expansion");turn();
        auto expanded=session.expandedWindow();
        if(retainedExpansion)check(expanded==retainedExpansion,"repeat expansion reuses the native child surface");
        retainedExpansion=expanded;
        check(expanded && expanded->testAttribute(Qt::WA_NativeWindow) && expanded->window()==&destination,
              "expanded surface has native sibling ordering while retaining the same OS window");
#ifdef Q_OS_MACOS
        check(nativeSurfaceClips(expanded),"expanded child owns a clipping NSView like retained docked cells");
#endif
        check(transport->isVisible()==initiallyVisible,"expansion preserves the pre-transfer transport visibility");
        check(source->currentWidget()==selected && transport->currentWidget()==scrub && alternative->isHidden(),
              "expansion preserves selected footage and transport mode");
        session.endGroupedExpansion();turn();
        check(!session.expandedWindow() && retainedExpansion && retainedExpansion->isHidden(),
              "restored expansion surface stays parked and hidden");
        check(source->parentWidget()==cell && transport->isVisible()==initiallyVisible,
              "restoration preserves transport visibility and exact source parent");
    }
    // A user change while expanded must survive return; don't replay the state
    // from when expansion began over the state immediately before restoration.
    transport->show();turn();session.beginGroupedExpansion();turn();transport->hide();
    session.endGroupedExpansion();turn();check(transport->isHidden(),"return preserves a transport deliberately hidden while expanded");
    transport->show();turn();source->changeModeOnTransfer=true;
    session.beginGroupedExpansion();turn();
    check(transport->isHidden() && transport->currentWidget()==alternative,
          "transfer does not reveal an obsolete scrubber after native transport-mode selection changes");
    session.endGroupedExpansion();turn();
    source->hideOnTransfer=false;source->changeModeOnTransfer=false;session.detachFromGroup();session.dock();
    check(source->parentWidget()==page,"nested transport fixture returns to native ownership");
}
}
