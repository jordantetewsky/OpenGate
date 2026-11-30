// SPDX-License-Identifier: MIT
#pragma once
#include <QStackedWidget>
#include <QPointer>
#include <QJsonArray>
#include "diagnostics.h"
#include "cinemaviewer.h"
namespace Unbound {
// A synchronous ownership transfer is not a transport visibility command.
// Preserve only the visible path to the selected Source scrubber, and only
// while the same viewer and transport pages remain selected. Capture anew on
// return so intentional changes made while expanded are not overwritten.
class SourceTransportTransfer {
public:
    SourceTransportTransfer(QWidget *surface,QString boundary):boundary(std::move(boundary)) {
        if(!surface || visibleCinemaViewer())return;
        auto stacks=surface->findChildren<QStackedWidget *>("stackedEditSourceOfflinePlayers");
        if(surface->objectName()=="stackedEditSourceOfflinePlayers")
            if(auto stack=qobject_cast<QStackedWidget *>(surface))stacks.prepend(stack);
        for(auto stack:stacks) {
            if(!stack->isVisible() || !stack->currentWidget())continue;
            auto selected=stack->currentWidget();
            auto transport=selected->findChild<QStackedWidget *>("transportSliderStackedWidget");
            if(!transport || !transport->isVisible() || !transport->currentWidget())continue;
            source=stack;page=selected;slider=transport;sliderPage=transport->currentWidget();
            for(auto widget=sliderPage.data();widget;widget=widget->parentWidget()) {
                if(widget->isVisible())visible.prepend(widget);
                if(widget==stack)break;
            }
            break;
        }
    }
    ~SourceTransportTransfer() {
        if(!source || !page || !slider || !sliderPage || visibleCinemaViewer() ||
           source->currentWidget()!=page || slider->currentWidget()!=sliderPage || !page->isAncestorOf(slider))return;
        QJsonArray revealed;
        for(const auto &widget:visible)if(widget && widget->isHidden()) {
            revealed.append(widget->objectName());widget->show();
        }
        if(!revealed.isEmpty())logEvent("source.transport.transfer-repaired",{{"boundary",boundary},{"revealed",revealed}});
    }
    SourceTransportTransfer(const SourceTransportTransfer &)=delete;
    SourceTransportTransfer &operator=(const SourceTransportTransfer &)=delete;
private:
    QPointer<QStackedWidget> source,slider;
    QPointer<QWidget> page,sliderPage;
    QList<QPointer<QWidget>> visible;
    QString boundary;
};
// QStackedWidget::show() does not unhide a current page that native single-view
// preparation explicitly hid. Reconcile only the existing selected page after
// ownership transfer; never select footage, switch pages, or recreate a viewer.
inline void reconcileSourcePlayerPresentation(QWidget *content,const QString &boundary) {
    auto stack=qobject_cast<QStackedWidget *>(content);
    if (!stack || stack->objectName()!="stackedEditSourceOfflinePlayers") return;
    QJsonArray pages;
    for (int i=0;i<stack->count();++i) {
        auto page=stack->widget(i);
        pages.append(QJsonObject{{"index",i},{"widget",widgetState(page)},{"selected",page==stack->currentWidget()}});
    }
    auto selected=stack->currentWidget();
    const bool eligible=stack->isVisible() && selected && selected->parentWidget()==stack && !visibleCinemaViewer();
    const bool hidden=selected && selected->isHidden();
    if (eligible && hidden) {
        selected->show();
        if (selected->layout()) { selected->layout()->invalidate(); selected->layout()->activate(); }
        selected->update();
    }
    logEvent("source.presentation.boundary",{{"boundary",boundary},{"stack",widgetState(stack)},
        {"current_index",stack->currentIndex()},{"pages_before",pages},{"selected_page",widgetState(selected)},
        {"selected_page_revealed",eligible && hidden},{"cinema_viewer",bool(visibleCinemaViewer())}});
}
}
