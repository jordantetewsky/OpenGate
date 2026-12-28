// SPDX-License-Identifier: MIT
#pragma once
#include "pagecontext.h"
#include "atomicjsonfile.h"
#include "settingsprofile.h"
#include <QAbstractButton>
#include <QDialog>
#include <QTimer>

namespace Unbound {
// The footer's visibility settings are independent of the last page visited.
// A native project can briefly expose a default page while it loads.
class LastWorkspacePage : public QObject {
public:
    explicit LastWorkspacePage(QObject *parent):QObject(parent) {
        const auto workspace=qEnvironmentVariable("UNBOUND_WORKSPACE_FILE");
        path=workspace.isEmpty()?settingsProfilePath("LastWorkspacePage.json"):
            QFileInfo(workspace).dir().filePath("LastWorkspacePage.json");
        QFile file(path);
        if(file.open(QIODevice::ReadOnly) && file.size()<4096)
            saved=QJsonDocument::fromJson(file.readAll()).object()["page"].toString();
        if(workspacePageLabel(saved).isEmpty())saved.clear();
        settle.setSingleShot(true);
        settle.setInterval(250);
        connect(&settle,&QTimer::timeout,this,[this]{restore();});
    }
    void observe(QWidget *root,QWidget *footer) {
        if(!root || !footer)return;
        main=root;
        buttons=footer;
        const auto page=currentWorkspacePage(root);
        if(page.isEmpty())return;
        if(!ready) {
            auto *project=root->findChild<QAbstractButton *>("btnProjectsMainBarProjectList");
            if(!project || !project->isVisible() || project->text().trimmed().isEmpty())return;
            ready=true;
        }
        if(page==observed)return;
        observed=page;
        if(!saved.isEmpty() && !restored)settle.start();
        else checkpoint();
    }
    void userInput() {
        if(!ready || restored)return;
        settle.stop();
        restored=true;
        checkpoint();
    }
    void checkpoint() {
        if(!ready || observed.isEmpty() || observed==saved || settle.isActive())return;
        if(QDir().mkpath(QFileInfo(path).absolutePath()) && AtomicJsonFile::write(path,{{"page",observed}}))
            saved=observed;
    }
private:
    QPointer<QWidget> main,buttons;
    QString path,saved,observed;
    bool ready=false,restored=false;
    QTimer settle;
    void restore() {
        if(!main || !buttons || QApplication::activeModalWidget() || QApplication::activePopupWidget())return;
        if(currentWorkspacePage(main)!=observed)return;
        restored=true;
        if(saved==observed)return;
        static const QHash<QString,QString> names{
            {"media","buttonBrowsePanel"},{"cut","buttonFirstCutPanel"},{"edit","buttonConformPanel"},
            {"fusion","buttonFusionPanel"},{"color","buttonColorPanel"},{"fairlight","buttonAudioPanel"},
            {"photo","buttonPhotoPanel"},{"deliver","buttonDeliverPanel"}};
        auto *button=buttons->findChild<QAbstractButton *>(names.value(saved));
        if(button && button->isEnabled())button->click();
    }
};
}
