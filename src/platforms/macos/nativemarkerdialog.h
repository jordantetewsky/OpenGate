// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/markercolormenu.h"
#include <QDialog>
#include <QToolButton>
#include <QTimer>

namespace Unbound {
// Borrow the gap between Remove Marker and Done in Resolve's marker editor.
// A menu choice is a draft until the native editor accepts the change.
class NativeMarkerDialog : public QObject {
public:
    using Commit=std::function<void(const ColorPreset &)>;
    static void attach(QWidget &dialog,ColorPalette &palette,QString current,Commit commit) {
        if(dialog.objectName()!="UiTagNote" || !dialog.findChild<QWidget *>("m_MarkerNameValueEdit"))return;
        auto *footer=dialog.findChild<QWidget *>("framePopupBtns");
        if(!footer || footer->findChild<QToolButton *>("openGateMarkerPalette"))return;
        auto *remove=footer->findChild<QAbstractButton *>("m_DeleteButton");
        if(!remove)return;
        QAbstractButton *done=nullptr;
        for(auto *button:footer->findChildren<QAbstractButton *>()) {
            if(button==remove || button->geometry().left()<=remove->geometry().right())continue;
            if(done)return;
            done=button;
        }
        if(!done)return;
        new NativeMarkerDialog(dialog,*footer,*remove,*done,palette,std::move(current),std::move(commit));
    }
private:
    QPointer<QWidget> dialog;
    QPointer<QAbstractButton> remove,done;
    QPointer<QToolButton> button;
    MarkerColorMenu colors{this};
    QString selected;
    std::optional<ColorPreset> draft;
    Commit commit;
    NativeMarkerDialog(QWidget &window,QWidget &footer,QAbstractButton &left,QAbstractButton &right,
                       ColorPalette &palette,QString current,Commit apply)
        :QObject(&window),dialog(&window),remove(&left),done(&right),button(new QToolButton(&footer)),
         selected(std::move(current)),commit(std::move(apply)) {
        button->setObjectName("openGateMarkerPalette");
        button->setText("Colors");
        button->setAccessibleName("Color Manager");
        button->setFocusPolicy(Qt::NoFocus);
        button->setPopupMode(QToolButton::InstantPopup);
        auto *menu=new QMenu(button);
        menu->setProperty("unboundOwnMenu",true);
        button->setMenu(menu);
        connect(menu,&QMenu::aboutToShow,this,[this,menu,&palette]{
            colors.preparePalette(*menu,palette,selected,[this](const ColorPreset &paint){
                draft=paint;
                selected=paint.id;
                button->setToolTip(paint.name);
                button->setText(button->fontMetrics().elidedText(paint.name,Qt::ElideRight,button->width()-18));
            });
        });
        connect(remove,&QAbstractButton::pressed,this,[this]{draft.reset();});
        connect(done,&QAbstractButton::clicked,this,[this]{accept();});
        if(auto *native=qobject_cast<QDialog *>(&window))
            connect(native,&QDialog::accepted,this,[this]{accept();});
        window.installEventFilter(this);
        footer.installEventFilter(this);
        arrange();
    }
    void accept() {
        if(!draft)return;
        const auto paint=*draft;
        draft.reset();
        commit(paint);
    }
    void arrange() {
        if(!button || !remove || !done)return;
        const int left=remove->geometry().right()+5;
        const int width=done->geometry().left()-left-4;
        button->setVisible(width>=48);
        if(width>=48)button->setGeometry(left,done->y(),width,done->height());
    }
    bool eventFilter(QObject *object,QEvent *event) override {
        if(object==dialog && event->type()==QEvent::Hide) {
            if(button)button->deleteLater();
            deleteLater();
        } else if(event->type()==QEvent::Resize || event->type()==QEvent::LayoutRequest) {
            QTimer::singleShot(0,this,[this]{arrange();});
        }
        return false;
    }
};
}
