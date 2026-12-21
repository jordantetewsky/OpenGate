// SPDX-License-Identifier: MIT
#pragma once
#include "trackpadpreferences.h"
#include <QComboBox>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <memory>

namespace Unbound {
// Native-style profile picker; all persistence and activation belong to the
// single TrackpadPreferences owner.
class TrackpadProfileControls : public QWidget {
public:
    TrackpadProfileControls(std::shared_ptr<TrackpadPreferences> preferences,QWidget *parent):QWidget(parent),preferences(std::move(preferences)) {
        auto *layout=new QHBoxLayout(this);layout->setContentsMargins(0,0,0,0);
        layout->addWidget(new QLabel(tr("Trackpad profile"),this));
        picker=new QComboBox(this);picker->setObjectName("trackpadProfilePicker");layout->addWidget(picker,1);
        auto *create=new QPushButton(tr("New"),this),*duplicate=new QPushButton(tr("Duplicate"),this),*rename=new QPushButton(tr("Rename"),this);
        remove=new QPushButton(tr("Remove"),this);
        for(auto *button:{create,duplicate,rename,remove})layout->addWidget(button);
        connect(picker,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this]{if(this->preferences){const auto id=picker->currentData().toString();if(allowChange())report(this->preferences->select(id));else refresh();}});
        connect(create,&QPushButton::clicked,this,[this]{name(false,false);});
        connect(duplicate,&QPushButton::clicked,this,[this]{name(true,false);});
        connect(rename,&QPushButton::clicked,this,[this]{name(false,true);});
        connect(remove,&QPushButton::clicked,this,[this]{
            if(this->preferences && allowChange() && QMessageBox::question(this,tr("Remove Trackpad profile"),tr("Remove the selected Trackpad profile?"))==QMessageBox::Yes)
                report(this->preferences->remove());
        });
        setEnabled(bool(this->preferences) && this->preferences->error().isEmpty());refresh();
    }
    std::function<void(QString)> profileChanged;
    std::function<bool()> beforeChange;
private:
    std::shared_ptr<TrackpadPreferences> preferences;
    QComboBox *picker;
    QPushButton *remove;
    void refresh() {
        if(!preferences)return;
        const QSignalBlocker block(picker);picker->clear();
        for(const auto &entry:preferences->list())picker->addItem(entry.toObject()["name"].toString(),entry.toObject()["id"].toString());
        picker->setCurrentIndex(picker->findData(preferences->activeId()));remove->setEnabled(picker->count()>1);
    }
    void report(const QString &error){refresh();if(profileChanged)profileChanged(error);}
    bool allowChange(){return !beforeChange || beforeChange();}
    void name(bool duplicate,bool rename) {
        if(!preferences)return;bool ok=false;
        const auto entered=QInputDialog::getText(this,tr("Trackpad profile"),tr("Profile name"),QLineEdit::Normal,
            rename?picker->currentText():duplicate?picker->currentText()+tr(" copy"):QString(),&ok);
        if(ok && allowChange())report(rename?preferences->rename(entered):preferences->create(entered,duplicate));
    }
};
}
