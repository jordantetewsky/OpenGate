// SPDX-License-Identifier: MIT
#pragma once
#include "trackpadpreferences.h"
#include "workspacepages.h"
#include "nativecommandbrowser.h"
#include "nativecommanddispatch.h"
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QGridLayout>
#include <QLabel>
#include <QMenu>
#include <QPointer>
#include <QPushButton>
#include <QSignalBlocker>
#include <memory>

namespace Unbound {
// Presents six visible gesture assignments for the chosen fingers and context.
// Native command identities come from the same catalog as Speed Editor.
class TrackpadGestureAssignmentWidget : public QWidget {
public:
    TrackpadGestureAssignmentWidget(std::shared_ptr<TrackpadPreferences> preferences,QWidget *editor,QWidget *parent)
        :QWidget(parent),preferences(std::move(preferences)),editor(editor) {
        auto *layout=new QVBoxLayout(this);layout->setContentsMargins(0,0,0,0);
        auto *selectors=new QHBoxLayout;
        fingers=new QComboBox(this);fingers->setObjectName("trackpadAssignmentFingers");fingers->addItems({tr("Three fingers"),tr("Four fingers")});
        page=new QComboBox(this);page->setObjectName("trackpadAssignmentPage");
        for(const auto &id:TrackpadGestureBindings::pages())page->addItem(workspacePageLabel(id),id);
        panel=new QComboBox(this);panel->setObjectName("trackpadAssignmentPanel");
        const QStringList panelLabels{tr("Any panel"),tr("Timeline"),tr("Viewer"),tr("Media Pool"),tr("Inspector"),tr("Mixer"),tr("Color wheels")};
        const auto panelIds=TrackpadGestureBindings::panels();
        for(int i=0;i<panelIds.size()-1;++i)panel->addItem(panelLabels[i],panelIds[i]);
        context=new QComboBox(this);context->setObjectName("trackpadAssignmentContext");
        const QPair<QString,QString> contexts[]={{tr("Default"),"default"},{tr("Audio clip selected"),"audio"},{tr("Video clip selected"),"video"},
            {tr("Shift held"),"shift"},{tr("Option held"),"option"},{tr("Control held"),"control"},{tr("Command held"),"command"}};
        for(const auto &entry:contexts)context->addItem(entry.first,entry.second);
        selectors->addWidget(fingers);selectors->addWidget(page);selectors->addWidget(panel);selectors->addWidget(context);selectors->addStretch();layout->addLayout(selectors);
        auto *grid=new QGridLayout;
        grid->addWidget(new QLabel(tr("Gesture"),this),0,0);grid->addWidget(new QLabel(tr("Assignment"),this),0,1);
        grid->addWidget(new QLabel(tr("Repeat"),this),0,2);
        const QStringList labels{tr("Left"),tr("Right"),tr("Up"),tr("Down"),tr("Clockwise"),tr("Counterclockwise")};
        const auto gestures=TrackpadGestureBindings::gestures();
        for(int i=0;i<gestures.size();++i) {
            auto *button=new QPushButton(this);auto *repeat=new QCheckBox(this);
            button->setObjectName("trackpadAssignment_"+gestures[i]);repeat->setObjectName("trackpadRepeat_"+gestures[i]);
            grid->addWidget(new QLabel(labels[i],this),i+1,0);grid->addWidget(button,i+1,1);grid->addWidget(repeat,i+1,2);
            rows.append({gestures[i],button,repeat});
            connect(button,&QPushButton::clicked,this,[this,i]{choose(rows[i]);});
            connect(repeat,&QCheckBox::toggled,this,[this,i](bool checked){
                auto binding=effective(rows[i].gesture);
                if(binding["type"]=="command"){binding["repeat"]=checked;save(rows[i].gesture,binding);}
            });
        }
        grid->setColumnStretch(1,1);layout->addLayout(grid);
        status=new QLabel(tr("Enable directional + circular recognition for all six assignments. The selected context stays fixed for each gesture."),this);status->setWordWrap(true);layout->addWidget(status);
        connect(fingers,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this]{refresh();});
        connect(context,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this]{refresh();});
        connect(page,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this]{refresh();});
        connect(panel,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this]{refresh();});
        refresh();
    }
public:
    void reloadProfile(){refresh();}
private:
    struct Row {QString gesture;QPushButton *button;QCheckBox *repeat;};
    std::shared_ptr<TrackpadPreferences> preferences;
    QPointer<QWidget> editor;
    QComboBox *fingers,*page,*panel,*context;
    QLabel *status;
    QList<Row> rows;
    int count() const{return fingers->currentIndex()==0?3:4;}
    QString scope() const{return TrackpadGestureBindings::contextKey(page->currentData().toString(),panel->currentData().toString(),context->currentData().toString());}
    QJsonObject effective(const QString &gesture) const {
        return TrackpadGestureBindings::resolve(preferences?preferences->value().bindings:QJsonObject{},count(),scope(),gesture);
    }
    void refresh() {
        for(const auto &row:rows) {
            const QSignalBlocker guard(row.repeat);
            const auto binding=effective(row.gesture);const auto type=binding["type"].toString();
            QString label=type=="jog"?tr("Native jog"):type=="none"?tr("Off"):type=="audio-level"?tr("Audio Level (continuous)"):binding["label"].toString();
            if(preferences && scope()!="default" && TrackpadGestureBindings::explicitBinding(preferences->value().bindings,count(),scope(),row.gesture).isEmpty())
                label=tr("Inherited: %1").arg(label);
            row.button->setText(label);row.button->setEnabled(bool(preferences) && preferences->error().isEmpty());
            row.repeat->setEnabled(row.button->isEnabled() && type=="command");row.repeat->setChecked(binding["repeat"].toBool());
            row.repeat->setToolTip(tr("While moving, repeat the chosen native command at a limited rate."));
        }
    }
    void save(const QString &gesture,const QJsonObject &binding) {
        if(!preferences)return;
        auto value=preferences->value();TrackpadGestureBindings::assign(value.bindings,count(),scope(),gesture,binding);
        const auto error=preferences->save(value);
        status->setText(error.isEmpty()?tr("Assignment saved."):error);refresh();
    }
    void choose(const Row &row) {
        QMenu menu(this);
        auto *inherit=menu.addAction(scope()=="default"?tr("Restore default"):tr("Inherit default"));
        auto *jog=menu.addAction(tr("Native jog"));jog->setEnabled(page->currentData()=="edit");auto *off=menu.addAction(tr("Off"));
        auto *audio=menu.addAction(tr("Audio Level (continuous)"));
        audio->setEnabled(page->currentData()=="edit" && context->currentData()=="audio" &&
            (row.gesture=="up" || row.gesture=="down"));
        auto *command=menu.addAction(tr("Choose Resolve command…"));command->setEnabled(bool(editor));
        const auto choice=menu.exec(row.button->mapToGlobal(QPoint(0,row.button->height())));
        if(choice==inherit)save(row.gesture,{});
        else if(choice==jog)save(row.gesture,{{"type","jog"}});
        else if(choice==off)save(row.gesture,{{"type","none"}});
        else if(choice==audio)save(row.gesture,{{"type","audio-level"}});
        else if(choice==command)chooseCommand(row);
    }
    void chooseCommand(const Row &row) {
        QDialog dialog(this);dialog.setWindowTitle(tr("Assign trackpad gesture"));dialog.resize(780,520);
        auto *layout=new QVBoxLayout(&dialog);
        auto *browser=new NativeCommandBrowser(&dialog);layout->addWidget(browser);
        auto *notice=new QLabel(tr("Choose an enabled Application command from Resolve's native catalog."),&dialog);
        notice->setWordWrap(true);layout->addWidget(notice);
        if(!browser->bind(editor)){status->setText(tr("Resolve's command catalog is unavailable."));return;}
        QJsonObject chosen;
        browser->assignRequested=[&]{
            const auto id=browser->selectedCommand();
            const auto descriptor=browser->commandDescriptor(id);
            if(!NativeCommandDispatch::supports(descriptor)) {
                notice->setText(tr("This command's native dispatch is unavailable in the preview."));
                browser->chooseFor(row.gesture);return;
            }
            chosen={{"type","command"},{"id",id},{"label",browser->commandLabel(id)},{"repeat",false}};
            dialog.accept();
        };
        browser->chooseFor(row.gesture);if(dialog.exec()==QDialog::Accepted && !chosen.isEmpty())save(row.gesture,chosen);
    }
};
}
