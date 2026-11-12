// SPDX-License-Identifier: MIT
#pragma once
#include <QApplication>
#include <QMessageBox>
#include <QTimer>
#include <functional>

namespace OpenGateTest {
// Headless fixtures report unexpected dialogs as failures and dismiss them.
// They must never interrupt the user's live Resolve session.
class DialogFixture : public QObject {
public:
    explicit DialogFixture(std::function<void(QString)> failure):failure(std::move(failure)){qApp->installEventFilter(this);}
    ~DialogFixture() override {qApp->removeEventFilter(this);}
    std::function<void(QMessageBox *)> expected;
protected:
    bool eventFilter(QObject *object,QEvent *event) override {
        auto message=qobject_cast<QMessageBox *>(object);if(!message)return false;
        if(event->type()==QEvent::Polish)message->setAttribute(Qt::WA_DontShowOnScreen);
        if(event->type()==QEvent::Show)QTimer::singleShot(0,message,[this,message]{
            if(expected){auto action=std::move(expected);expected={};action(message);}
            else {failure(message->text());message->done(QMessageBox::Cancel);}
        });
        return false;
    }
private:
    std::function<void(QString)> failure;
};
}
