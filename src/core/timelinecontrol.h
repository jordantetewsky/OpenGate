// SPDX-License-Identifier: MIT
#pragma once
#include <QLabel>
#include "nativepaneldecoration.h"
namespace Unbound {
// Timeline owns this control, independently of the detachable tools row. Group
// cells already provide their own Detach/header-drag surface.
class TimelineControl : public QObject {
public:
    explicit TimelineControl(QObject *owner) : QObject(owner) {}
    ~TimelineControl() override { release(); }
    void wireProfiles(QWidget *timeline,std::function<QWidget *(QWidget *)> accessory) {
        if (!accessory) { release(); return; }
        wire(timeline,{}, {},std::move(accessory));
    }
    void wire(QWidget *timeline,std::function<void()> toggle,std::function<void(QPoint)> drag,std::function<QWidget *(QWidget *)> accessory={}) {
        if (!timeline) return;
        const bool floating=timeline->window()->objectName().startsWith("unboundFloating_");
        if (floating && !accessory) { if (row) row->hide(); return; }
        if (!row || !timeline->isAncestorOf(row)) {
            release();
            auto layout=qobject_cast<QBoxLayout *>(timeline->layout());
            if (!layout || (layout->direction()!=QBoxLayout::TopToBottom && layout->count()!=1)) {
                logEvent("timeline.header.unavailable",{{"layout",timeline->layout() ? timeline->layout()->metaObject()->className() : "none"}});
                return;
            }
            originalLayout=layout; originalDirection=layout->direction();
            // With one native content item, orientation has no visual meaning.
            // Lease a vertical row and restore the original direction on teardown.
            if (layout->direction()!=QBoxLayout::TopToBottom) layout->setDirection(QBoxLayout::TopToBottom);
            row=new QWidget(timeline); row->setObjectName("unboundTimelineHeader");
            auto tools=new QHBoxLayout(row); tools->setContentsMargins(4,0,4,0); tools->setSpacing(4);
            title=new QLabel("Timeline",row);tools->addWidget(title); if(accessory)tools->addWidget(accessory(row),1);else tools->addStretch();
            layout->insertWidget(0,row);
        }
        invoke=std::move(toggle);
        if(invoke && !button)createPlacementButton();
        if(!invoke && button)delete button.data();
        bool grouped=false;
        for (auto parent=timeline;parent;parent=parent->parentWidget())
            grouped |= parent->objectName()=="unboundGroupCell_frameConformTimelines";
        if(title)title->setVisible(!floating && bool(invoke));
        if(button) {
            button->drag=std::move(drag);
            button->setVisible(!floating);
        }
        row->setVisible(!grouped && (!floating || bool(accessory)));
    }
    void release() {
        delete row.data(); row=nullptr;
        invoke={};
        if (originalLayout && originalLayout->direction()!=originalDirection) originalLayout->setDirection(originalDirection);
        originalLayout=nullptr;
    }
private:
    void createPlacementButton() {
        button=new NativeUndockButton(row);
        button->setObjectName("unboundTimelineUndock");
        button->setIcon(QIcon(new PanelUndockGlyph));
        button->setIconSize(QSize(18,18));
        button->setFixedSize(24,24);
        button->setAutoRaise(true);
        button->setFocusPolicy(Qt::NoFocus);
        button->setToolTip("Undock Timeline; drag to detach and move");
        button->setAccessibleName(button->toolTip());
        row->layout()->addWidget(button);
        connect(button,&QToolButton::clicked,this,[this] {
            logEvent("timeline.header.undock",{{"origin","timeline-header"}});
            QTimer::singleShot(0,this,[this] { if (invoke) invoke(); });
        });
    }
    QPointer<QBoxLayout> originalLayout;
    QBoxLayout::Direction originalDirection=QBoxLayout::TopToBottom;
    QPointer<QWidget> row;
    QPointer<QLabel> title;
    QPointer<NativeUndockButton> button;
    std::function<void()> invoke;
};
}
