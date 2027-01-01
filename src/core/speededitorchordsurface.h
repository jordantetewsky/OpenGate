// SPDX-License-Identifier: MIT
#pragma once
#include "speededitordiagram.h"
#include "speededitorprofiles.h"
#include "nativecommandbrowser.h"
#include "speededitorgesturesession.h"
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

namespace Unbound {
// A second selection mode for the existing diagram and command browser.
// The device profile owns all edits, including restoring a native binding.
class SpeedEditorChordSurface : public QWidget {
public:
    SpeedEditorChordSurface(SpeedEditorDiagram &device,NativeCommandBrowser &commands,
                            SpeedEditorProfiles &profiles,QWidget *parent)
        :QWidget(parent),diagram(device),browser(commands),profiles(profiles) {
        setObjectName("openGateSpeedEditorChords");
        auto *layout=new QVBoxLayout(this);
        title=new QLabel(this);
        title->setWordWrap(true);
        layout->addWidget(title);
        auto *actions=new QHBoxLayout;
        choose=new QPushButton(tr("Assign Command"),this);
        reset=new QPushButton(tr("Restore Native"),this);
        actions->addWidget(choose);
        actions->addWidget(reset);
        layout->addLayout(actions);
        layout->addWidget(new QLabel(tr("Assigned Chords"),this));
        inventory=new QListWidget(this);
        inventory->setObjectName("openGateSpeedEditorAssignedChords");
        inventory->setTextElideMode(Qt::ElideRight);
        layout->addWidget(inventory,1);
        connect(inventory,&QListWidget::itemClicked,this,[this](QListWidgetItem *item){
            members=item->data(Qt::UserRole).toString().split('+');
            updateSelection();
        });
        connect(choose,&QPushButton::clicked,this,[this]{browser.chooseFor(SpeedEditorChords::label(id()));});
        connect(reset,&QPushButton::clicked,this,[this]{save({});});
        hide();
    }
    std::function<void(QString)> report;
    bool enabledMode() const {return bool(diagram.chordSelected);}
    void toggle(bool enabled) {
        members.clear();
        browser.cancelChoosing();
        setVisible(enabled);
        if(enabled) {
            diagram.chordSelected=[this](const QString &key,bool checked){
                if(key.isEmpty())members.clear();
                else if(!checked)members.removeAll(key);
                else if(members.size()<SpeedEditorChords::limit)members.append(key);
                updateSelection();
            };
        } else {
            diagram.chordSelected={};
            diagram.showChords({},{});
        }
    }
    void refresh() {
        if(!enabledMode())return;
        if(profile!=profiles.activeId())members.clear();
        profile=profiles.activeId();
        const auto entries=SpeedEditorChords::display(profiles.current());
        inventory->clear();
        assigned.clear();
        for(auto it=entries.begin();it!=entries.end();++it) {
            const auto value=it.value().toObject();
            const auto command=SpeedEditorChords::command(value);
            auto name=browser.commandLabel(command);
            if(name.isEmpty())name=command=="markResetInOut"?tr("Clear In and Out"):command;
            if(value["native"].toBool())name+=tr(" (Native)");
            auto *item=new QListWidgetItem(SpeedEditorChords::label(it.key())+"  ·  "+name,inventory);
            item->setData(Qt::UserRole,it.key());
            item->setToolTip(item->text());
            for(const auto &key:it.key().split('+'))assigned.insert(key);
        }
        updateSelection();
    }
    void assign(const QString &command) {
        if(SpeedEditorDialCommands::contains(command) || SpeedEditorGestureSession::colorWheel(command)) {
            report(tr("Choose a command that runs on a press."));
            return;
        }
        save(command);
    }
private:
    SpeedEditorDiagram &diagram;
    NativeCommandBrowser &browser;
    SpeedEditorProfiles &profiles;
    QLabel *title;
    QPushButton *choose,*reset;
    QListWidget *inventory;
    QString profile;
    QStringList members;
    QSet<QString> assigned;
    QString id() const {return SpeedEditorChords::id(members);}
    void save(const QString &command) {
        if(members.size()>=2 && report)report(profiles.assignChord(id(),command));
    }
    void updateSelection() {
        diagram.showChords(members,assigned);
        browser.cancelChoosing();
        const bool complete=members.size()>=2;
        title->setText(members.isEmpty()?tr("Select two to six buttons"):SpeedEditorChords::label(id()));
        choose->setEnabled(complete && profiles.writable());
        reset->setEnabled(profiles.writable() && SpeedEditorChords::bindings(profiles.current()).contains(id()));
        inventory->setCurrentRow(-1);
        for(int i=0;i<inventory->count();++i)
            if(inventory->item(i)->data(Qt::UserRole)==id())inventory->setCurrentRow(i);
        if(!complete)return;
        const auto value=SpeedEditorChords::display(profiles.current()).value(id()).toObject();
        if(!value.isEmpty())browser.revealCommand(SpeedEditorChords::command(value));
        if(profiles.writable())browser.chooseFor(SpeedEditorChords::label(id()),false);
    }
};
}
