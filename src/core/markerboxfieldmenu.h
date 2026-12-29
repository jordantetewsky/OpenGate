// SPDX-License-Identifier: MIT
#pragma once
#include "markerboxfields.h"
#include <QKeyEvent>
#include <QMenu>
#include <QMouseEvent>

namespace Unbound {
// A field choice is an immediate preference change. Keep the native menu
// available for subsequent choices until the user dismisses it.
class MarkerBoxFieldMenu final : public QMenu {
public:
    explicit MarkerBoxFieldMenu(QWidget *parent):QMenu(parent) {
        setObjectName("openGateMarkerBoxFields");
        setProperty("unboundOwnMenu",true);
    }
    void populate(const MarkerBoxContent &content,MarkerBoxFields &fields) {
        clear();
        for(const auto &key:content.fields()) {
            auto *choice=addAction(key=="Start TC"?tr("Time"):key);
            choice->setData(key);
            choice->setCheckable(true);
            choice->setChecked(fields.includes(key));
            connect(choice,&QAction::triggered,this,[choice,key,&fields](bool enabled){
                if(!fields.set(key,enabled))choice->setChecked(fields.includes(key));
            });
        }
    }
protected:
    void mouseReleaseEvent(QMouseEvent *event) override {
        if(event->button()==Qt::LeftButton && toggle(actionAt(event->pos())))return;
        QMenu::mouseReleaseEvent(event);
    }
    void keyPressEvent(QKeyEvent *event) override {
        const auto code=event->key();
        if((code==Qt::Key_Space || code==Qt::Key_Return || code==Qt::Key_Enter) && toggle(activeAction()))return;
        QMenu::keyPressEvent(event);
    }
private:
    static bool toggle(QAction *choice) {
        if(!choice || !choice->isEnabled() || !choice->isCheckable())return false;
        choice->trigger();
        return true;
    }
};
}
