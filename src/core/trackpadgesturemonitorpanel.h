// SPDX-License-Identifier: MIT
#pragma once
#include "trackpadgesturemonitor.h"
#include <QPointer>
#include <QBoxLayout>

namespace Unbound {
// Owns the lazily created monitor content. The existing ManagedPanelSession
// owns floating, grouping, docking, placement and door visibility.
class TrackpadGestureMonitorPanel {
public:
    ~TrackpadGestureMonitorPanel(){delete content;delete parking;}
    static QString id(){return "openGateGestureMonitor";}
    static QString label(){return "Gesture Monitor";}
    QWidget *ensure(QWidget *page) {
        if(content)return content;
        if(!page)return nullptr;
        parking=new QWidget(page);parking->setObjectName("openGateGestureMonitorParking");parking->hide();
        content=new TrackpadGestureMonitor(parking);content->setObjectName(id());content->resize(320,250);content->hide();
        return content;
    }
    bool embedded() const { return content && content->isVisible() && content->parentWidget()!=parking; }
    bool showInToolbar(QWidget *page,QWidget *toolbar,bool shown) {
        if (!shown) { releaseToolbar(); return true; }
        if (!page || !toolbar) return false;
        auto *owner=toolbar->parentWidget();
        auto *row=owner ? qobject_cast<QBoxLayout *>(owner->layout()) : nullptr;
        if (!row || row->direction()!=QBoxLayout::TopToBottom || row->indexOf(toolbar)<0) {
            owner=page;
            row=qobject_cast<QBoxLayout *>(page->layout());
        }
        if (!row || row->direction()!=QBoxLayout::TopToBottom) {
            row=qobject_cast<QBoxLayout *>(toolbar->window()->layout());
            if (!row || row->direction()!=QBoxLayout::TopToBottom) return false;
        }
        auto *widget=ensure(page);
        if (widget->parentWidget()!=parking) return embedded();
        const int index=row->indexOf(toolbar);
        row->insertWidget(index<0 ? 0 : index+1,widget);
        widget->show();
        return true;
    }
    void releaseToolbar() {
        if (!content || !parking || content->parentWidget()==parking) return;
        content->hide();
        content->setParent(parking);
    }
    bool created() const{return bool(content);}
private:
    QPointer<QWidget> parking;
    QPointer<TrackpadGestureMonitor> content;
};
}
