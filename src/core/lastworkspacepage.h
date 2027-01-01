// SPDX-License-Identifier: MIT
#pragma once
#include "pagecontext.h"
#include "atomicjsonfile.h"
#include "settingsprofile.h"
#include "pairededitentry.h"
#include "diagnostics.h"
#include <QAbstractButton>
#include <QtCore/qscopeguard.h>
#include <utility>
#include <QTimer>

namespace Unbound {
// The footer's visibility settings are independent of the last page visited.
// A native project can briefly expose a default page while it loads.
class LastWorkspacePage : public QObject {
public:
    LastWorkspacePage(QObject *parent,PairedEditEntry &entry):QObject(parent),editEntry(entry) {
        const auto workspace=qEnvironmentVariable("UNBOUND_WORKSPACE_FILE");
        path=workspace.isEmpty()?settingsProfilePath("LastWorkspacePage.json"):
            QFileInfo(workspace).dir().filePath("LastWorkspacePage.json");
        QFile file(path);
        if(file.open(QIODevice::ReadOnly) && file.size()<4096)
            saved=QJsonDocument::fromJson(file.readAll()).object()["page"].toString();
        if(workspacePageLabel(saved).isEmpty())saved.clear();
        settle.setSingleShot(true);
        settle.setInterval(0);
        connect(&settle,&QTimer::timeout,this,[this]{restore();});
        paintDeadline.setSingleShot(true);
        connect(&paintDeadline,&QTimer::timeout,this,[this]{resumePaint();});
    }
    ~LastWorkspacePage() override {resumePaint();}
    void observe(QWidget *root,QWidget *footer) {
        if(!root || !footer || stopped)return;
        main=root;
        buttons=footer;
        const auto page=currentWorkspacePage(root);
        if(page.isEmpty())return;
        if(!restored && page=="cut" && saved=="edit")deferCutPaint();
        if(!ready) {
            if(!projectReady())return;
            ready=true;
            // Older installations have a working Edit layout but no page file.
            if(saved.isEmpty() && page!="edit" && editEntry.managed && editEntry.managed()) {
                saved="edit";
                migrating=true;
            }
            logEvent("workspace.page.startup",{{"initial",page},{"saved",saved}});
        }
        if(page==observed) {
            if(!restored && !settle.isActive())queueRestore();
            return;
        }
        observed=page;
        if(!saved.isEmpty() && !restored)queueRestore();
        else {
            restored=true;
            checkpoint();
        }
    }
    void navigationEvent(QObject *object,QEvent *event) {
        if(stopped || !main)return;
        const auto type=event->type();
        if(restored) {
            if(deferredPage && (type==QEvent::KeyPress || type==QEvent::MouseButtonPress))resumePaint();
            return;
        }
        if(type==QEvent::Show && object->objectName().startsWith("WStackPage_")) {
            observe(main,buttons);
            return;
        }
        if(type==QEvent::Paint && !ready && object->objectName()=="btnProjectsMainBarProjectList") {
            if(projectReady() && !settle.isActive())settle.start();
            return;
        }
        if(type==QEvent::Hide && ready && object->isWidgetType() && static_cast<QWidget *>(object)->isWindow()) {
            if(!settle.isActive())settle.start();
            return;
        }
        if((!ready && !deferredPage) || (type!=QEvent::MouseButtonPress && type!=QEvent::KeyPress))return;
        auto *widget=qobject_cast<QWidget *>(object);
        if(!widget || widget->window()!=main->window())return;
        if(type==QEvent::MouseButtonPress && !buttons->isAncestorOf(widget))return;
        settle.stop();
        resumePaint();
        restored=true;
        // The native click can change pages after the event filter returns.
        QTimer::singleShot(0,this,[this]{observe(main,buttons);checkpoint();});
    }
    void shutdown() {
        checkpoint();
        stopped=true;
        settle.stop();
        resumePaint();
    }
protected:
    bool eventFilter(QObject *object,QEvent *event) override {
        if(object==deferredPage && event->type()==QEvent::Hide)resumePaint();
        return false;
    }
private:
    PairedEditEntry &editEntry;
    bool projectReady() const {
        for(auto *project:main->findChildren<QAbstractButton *>("btnProjectsMainBarProjectList"))
            if(project->isVisible() && !project->text().trimmed().isEmpty())return true;
        return false;
    }
    void checkpoint() {
        if(!ready || !restored || observed.isEmpty() || (observed==saved && !migrating))return;
        if(QDir().mkpath(QFileInfo(path).absolutePath()) && AtomicJsonFile::write(path,{{"page",observed}})) {
            saved=observed;
            migrating=false;
        }
    }
    QPointer<QWidget> main,buttons;
    QPointer<QWidget> deferredPage;
    QString path,saved,observed;
    bool ready=false,restored=false,stopped=false,migrating=false;
    QTimer settle,paintDeadline;
    void resumePaint() {
        paintDeadline.stop();
        if(auto *page=std::exchange(deferredPage,nullptr).data()) {
            page->removeEventFilter(this);
            page->setUpdatesEnabled(true);
        }
    }
    void deferCutPaint() {
        if(deferredPage || QApplication::activeModalWidget() || QApplication::activePopupWidget())return;
        auto *page=main->findChild<QWidget *>("WStackPage_FirstCut");
        if(page && page->isVisible() && page->updatesEnabled()) {
            deferredPage=page;
            page->installEventFilter(this);
            page->setUpdatesEnabled(false);
            paintDeadline.start(1500);
        }
    }
    void queueRestore() {
        if(saved!=observed && observed=="cut")deferCutPaint();
        settle.start();
    }
    void restore() {
        bool switching=false;
        const auto finish=qScopeGuard([this,&switching]{
            if(!switching || !deferredPage || !deferredPage->isVisible())resumePaint();
        });
        if(stopped || !main || !buttons || QApplication::activeModalWidget() || QApplication::activePopupWidget())return;
        if(!ready || currentWorkspacePage(main)!=observed) {
            observe(main,buttons);
            return;
        }
        if(saved==observed) {
            restored=true;
            checkpoint();
            return;
        }
        static const QHash<QString,QString> names{
            {"media","buttonBrowsePanel"},{"cut","buttonFirstCutPanel"},{"edit","buttonConformPanel"},
            {"fusion","buttonFusionPanel"},{"color","buttonColorPanel"},{"fairlight","buttonAudioPanel"},
            {"photo","buttonPhotoPanel"},{"deliver","buttonDeliverPanel"}};
        auto *button=buttons->findChild<QAbstractButton *>(names.value(saved));
        if(!button || !button->isEnabled())return;
        const bool managed=saved=="edit" && editEntry.managed && editEntry.managed();
        if(managed && !editEntry.available())return;
        restored=true;
        switching=true;
        logEvent("workspace.page.restore",{{"from",observed},{"target",saved},{"managed",managed}});
        if(managed)editEntry.enter();
        else button->click();
    }
};
}
