// SPDX-License-Identifier: MIT
#pragma once
#include "atomicjsonfile.h"
#include "settingsprofile.h"
#include <QAbstractButton>
#include <QAction>
#include <QMenu>
#include <QPointer>
#include <QTimer>

namespace Unbound {
// Only a user action changes the saved choices. Resolve can rebuild its
// menu and buttons independently and may initialize either one first.
class PageNavigationChoices : public QObject {
public:
    void load() {
        const auto workspace=qEnvironmentVariable("UNBOUND_WORKSPACE_FILE");
        path=workspace.isEmpty()?settingsProfilePath("PageNavigation.json"):
            QFileInfo(workspace).dir().filePath("PageNavigation.json");
        QFile file(path);
        if(file.open(QIODevice::ReadOnly))settings=QJsonDocument::fromJson(file.readAll()).object();
    }
    bool openGate() const {return settings["show_opengate"].toBool(true);}
    void openGate(bool visible) {save("show_opengate",visible);}
    void bind(QWidget *surface,QMenu &menu) {
        footer=surface;
        for(auto *action:menu.actions()) {
            const auto id=action->objectName();
            if(!action->isCheckable() || !buttons().contains(id))continue;
            if(actions.value(id)!=action) {
                if(auto *previous=actions.value(id).data())disconnect(previous,nullptr,this,nullptr);
                actions[id]=action;
                connect(action,&QAction::triggered,this,[this,id](bool visible){
                    save(id,visible);
                    apply(id);
                });
                connect(action,&QAction::toggled,this,[this,id]{
                    if(!restoring)QTimer::singleShot(0,this,[this,id]{apply(id);});
                });
            }
            apply(id);
        }
    }
    void detach() {
        for(auto action:actions)if(action)disconnect(action,nullptr,this,nullptr);
        actions.clear();
        footer=nullptr;
    }
    void showing(QWidget *button) {
        if(!button || !footer || !footer->isAncestorOf(button))return;
        const auto id=buttons().key(button->objectName());
        if(!id.isEmpty() && settings.contains(id) && !settings[id].toBool())button->hide();
    }
private:
    static const QHash<QString,QString> &buttons() {
        static const QHash<QString,QString> map{
            {"workspaceShowPageMedia","buttonBrowsePanel"},{"workspaceShowPagePhoto","buttonPhotoPanel"},
            {"workspaceShowPageFirstCut","buttonFirstCutPanel"},{"workspaceShowPageEdit","buttonConformPanel"},
            {"workspaceShowPageFusion","buttonFusionPanel"},{"workspaceShowPageColor","buttonColorPanel"},
            {"workspaceShowPageFairlight","buttonAudioPanel"},{"workspaceShowPageDeliver","buttonDeliverPanel"}};
        return map;
    }
    QString path;
    QJsonObject settings;
    QHash<QString,QPointer<QAction>> actions;
    QPointer<QWidget> footer;
    bool restoring=false;
    void apply(const QString &id) {
        auto *action=actions.value(id).data();
        if(!action || !footer || !settings.contains(id))return;
        const bool visible=settings[id].toBool();
        if(action->isChecked()!=visible) {
            restoring=true;
            action->setChecked(visible);
            restoring=false;
        }
        auto *button=footer->findChild<QAbstractButton *>(buttons().value(id));
        if(button && button->isHidden()==visible)button->setVisible(visible);
    }
    void save(const QString &id,bool visible) {
        if(path.isEmpty() || settings.value(id)==QJsonValue(visible))return;
        settings[id]=visible;
        if(!QDir().mkpath(QFileInfo(path).absolutePath()) || !AtomicJsonFile::write(path,settings))
            qWarning("OpenGate could not save page visibility.");
    }
};
}
