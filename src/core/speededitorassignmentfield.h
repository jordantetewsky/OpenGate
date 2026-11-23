// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorprofile.h"
#include "speededitorholdrepeatcontrol.h"
#include "speededitornativecommands.h"
#include <QComboBox>
#include <QEvent>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMouseEvent>
#include <QSignalBlocker>
#include <QToolButton>
#include <QVBoxLayout>
#include <functional>

namespace Unbound {
// One assignment's editable-looking command field and independent behavior
// selector. Emits requests; never stores a profile or writes an assignment.
class SpeedEditorAssignmentField : public QWidget {
public:
    explicit SpeedEditorAssignmentField(QWidget *parent):QWidget(parent) {
        auto rows=new QVBoxLayout(this);rows->setContentsMargins(0,4,0,4);rows->setSpacing(6);
        auto layout=new QHBoxLayout;layout->setContentsMargins(0,0,0,0);layout->setSpacing(8);rows->addLayout(layout);
        command=new QLineEdit(this);command->setReadOnly(true);
        command->setObjectName("openGateSpeedEditorCommandField");
        command->setCursor(Qt::PointingHandCursor);command->installEventFilter(this);
        command->setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Fixed);
        command->setMinimumWidth(70);
        mode=new QComboBox(this);mode->setObjectName("openGateSpeedEditorAssignmentKind");
        mode->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        mode->setMinimumContentsLength(9);
        clear=new QToolButton(this);clear->setText(QString::fromUtf8("×"));
        clear->setObjectName("openGateSpeedEditorClearAssignment");clear->setToolTip("Remove assignment");
        clear->setAccessibleName("Remove assignment");
        layout->addWidget(command);layout->addWidget(clear);layout->addStretch(1);layout->addWidget(mode);
        repeat=new SpeedEditorHoldRepeatControl(this);rows->addWidget(repeat);repeat->hide();
        repeat->editRequested=[this](QJsonObject value){if(editRequested)editRequested(value);};
        connect(clear,&QToolButton::clicked,this,[this]{
            if(editRequested)editRequested({{"unassigned",true}});
            beginChoosing();
        });
        connect(mode,qOverload<int>(&QComboBox::currentIndexChanged),this,[this]{
            if(updating)return;
            const auto kind=mode->currentData().toString();
            if(kind=="custom") {beginChoosing();return;}
            if(editRequested)editRequested(kind=="disabled"?QJsonObject{{"disabled",true}}:
                kind=="native" && modified?QJsonObject{{"native",true}}:QJsonObject{});
        });
    }
    void present(const QJsonObject &binding,const QString &label,bool isModified,
                 const QString &inherited,bool writable,const QString &description,const QString &nativeLabel=QString("Native behavior"),bool hold=false) {
        updating=true;modified=isModified;canWrite=writable;
        mode->clear();if(modified)mode->addItem("Inherit","inherit");
        mode->addItem("Native","native");mode->addItem("Disabled","disabled");mode->addItem("Custom","custom");
        const auto id=binding["command"].toString();
        const auto kind=binding["unassigned"]==true?QString("custom"):binding["disabled"]==true?QString("disabled"):!id.isEmpty()?QString("custom"):
            binding["native"]==true || !modified?QString("native"):QString("inherit");
        mode->setCurrentIndex(mode->findData(kind));
        const auto text=kind=="disabled"?QString("Disabled"):kind=="native"?nativeLabel:
            kind=="inherit"?"Inherited: "+inherited:id.isEmpty()?QString():label.isEmpty()?"Unavailable: "+id:label;
        fullText=text;savedKind=kind;picking=false;updateText();
        command->setPlaceholderText("Click to assign…");
        command->setProperty("nativeAssignment",kind=="native");
        command->setStyleSheet(kind=="native"?"QLineEdit { color: #9eafc0; }":QString());
        const bool linked=!SpeedEditorNativeCommands::operationRows(id,"hold").isEmpty();
        command->setToolTip(description+"\n"+text+"\nClick to reveal the command; choose another command to replace it."+
            (linked?QString("\nThis is one continuous function. Its Hold and dial rows (or both mode directions) change together."):QString()));
        clear->setToolTip(linked?"Remove function from its linked rows":"Remove assignment");
        command->setAccessibleName(description+" assignment");
        mode->setToolTip("Native restores Resolve's action. Disabled prevents this gesture. Custom chooses a command.");
        command->setEnabled(true);mode->setEnabled(writable);clear->setEnabled(writable && !text.isEmpty());updating=false;
        repeat->present(binding,writable);repeat->setVisible(hold && SpeedEditorNativeCommands::operationRows(id,"hold").isEmpty());
    }
    void cancelChoosing() {
        if(!picking)return;
        const QSignalBlocker block(mode);mode->setCurrentIndex(mode->findData(savedKind));
        picking=false;updateText();
    }
    std::function<void()> chooseRequested,revealRequested;
    std::function<void(QJsonObject)> editRequested;
protected:
    void resizeEvent(QResizeEvent *event) override {QWidget::resizeEvent(event);updateText();}
    bool eventFilter(QObject *object,QEvent *event) override {
        if(object==command && (event->type()==QEvent::Resize || event->type()==QEvent::FontChange) && !picking)updateText();
        if(object==command && command->isEnabled()) {
            const bool keyboard=event->type()==QEvent::KeyPress &&
                (static_cast<QKeyEvent *>(event)->key()==Qt::Key_Return ||
                 static_cast<QKeyEvent *>(event)->key()==Qt::Key_Enter ||
                 static_cast<QKeyEvent *>(event)->key()==Qt::Key_Space);
            if((event->type()==QEvent::MouseButtonRelease && static_cast<QMouseEvent *>(event)->button()==Qt::LeftButton) || keyboard) {if(!fullText.isEmpty() && revealRequested)revealRequested();if(canWrite)beginChoosing(false);return true;}
        }
        return QWidget::eventFilter(object,event);
    }
private:
    QLineEdit *command;
    QComboBox *mode;
    QToolButton *clear;
    SpeedEditorHoldRepeatControl *repeat;
    bool modified=false,updating=false,picking=false,canWrite=false;
    QString fullText,savedKind;
    void updateText() {
        const int desired=command->fontMetrics().horizontalAdvance(fullText.isEmpty()?QString("Click to assign…"):fullText)+20;
        command->setFixedWidth(qMax(70,qMin(desired,width()-mode->sizeHint().width()-clear->sizeHint().width()-32)));
        command->setText(command->fontMetrics().elidedText(fullText,Qt::ElideRight,qMax(1,command->contentsRect().width()-12)));
        command->setCursorPosition(0);
    }
    void beginChoosing(bool focusSearch=true) {
        if(!canWrite)return;
        const QSignalBlocker block(mode);
        if(focusSearch || fullText.isEmpty())mode->setCurrentIndex(mode->findData("custom"));
        picking=true;
        if(fullText.isEmpty() || focusSearch){command->clear();command->setPlaceholderText("Choose a command on the right…");}
        if(chooseRequested)chooseRequested();
    }
};
}
