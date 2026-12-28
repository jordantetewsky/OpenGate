// SPDX-License-Identifier: MIT
#pragma once
#include <QSplitter>

namespace OpenGateTest {
template<class Check,class Settle>
void checkOriginalUiGap(QWidget *page,QWidget *toolbar,QAction &nativeReturn,
                        Unbound::PanelCallerMenu &panels,Check check,Settle settle) {
    QSplitter split(Qt::Horizontal,page);
    page->layout()->addWidget(&split);
    // Hiding a child changes the minimum width of its layout. Compare with
    // the same native controls outside the Edit page at the same width.
    QWidget referenceRoot;
    referenceRoot.setAttribute(Qt::WA_DontShowOnScreen);
    QSplitter reference(Qt::Horizontal,&referenceRoot);
    struct Contents {QWidget *holder,*inspector,*sibling;};
    const auto populate=[](QSplitter &owner) {
        auto *holder=new QWidget(&owner);
        auto *layout=new QVBoxLayout(holder);
        auto *inspector=new QWidget(holder);
        inspector->setObjectName("widgetEditInspector");
        inspector->setMinimumWidth(120);
        layout->addWidget(inspector);
        auto *sibling=new QPushButton("Native sibling control",holder);
        layout->addWidget(sibling);
        auto *neighbor=new QWidget(&owner);
        neighbor->setMinimumWidth(80);
        owner.addWidget(holder);
        owner.addWidget(neighbor);
        return Contents{holder,inspector,sibling};
    };
    auto [holder,inspector,sibling]=populate(split);
    const auto native=populate(reference);
    QPushButton button("Native Inspector",toolbar);
    button.setObjectName("btnEditToggleInspectorInSSM");
    button.setCheckable(true);
    button.setChecked(true);
    QObject::connect(&button,&QPushButton::toggled,inspector,&QWidget::setVisible);
    QObject::connect(&button,&QPushButton::toggled,native.inspector,&QWidget::setVisible);
    toolbar->layout()->addWidget(&button);
    button.show();
    split.show();
    nativeReturn.trigger();
    settle(600);
    referenceRoot.resize(split.size());
    reference.setGeometry(referenceRoot.rect());
    referenceRoot.show();
    reference.show();
    settle(200);
    split.setSizes({160,240});
    reference.setSizes({160,240});
    settle(200);
    button.click();
    settle(200);
    check(inspector->isHidden() && holder->isVisible() && sibling->isVisible(),
          "Original UI leaves the native container open for a visible sibling");
    button.click();
    sibling->hide();
    native.sibling->hide();
    settle(200);
    const auto openSizes=split.sizes();
    const auto restoredSizes=[&] {
        // The surrounding Edit layout can resize the splitter as the native
        // minimum changes. Supply the reference with the same available area.
        reference.resize(split.size());
        QCoreApplication::sendPostedEvents(&reference,QEvent::LayoutRequest);
        if (split.sizes()==reference.sizes()) return true;
        qWarning()<<"native gap splitter sizes"<<split.sizes()<<"expected"<<reference.sizes()
                  <<"frames"<<split.size()<<reference.size();
        return false;
    };
    button.click();
    settle(200);
    // This fixture's native handler changes only Inspector visibility.
    // Resolve owns whether the container collapses, including for late panels.
    check(inspector->isHidden() && holder->isVisible() && restoredSizes() && inspector->parentWidget()==holder,
          "the native Inspector control leaves its container and splitter under native control");

    button.click();
    settle(200);
    check(restoredSizes() && split.sizes()==openSizes && inspector->isVisible() && sibling->isHidden(),
          "the native Inspector control restores the same panel and splitter size");
    button.click();
    settle(200);
    auto latePanel=new QWidget(holder);
    latePanel->setObjectName("frameEditPageEditIndex");
    holder->layout()->addWidget(latePanel);
    latePanel->show();
    auto *nativeLate=new QWidget(native.holder);
    nativeLate->setObjectName("frameEditPageEditIndex");
    native.holder->layout()->addWidget(nativeLate);
    nativeLate->show();
    settle(200);
    check(restoredSizes() && latePanel->isVisible() && inspector->isHidden(),
          "a lazily created native panel retains the original container");
    latePanel->hide();
    nativeLate->hide();
    settle(200);
    check(holder->isVisible() && restoredSizes(),"an empty native container stays under native ownership");
    QMenu menu(page);
    panels.populateFlat(&menu);
    QAction *recall=nullptr;
    for (auto action:menu.actions()) if (action->text()=="Inspector") recall=action;
    if (recall) recall->trigger();
    settle(200);
    check(restoredSizes() && split.sizes()==openSizes && recall && inspector->isVisible() && inspector->parentWidget()==holder,
          "flat Panels recall reopens the same native container at its previous size");
}
}
