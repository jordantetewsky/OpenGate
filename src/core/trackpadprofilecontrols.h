// SPDX-License-Identifier: MIT
#pragma once
#include "trackpadpreferences.h"
#include <QComboBox>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QFileDialog>
#include <QMenu>
#include <QToolButton>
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
        picker->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);picker->setMinimumContentsLength(28);
        auto *options=new QToolButton(this);options->setText(QString::fromUtf8("•••"));options->setPopupMode(QToolButton::InstantPopup);
        auto *menu=new QMenu(options);options->setMenu(menu);layout->addWidget(options);
        add(menu,tr("New Preset…"),[this]{name(false,false);});
        add(menu,tr("Duplicate / Save as New Preset…"),[this]{name(true,false);});
        add(menu,tr("Rename Preset…"),[this]{name(false,true);});
        menu->addSeparator();
        add(menu,tr("Import Preset…"),[this]{
            const auto path=QFileDialog::getOpenFileName(this,tr("Import Trackpad preset"),{},tr("Trackpad profiles (*.json)"));
            if(!path.isEmpty() && allowChange())report(this->preferences->importProfile(path));
        });
        add(menu,tr("Export Saved Preset…"),[this]{
            const auto path=QFileDialog::getSaveFileName(this,tr("Export saved Trackpad preset"),{},tr("Trackpad profiles (*.json)"));
            if(!path.isEmpty()){const auto error=this->preferences->exportProfile(path);if(!error.isEmpty())QMessageBox::warning(this,tr("Trackpad presets"),error);}
        });
        remove=add(menu,tr("Delete Preset…"),[this]{
            if(this->preferences && QMessageBox::question(this,tr("Delete Trackpad preset"),tr("Delete this preset?"))==QMessageBox::Yes && allowChange())report(this->preferences->remove());
        });
        add(menu,tr("Discard Pending Changes…"),[this]{if(discardRequested)discardRequested();});
        auto *reset=add(menu,tr("Reset Selected Gesture to Default"),[this]{if(resetGestureRequested)resetGestureRequested();});
        connect(menu,&QMenu::aboutToShow,this,[this,reset]{reset->setEnabled(canResetGesture && canResetGesture());});
        connect(picker,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this]{if(this->preferences){const auto id=picker->currentData().toString();if(id==this->preferences->activeId())return;if(allowChange())report(this->preferences->select(id));else refresh();}});
        setEnabled(bool(this->preferences) && this->preferences->error().isEmpty());refresh();
    }
    void selectProfile(const QString &id){if(preferences && id!=preferences->activeId() && allowChange())report(preferences->select(id));}
    void refreshSaved(){refresh();}
    std::function<void(QString)> profileChanged;
    std::function<bool()> beforeChange;
    std::function<void()> discardRequested,resetGestureRequested;
    std::function<bool()> canResetGesture;
    std::function<QString(QString)> saveAsRequested;
private:
    std::shared_ptr<TrackpadPreferences> preferences;
    QComboBox *picker;
    QAction *remove;
    QAction *add(QMenu *menu,const QString &label,std::function<void()> callback) {
        auto *action=menu->addAction(label);connect(action,&QAction::triggered,this,std::move(callback));return action;
    }
    void refresh() {
        if(!preferences)return;
        const QSignalBlocker block(picker);int index=0;
        for(const auto &entry:preferences->list()) {
            const auto label=entry.toObject()["name"].toString(),id=entry.toObject()["id"].toString();
            if(index>=picker->count())picker->addItem(label,id);
            else {
                if(picker->itemText(index)!=label)picker->setItemText(index,label);
                if(picker->itemData(index)!=id)picker->setItemData(index,id);
            }
            ++index;
        }
        while(picker->count()>index)picker->removeItem(picker->count()-1);
        picker->setCurrentIndex(picker->findData(preferences->activeId()));remove->setEnabled(picker->count()>1);
    }
    void report(const QString &error){refresh();if(profileChanged)profileChanged(error);}
    bool allowChange(){return !beforeChange || beforeChange();}
    void name(bool duplicate,bool rename) {
        if(!preferences)return;bool ok=false;
        const auto entered=QInputDialog::getText(this,tr("Trackpad profile"),tr("Profile name"),QLineEdit::Normal,
            rename?picker->currentText():duplicate?picker->currentText()+tr(" copy"):QString(),&ok);
        if(!ok)return;
        if(duplicate && saveAsRequested){const auto error=saveAsRequested(entered);if(error.isEmpty())report({});else QMessageBox::warning(this,tr("Trackpad presets"),error);return;}
        if(allowChange())report(rename?preferences->rename(entered):preferences->create(entered,duplicate));
    }
};
}
