// SPDX-License-Identifier: MIT
#pragma once
#include "../platform/resolveintegration.h"
#include "atomicjsonfile.h"
#include <QAction>
#include <QDateTime>
#include <QWidget>
#include <memory>
#include <QApplication>
#include <QSet>
#include <QTimer>
#include <QUuid>
#include <functional>

namespace Unbound {
// Invokes Resolve's own keyboard preset API via its internal workflow host.
// The persisted preset watcher remains authoritative for the active name.
class NativeKeyboardPresetControl : public QObject {
public:
    explicit NativeKeyboardPresetControl(QObject *parent):QObject(parent){}
    std::function<void(QString)> report;
    std::function<void(QString)> confirmed;
    void select(const QString &name) {
        if(name.isEmpty() || pending)return;
        QSet<QAction *> matches;
        for(auto *widget:QApplication::allWidgets()) {
            auto actions=widget->actions();actions.append(widget->findChildren<QAction *>(QString(),Qt::FindDirectChildrenOnly));
            for(auto *action:actions) {
            auto label=action->text();label.remove('&');
            if(action->objectName().startsWith("workspaceWIPlugins_") && label=="OpenGate - Load Keyboard Preset")matches.insert(action);
            }
        }
        if(matches.size()!=1 || !(*matches.begin())->isEnabled()){fail("Resolve's keyboard preset command is unavailable.");return;}
        const auto directory=qEnvironmentVariable("UNBOUND_LAUNCH_DIRECTORY",QDir::homePath()+"/Library/Logs/OpenGate");
        const auto token=QUuid::createUuid().toString(QUuid::WithoutBraces);
        const auto request=directory+"/keyboard-preset.request",result=directory+"/keyboard-preset-"+token+".json";
        if(!QDir().mkpath(directory) || !AtomicJsonFile::write(request,{{"name",name},{"token",token},{"issued_ms",QDateTime::currentMSecsSinceEpoch()}})){fail("Could not request the keyboard preset.");return;}
        pending=true;(*matches.begin())->trigger();
        auto *timer=new QTimer(this);timer->setInterval(100);auto remaining=std::make_shared<int>(100);
        connect(timer,&QTimer::timeout,this,[=]{
            QFile file(result);if(!file.exists() && --*remaining>0)return;
            timer->stop();timer->deleteLater();pending=false;
            if(!file.open(QIODevice::ReadOnly)){QFile::remove(request);fail("Resolve did not confirm the keyboard preset change.");return;}
            const auto data=QJsonDocument::fromJson(file.readAll()).object();file.close();QFile::remove(result);
            if(!data["success"].toBool() || data["active"].toString()!=name)fail(data["error"].toString("Resolve could not load the keyboard preset."));
            else if(confirmed)confirmed(name);
        });timer->start();
    }
private:
    bool pending=false;
    void fail(const QString &error){if(report)report(error);}
};
}
