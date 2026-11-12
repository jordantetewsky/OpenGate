// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorprofile.h"
#include <QComboBox>
#include <QEvent>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMouseEvent>
#include <QSignalBlocker>
#include <functional>

namespace Unbound {
// One assignment's editable-looking command field and independent behavior
// selector. Emits requests; never stores a profile or writes an assignment.
class SpeedEditorAssignmentField : public QWidget {
public:
    explicit SpeedEditorAssignmentField(QWidget *parent):QWidget(parent) {
        auto layout=new QHBoxLayout(this);
        layout->setContentsMargins(0,4,0,4);layout->setSpacing(8);
        command=new QLineEdit(this);command->setReadOnly(true);
        command->setObjectName("openGateSpeedEditorCommandField");
        command->setCursor(Qt::PointingHandCursor);command->installEventFilter(this);
        command->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
        mode=new QComboBox(this);mode->setObjectName("openGateSpeedEditorAssignmentKind");
        mode->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        mode->setMinimumContentsLength(9);
        layout->addWidget(command,1);layout->addWidget(mode);
        connect(mode,qOverload<int>(&QComboBox::currentIndexChanged),this,[this]{
            if(updating)return;
            const auto kind=mode->currentData().toString();
            if(kind=="custom") {beginChoosing();return;}
            if(editRequested)editRequested(kind=="disabled"?QJsonObject{{"disabled",true}}:
                kind=="native" && modified?QJsonObject{{"native",true}}:QJsonObject{});
        });
    }
    void present(const QJsonObject &binding,const QString &label,bool isModified,
                 const QString &inherited,bool writable,const QString &description) {
        updating=true;modified=isModified;
        mode->clear();if(modified)mode->addItem("Inherit","inherit");
        mode->addItem("Native","native");mode->addItem("Disabled","disabled");mode->addItem("Custom","custom");
        const auto id=binding["command"].toString();
        const auto kind=binding["disabled"]==true?QString("disabled"):!id.isEmpty()?QString("custom"):
            binding["native"]==true || !modified?QString("native"):QString("inherit");
        mode->setCurrentIndex(mode->findData(kind));
        const auto text=kind=="disabled"?QString("Disabled"):kind=="native"?QString("Native behavior"):
            kind=="inherit"?"Inherited: "+inherited:label.isEmpty()?"Unavailable: "+id:label;
        fullText=text;savedKind=kind;picking=false;updateText();
        command->setToolTip(description+"\n"+text+"\nClick to choose a command.");
        command->setAccessibleName(description+" assignment");
        mode->setToolTip("Native restores Resolve's action. Disabled prevents this gesture. Custom chooses a command.");
        command->setEnabled(writable);mode->setEnabled(writable);updating=false;
    }
    void cancelChoosing() {
        if(!picking)return;
        const QSignalBlocker block(mode);mode->setCurrentIndex(mode->findData(savedKind));
        picking=false;updateText();
    }
    std::function<void()> chooseRequested;
    std::function<void(QJsonObject)> editRequested;
protected:
    bool eventFilter(QObject *object,QEvent *event) override {
        if(object==command && (event->type()==QEvent::Resize || event->type()==QEvent::FontChange) && !picking)updateText();
        if(object==command && command->isEnabled()) {
            const bool keyboard=event->type()==QEvent::KeyPress &&
                (static_cast<QKeyEvent *>(event)->key()==Qt::Key_Return ||
                 static_cast<QKeyEvent *>(event)->key()==Qt::Key_Enter ||
                 static_cast<QKeyEvent *>(event)->key()==Qt::Key_Space);
            if((event->type()==QEvent::MouseButtonRelease && static_cast<QMouseEvent *>(event)->button()==Qt::LeftButton) || keyboard) {beginChoosing();return true;}
        }
        return QWidget::eventFilter(object,event);
    }
private:
    QLineEdit *command;
    QComboBox *mode;
    bool modified=false,updating=false,picking=false;
    QString fullText,savedKind;
    void updateText() {
        command->setText(command->fontMetrics().elidedText(fullText,Qt::ElideRight,qMax(1,command->contentsRect().width()-12)));
        command->setCursorPosition(0);
    }
    void beginChoosing() {
        const QSignalBlocker block(mode);mode->setCurrentIndex(mode->findData("custom"));
        picking=true;command->clear();command->setPlaceholderText("Choose a command on the right…");
        if(chooseRequested)chooseRequested();
    }
};
}
