// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorprofiles.h"
#include <QComboBox>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QMenu>
#include <QMessageBox>
#include <QSignalBlocker>
#include <QToolButton>
#include <functional>
#include <memory>

namespace Unbound {
// Native-style device preset selector and file/name dialogs; all mutation goes
// through the injected profile owner, never the keyboard editor's preset UI.
class SpeedEditorProfileControls : public QWidget {
public:
    SpeedEditorProfileControls(std::shared_ptr<SpeedEditorProfiles> profiles,QWidget *parent)
        :QWidget(parent),profiles(std::move(profiles)) {
        auto layout=new QHBoxLayout(this);layout->setContentsMargins(0,0,0,0);
        selector=new QComboBox(this);selector->setObjectName("openGateSpeedEditorProfiles");
        selector->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        selector->setMinimumContentsLength(28);layout->addWidget(selector);
        auto options=new QToolButton(this);options->setText(QString::fromUtf8("•••"));
        options->setPopupMode(QToolButton::InstantPopup);auto menu=new QMenu(options);options->setMenu(menu);layout->addWidget(options);
        add(menu,"New Preset…",[this]{nameOperation("New Speed Editor preset",false);});
        add(menu,"Duplicate / Save as New Preset…",[this]{nameOperation("Save Speed Editor preset as",true);});
        rename=add(menu,"Rename Preset…",[this]{
            bool ok=false;const auto name=QInputDialog::getText(this,"Rename Speed Editor preset","Name",QLineEdit::Normal,
                this->profiles->current()["name"].toString(),&ok);
            if(ok)report(this->profiles->rename(name));
        });
        menu->addSeparator();
        add(menu,"Import Preset…",[this]{
            const auto path=QFileDialog::getOpenFileName(this,"Import Speed Editor preset",{},"Speed Editor profiles (*.json)");
            if(!path.isEmpty() && (!beforeChange || beforeChange()))report(this->profiles->importProfile(path));
        });
        exportAction=add(menu,"Export Saved Preset…",[this]{
            const auto path=QFileDialog::getSaveFileName(this,"Export saved Speed Editor preset",{},"Speed Editor profiles (*.json)");
            if(!path.isEmpty())report(this->profiles->exportProfile(path));
        });
        remove=add(menu,"Delete Preset…",[this]{
            if(QMessageBox::question(this,"Delete Speed Editor preset","Delete this preset and its pending edits?") == QMessageBox::Yes)
                report(this->profiles->remove());
        });
        discard=add(menu,"Discard Pending Changes…",[this]{
            if(QMessageBox::question(this,"Discard pending changes","Restore the last saved assignments for this preset?")==QMessageBox::Yes)
                report(this->profiles->discard());
        });
        menu->addSeparator();
        add(menu,"Recover Previous Profile File…",[this]{
            if(QMessageBox::question(this,"Recover device profiles",
                "Restore the previous device profile file? The current file will be preserved separately.")==QMessageBox::Yes)
                report(this->profiles->recoverPrevious());
        });
        connect(selector,qOverload<int>(&QComboBox::currentIndexChanged),this,[this](int index){
            if(index>=0)selectProfile(selector->itemData(index).toString());
        });
        refresh();
    }
    std::function<void()> changed;
    std::function<bool()> beforeChange;
    void selectProfile(const QString &id){
        if(id==profiles->activeId())return;
        if(!beforeChange || beforeChange())report(profiles->select(id));else refresh();
    }
    bool saveAs(){return nameOperation("Save Speed Editor profile as",true); }
    void refresh() {
        const QSignalBlocker block(selector);
        const auto entries=profiles->list();int index=0;
        for(const auto &value:entries) {
            const auto entry=value.toObject();const auto id=entry["id"].toString();
            const auto label=entry["name"].toString()+(id==profiles->activeId() && profiles->dirty()?" *":"");
            if(index>=selector->count())selector->addItem(label,id);
            else {
                if(selector->itemText(index)!=label)selector->setItemText(index,label);
                if(selector->itemData(index)!=id)selector->setItemData(index,id);
            }
            ++index;
        }
        while(selector->count()>index)selector->removeItem(selector->count()-1);
        selector->setCurrentIndex(selector->findData(profiles->activeId()));
        selector->setEnabled(profiles->error().isEmpty());
        rename->setEnabled(profiles->writable());remove->setEnabled(profiles->writable());
        exportAction->setEnabled(profiles->writable());discard->setEnabled(profiles->writable() && profiles->dirty());
    }
    void report(const QString &error) {
        if(!error.isEmpty())QMessageBox::warning(this,"Speed Editor presets",error);
        refresh();if(changed)changed();
    }
private:
    std::shared_ptr<SpeedEditorProfiles> profiles;
    QComboBox *selector;
    QAction *rename,*remove,*exportAction,*discard;
    QAction *add(QMenu *menu,const QString &label,std::function<void()> action) {
        auto item=menu->addAction(label);connect(item,&QAction::triggered,this,std::move(action));return item;
    }
    bool nameOperation(const QString &title,bool duplicate) {
        bool ok=false;const auto name=QInputDialog::getText(this,title,"Name",QLineEdit::Normal,{},&ok);
        if(!ok || (!duplicate && beforeChange && !beforeChange()))return false;
        const auto error=profiles->create(name,duplicate);report(error);return error.isEmpty();
    }
};
}
