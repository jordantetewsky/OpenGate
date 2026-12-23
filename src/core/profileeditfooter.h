// SPDX-License-Identifier: MIT
#pragma once
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>
#include <functional>

namespace Unbound {
// Shared pinned profile actions and explicit save/discard/cancel decision.
class ProfileEditFooter : public QWidget {
public:
    explicit ProfileEditFooter(QWidget *parent):QWidget(parent) {
        auto *layout=new QVBoxLayout(this);layout->setContentsMargins(0,0,0,0);
        status=new QLabel(this);status->setWordWrap(true);layout->addWidget(status);
        auto *actions=new QHBoxLayout;layout->addLayout(actions);actions->addStretch();
        close=new QPushButton(tr("Close"),this);discard=new QPushButton(tr("Discard Changes"),this);
        saveAs=new QPushButton(tr("Save as New Profile…"),this);save=new QPushButton(tr("Update Current Profile"),this);
        for(auto *button:{close,discard,saveAs,save}){
            button->setMinimumWidth(button->fontMetrics().horizontalAdvance(button->text())+24);
            actions->addWidget(button);
        }
    }
    void refresh(bool dirty,bool writable=true,const QString &name={}) {
        save->setEnabled(dirty && writable);discard->setEnabled(dirty);saveAs->setEnabled(writable);
        const auto state=dirty?tr("Unsaved profile changes"):tr("Profile saved");
        status->setText(name.isEmpty()?state:name+QString::fromUtf8(" · ")+state);
    }
    bool resolve(bool dirty,const std::function<bool()> &update,const std::function<bool()> &copy,const std::function<bool()> &revert) {
        if(!dirty)return true;
        QMessageBox box(QMessageBox::Question,tr("Unsaved profile changes"),tr("Choose how to handle the pending profile changes."),QMessageBox::NoButton,this);
        auto *apply=box.addButton(tr("Update Current Profile"),QMessageBox::AcceptRole);
        auto *duplicate=box.addButton(tr("Save as New Profile…"),QMessageBox::ActionRole);
        auto *drop=box.addButton(tr("Discard Changes"),QMessageBox::DestructiveRole);
        auto *cancel=box.addButton(QMessageBox::Cancel);box.setEscapeButton(cancel);box.setDefaultButton(cancel);box.exec();
        if(box.clickedButton()==apply)return update();
        if(box.clickedButton()==duplicate)return copy();
        if(box.clickedButton()==drop)return revert();
        return false;
    }
    static QVBoxLayout *scrollBody(QWidget *parent,QVBoxLayout *outer) {
        auto *area=new QScrollArea(parent);area->setFrameShape(QFrame::NoFrame);area->setWidgetResizable(true);
        area->setMinimumSize(0,0);area->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Expanding);
        auto *body=new QWidget(area);area->setWidget(body);outer->addWidget(area,1);
        return new QVBoxLayout(body);
    }
    QLabel *status;
    QPushButton *close,*discard,*saveAs,*save;
};
}
