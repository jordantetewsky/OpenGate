// SPDX-License-Identifier: MIT
#pragma once
#include <QSplitter>

namespace OpenGateTest {
template<class Check,class Settle>
void checkOriginalUiGap(QWidget *page,QWidget *toolbar,QAction &nativeReturn,
                        Unbound::PanelCallerMenu &panels,Check check,Settle settle) {
    QSplitter split(Qt::Horizontal,page);
    page->layout()->addWidget(&split);
    auto holder=new QWidget(&split);
    auto layout=new QVBoxLayout(holder);
    auto inspector=new QWidget(holder);
    inspector->setObjectName("widgetEditInspector");
    inspector->setMinimumWidth(120);
    layout->addWidget(inspector);
    auto sibling=new QPushButton("Native sibling control",holder);
    layout->addWidget(sibling);
    auto neighbor=new QWidget(&split);
    neighbor->setMinimumWidth(80);
    split.addWidget(holder);
    split.addWidget(neighbor);
    QPushButton button("Native Inspector",toolbar);
    button.setObjectName("btnEditToggleInspectorInSSM");
    button.setCheckable(true);
    button.setChecked(true);
    QObject::connect(&button,&QPushButton::toggled,inspector,&QWidget::setVisible);
    toolbar->layout()->addWidget(&button);
    button.show();
    split.show();
    nativeReturn.trigger();
    settle(600);
    split.setSizes({160,240});
    settle(200);
    button.click();
    settle(200);
    check(inspector->isHidden() && holder->isVisible() && sibling->isVisible(),
          "Original UI leaves the native container open for a visible sibling");
    button.click();
    sibling->hide();
    settle(200);
    const auto openSizes=split.sizes();
    const auto restoredSizes=[&] {
        if (split.sizes()==openSizes) return true;
        qWarning()<<"native gap splitter sizes"<<split.sizes()<<"expected"<<openSizes;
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
    check(restoredSizes() && inspector->isVisible() && sibling->isHidden(),
          "the native Inspector control restores the same panel and splitter size");
    button.click();
    settle(200);
    auto latePanel=new QWidget(holder);
    latePanel->setObjectName("frameEditPageEditIndex");
    layout->addWidget(latePanel);
    latePanel->show();
    settle(200);
    check(restoredSizes() && latePanel->isVisible() && inspector->isHidden(),
          "a lazily created native panel retains the original container");
    latePanel->hide();
    settle(200);
    check(holder->isVisible() && restoredSizes(),"an empty native container stays under native ownership");
    QMenu menu(page);
    panels.populateFlat(&menu);
    QAction *recall=nullptr;
    for (auto action:menu.actions()) if (action->text()=="Inspector") recall=action;
    if (recall) recall->trigger();
    settle(200);
    check(restoredSizes() && recall && inspector->isVisible() && inspector->parentWidget()==holder,
          "flat Panels recall reopens the same native container at its previous size");
}
}
