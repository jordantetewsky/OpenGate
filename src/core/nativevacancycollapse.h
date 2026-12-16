// SPDX-License-Identifier: MIT
#pragma once
#include <QBoxLayout>
#include <QGridLayout>
#include <QSplitter>
#include <QStackedWidget>
#include <QPointer>
#include <QSet>
#include <QTimer>
#include <functional>
#include <memory>
#include <utility>
#include "diagnostics.h"
#include "nativeeditviewergap.h"
namespace Unbound {
// Collapse empty native container branches and restore only branches we hid.
class NativeVacancyCollapse : public QObject {
public:
    NativeVacancyCollapse() {
        refresh.setSingleShot(true);
        connect(&refresh,&QTimer::timeout,this,[this] { updateObserved(); });
    }
    ~NativeVacancyCollapse() { restore(); }
    std::function<bool()> blocked;
    void observe(QWidget *page,const QList<QWidget *> &panels,const QSet<QString> &names) {
        if (!page || names.isEmpty()) { stopObserving();return; }
        if (observedPage && observedPage!=page) stopObserving();
        QList<QPointer<QWidget>> next;
        for (auto panel:panels) if (panel && page->isAncestorOf(panel) && !next.contains(panel))
            next.append(panel);
        if (observedPage!=page || observedPanels!=next) {
            unwatch();
            observedPage=page;
            observedPanels=next;
            for (auto panel:observedPanels) if (panel) panel->installEventFilter(this);
        }
        observedNames=names;
        updateObserved();
    }
    void discover(QWidget *panel) {
        if (!observedPage || !panel || !observedNames.contains(panel->objectName()) ||
            !observedPage->isAncestorOf(panel) || observedPanels.contains(panel)) return;
        observedPanels.append(panel);
        panel->installEventFilter(this);
        if (!refresh.isActive()) refresh.start(0);
    }
    void stopObserving() {
        if (!observedPanels.isEmpty() || observedPage) restore();
    }
    void reveal(QWidget *panel) {
        if (!observedPage || !panel || !observedPage->isAncestorOf(panel)) return;
        for (int i=collapsed.size()-1;i>=0;--i) {
            const auto &branch=collapsed[i].widget;
            if (branch && branch->isAncestorOf(panel)) restoreBranch(collapsed.takeAt(i));
        }
    }
    void abandonForQuit() { unwatch();viewerGap.abandonForQuit();collapsed.clear(); }
    void update(QWidget *page,const QList<QWidget *> &vacancies) {
        update(page,vacancies,{});
    }
    void restore() {
        unwatch();
        viewerGap.clear();
        const auto branches=std::exchange(collapsed,{});
        for (const auto &branch:branches) restoreBranch(branch);
    }
protected:
    bool eventFilter(QObject *,QEvent *event) override {
        const auto type=event->type();
        if ((type==QEvent::ShowToParent || type==QEvent::HideToParent || type==QEvent::ParentChange) &&
            !refresh.isActive()) refresh.start(0);
        return false;
    }
private:
    struct SplitterSizes {
        QPointer<QSplitter> splitter;
        QList<QPointer<QWidget>> children;
        QList<int> sizes;
        bool ownsCurrentChildren() const {
            if (!splitter || children.size()!=splitter->count()) return false;
            for (int i=0;i<children.size();++i) if (children[i]!=splitter->widget(i)) return false;
            return true;
        }
        bool canRestore() const {
            if (!ownsCurrentChildren()) return false;
            // setSizes with zero can change a hidden sibling's native collapse state.
            for (int i=0;i<children.size();++i) if (children[i]->isHidden() || sizes.value(i)<=0) return false;
            return true;
        }
    };
    struct Branch {
        QPointer<QWidget> widget;
        std::shared_ptr<SplitterSizes> sizes;
    };
    std::shared_ptr<SplitterSizes> captureSizes(QWidget *widget) const {
        if (!observedPage) return {};
        auto splitter=qobject_cast<QSplitter *>(widget->parentWidget());
        if (!splitter || splitter->indexOf(widget)<0) return {};
        for (const auto &branch:collapsed) if (branch.sizes && branch.sizes->splitter==splitter &&
            branch.sizes->ownsCurrentChildren()) return branch.sizes;
        auto saved=std::make_shared<SplitterSizes>();
        saved->splitter=splitter;
        saved->sizes=splitter->sizes();
        for (int i=0;i<splitter->count();++i) saved->children.append(splitter->widget(i));
        return saved;
    }
    void restoreBranch(const Branch &branch) {
        if (!branch.widget) return;
        viewerGap.releasing(branch.widget);
        branch.widget->show();
        if (branch.sizes && branch.sizes->canRestore())
            branch.sizes->splitter->setSizes(branch.sizes->sizes);
        logEvent("workspace.native-branch.restored",{{"widget",branch.widget->objectName()}});
    }
    void unwatch() {
        refresh.stop();
        for (auto panel:observedPanels) if (panel) panel->removeEventFilter(this);
        observedPanels.clear();observedNames.clear();observedPage=nullptr;
    }
    void updateObserved() {
        if (!observedPage || !observedPage->isVisible() || (blocked && blocked())) return;
        QList<QWidget *> vacancies;
        QSet<QWidget *> panels;
        for (auto panel:observedPanels) if (panel && observedPage->isAncestorOf(panel)) {
            panels.insert(panel);
            if (panel->isHidden()) vacancies.append(panel);
        }
        update(observedPage,vacancies,panels);
    }
    void update(QWidget *page,const QList<QWidget *> &vacancies,const QSet<QWidget *> &panels) {
        QSet<QWidget *> candidates,vacated,empty;
        for (auto slot:vacancies) {
            if (!slot || !page || !page->isAncestorOf(slot) || !slot->isHidden()) continue;
            vacated.insert(slot);
            for (auto parent=slot->parentWidget();parent && parent!=page && page->isAncestorOf(parent) &&
                !panels.contains(parent) && supported(parent);parent=parent->parentWidget())
                candidates.insert(parent);
        }
        std::function<bool(QWidget *)> occupied=[&](QWidget *container) {
            for (auto child:container->findChildren<QWidget *>(QString(),Qt::FindDirectChildrenOnly)) {
                if (child->isWindow() || vacated.contains(child) || qobject_cast<QSplitterHandle *>(child)) continue;
                if (child->isHidden() && !retained(child)) continue;
                if (candidates.contains(child)) { if (occupied(child)) return true; }
                else return true;
            }
            return false;
        };
        for (auto candidate:candidates) if (!occupied(candidate)) empty.insert(candidate);
        // A previously collapsed branch may now contain a newly shown native
        // panel. Re-evaluate without treating that branch itself as evidence.
        for (int i=collapsed.size()-1;i>=0;--i) {
            const auto &widget=collapsed[i].widget;
            if (!widget || !empty.contains(widget)) restoreBranch(collapsed.takeAt(i));
        }
        for (auto widget:empty) if (!widget->isHidden()) {
            collapsed.append({widget,captureSizes(widget)}); widget->hide();
            logEvent("workspace.native-branch.collapsed",{{"widget",widget->objectName()}});
        }
        QWidget *emptyViewer=nullptr;
        for (const auto &branch:collapsed)
            if (branch.widget && branch.widget->objectName()=="frameEditPageVideoPlayers") emptyViewer=branch.widget;
        viewerGap.observe(emptyViewer);
    }
    QList<Branch> collapsed;
    QPointer<QWidget> observedPage;
    QList<QPointer<QWidget>> observedPanels;
    QSet<QString> observedNames;
    QTimer refresh;
    NativeEditViewerGap viewerGap;
    bool retained(QWidget *widget) const {
        for (const auto &entry:collapsed) if (entry.widget==widget) return true;
        return false;
    }
    static bool supported(QWidget *widget) {
        // Unknown custom-painted native containers are not assumed empty.
        const auto name=QByteArray(widget->metaObject()->className());
        return (name=="QWidget" || name=="QFrame" || qobject_cast<QSplitter *>(widget) || qobject_cast<QStackedWidget *>(widget)) &&
            (qobject_cast<QSplitter *>(widget) || qobject_cast<QStackedWidget *>(widget) ||
             qobject_cast<QBoxLayout *>(widget->layout()) || qobject_cast<QGridLayout *>(widget->layout()));
    }
};
}
