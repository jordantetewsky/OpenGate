// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorprofileedits.h"
#include <QComboBox>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <functional>

namespace Unbound {
// Selected-key behavior UI, explanation and dependency confirmation. Emits a
// requested behavior; schema edits and persistence remain with their owners.
class SpeedEditorBehaviorControls : public QWidget {
public:
    explicit SpeedEditorBehaviorControls(QWidget *parent):QWidget(parent) {
        auto layout=new QVBoxLayout(this);layout->setContentsMargins(0,0,0,0);
        layout->addWidget(new QLabel("Active Key",this));
        active=new QLabel(this);active->setObjectName("openGateSpeedEditorActiveKey");
        active->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);layout->addWidget(active);
        layout->addWidget(new QLabel("Button behavior",this));
        choice=new QComboBox(this);choice->setObjectName("openGateSpeedEditorBehaviorPreview");
        choice->addItem("Button actions","actions");choice->addItem("Jogwheel mode","mode");choice->addItem("Use as modifier","modifier");
        choice->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);choice->setMinimumContentsLength(22);
        choice->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);layout->addWidget(choice);
        help=new QLabel(this);help->setObjectName("openGateSpeedEditorBehaviorHelp");help->setWordWrap(true);
        // Explanation is outside the scrollable assignments. A stable height
        // prevents long modifier-key names from resizing the surrounding editor.
        help->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);help->setFixedHeight(fontMetrics().height()*5);
        help->setAlignment(Qt::AlignLeft|Qt::AlignTop);
        layout->addWidget(help);
        connect(choice,qOverload<int>(&QComboBox::currentIndexChanged),this,[this]{
            if(updating)return;
            const auto next=behavior();
            if(writable && !confirmChange(next)){showControl(key,controls,writable);return;}
            updateHelp();if(behaviorRequested)behaviorRequested(next);
        });
    }
    QString behavior() const {return choice->currentData().toString();}
    std::function<void(QString)> behaviorRequested;
    void showControl(const QString &id,const QJsonObject &values,bool canWrite,bool healthy=true) {
        key=id;controls=values;writable=canWrite;updating=true;
        active->setText(key.isEmpty()?"Select a button or the dial.":speedEditorControlName(key));
        const auto type=controls[key].toObject()["behavior"].toString(SpeedEditorProfile::defaultBehavior(key));
        choice->setCurrentIndex(choice->findData(type));choice->setEnabled(!key.isEmpty() && key!="dial" && !speedEditorNativeMode(key) && healthy);
        updating=false;updateHelp();
    }
    bool confirmReset() {return confirmModifierRemoval();}
private:
    QLabel *active,*help;
    QComboBox *choice;
    QString key;
    QJsonObject controls;
    bool writable=false,updating=false;
    void updateHelp() {
        QString text;
        if(!key.isEmpty() && behavior()=="modifier")text="Like Shift or Control, hold "+speedEditorControlName(key)+
            " to access alternate functions on other Speed Editor buttons or the wheel. Release it to return to normal functions. This role applies across this Speed Editor profile; alternate assignments can differ by panel.";
        else if(speedEditorNativeMode(key))text="Press to select this dial mode. It stays active until you select another mode. Hold a mapped button to temporarily use its dial actions.";
        else if(!key.isEmpty() && behavior()=="mode")text=key=="dial" ?
            "Choose what turning the dial left or right does. Hold a modifier for its alternate assignments." :
            "Press to select this dial mode. Press again to return to the regular dial. Assignments can differ by panel.";
        else if(!key.isEmpty())text="Select a panel and gesture. Click its assignment to reveal the command, then choose another to replace it. Native restores Resolve’s behavior; Disabled prevents that gesture.";
        help->setText(text);
    }
    bool confirmModifierRemoval() {
        if(controls[key].toObject()["behavior"]!="modifier")return true;
        const auto keys=SpeedEditorProfileEdits::dependents(controls,key);if(keys.isEmpty())return true;
        QStringList names;for(const auto &id:keys)names.append(speedEditorControlName(id));
        QMessageBox message(QMessageBox::Question,"Disable modifier","Stop using "+speedEditorControlName(key)+" as a modifier?",QMessageBox::Cancel,this);
        message.setInformativeText("Affected keys: "+names.join(", ")+". Their alternate assignments will stay saved but inactive; normal assignments remain unchanged.");
        QStringList bindings;
        for(const auto &id:keys) {
            const auto control=controls[id].toObject();
            const auto append=[&](const QJsonObject &values,const QString &context){
                const auto assignments=values["modifiers"].toObject()[key].toObject();
                for(auto it=assignments.begin();it!=assignments.end();++it)
                    bindings.append(speedEditorControlName(id)+" · "+context+" · "+SpeedEditorProfile::gestureLabel(it.key()));
            };
            append(control,"Application");const auto contexts=control["contexts"].toObject();
            for(auto it=contexts.begin();it!=contexts.end();++it)append(it.value().toObject(),it.key());
        }
        message.setDetailedText(bindings.join('\n'));
        auto disable=message.addButton("Disable Modifier",QMessageBox::AcceptRole);message.exec();
        return message.clickedButton()==disable;
    }
    bool confirmChange(const QString &next) {
        const auto control=controls[key].toObject();const auto type=control["behavior"].toString(SpeedEditorProfile::defaultBehavior(key));
        if(type=="modifier" && next!="modifier" && !confirmModifierRemoval())return false;
        const auto previous=type=="modifier"?control["previous_behavior"].toString():type;
        if(next!="modifier" && previous!=next &&
           (!control["gestures"].toObject().isEmpty() || !control["modifiers"].toObject().isEmpty() || !control["contexts"].toObject().isEmpty()))
            return QMessageBox::question(this,"Change button behavior","Changing between button actions and wheel mode removes this key's existing assignments. Continue?")==QMessageBox::Yes;
        return true;
    }
};
}
