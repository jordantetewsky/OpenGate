// SPDX-License-Identifier: MIT
#pragma once
#include <QObject>
#include <QPointer>
#include <QVBoxLayout>
#include "diagnostics.h"
#include "../platform/workspacewindowintegration.h"
namespace Unbound {
// Lease a page's layout as one unit, keeping its native slot graph intact for
// restoration. Only a custom arrangement occupies the page while the lease is
// active. This does not create, decorate or hide the main native window.
class NativeRootLayout : public QObject {
public:
    explicit NativeRootLayout(QObject *owner=nullptr) : QObject(owner) {}
    ~NativeRootLayout() override { restore(); }
    bool active() const { return page && nativeLayout && customLayout; }
    static QWidget *presentationOwner(QWidget *nativePage) {
        if (!nativePage) return nullptr;
        for (auto body:nativePage->findChildren<QWidget *>("unboundNativeArrangement")) {
            auto owner=body->parentWidget();
            if (body->property("unboundNativeArrangementRoot").toBool() &&
                body->property("unboundNativeArrangementPage").value<QObject *>()==nativePage &&
                owner && owner->layout() && owner->layout()->indexOf(body)>=0) return owner;
        }
        return nativePage;
    }
    static bool ownsParkedWidget(QWidget *widget,QWidget *nativePage) {
        if(!widget || !nativePage || widget==nativePage)return false;
        for(auto parent=widget->parentWidget();parent;parent=parent->parentWidget())
            if(parent->objectName()=="unboundNativeLayoutStash" && parent->parentWidget()==nativePage->window() &&
               parent->property("unboundParkedNativePage").value<QObject *>()==nativePage && parent->layout())return true;
        return false;
    }
    static bool contains(QWidget *nativePage,QWidget *container) {
        if (!nativePage || !container || container==nativePage) return false;
        for (auto ancestor=container; ancestor && ancestor!=nativePage; ancestor=ancestor->parentWidget()) {
            auto marker=ancestor->parentWidget();
            if (ancestor->property("unboundScopedNativeArrangement").toBool() && marker &&
                marker->objectName().startsWith("unboundNativePanelPosition_") && marker->layout() &&
                marker->layout()->indexOf(ancestor)>=0 && nativePage->isAncestorOf(marker)) return true;
            auto owner=ancestor->parentWidget();
            if (owner && (owner==nativePage || (nativePage->isAncestorOf(owner) &&
                ancestor->property("unboundNativeArrangementPage").value<QObject *>()==nativePage)) &&
                ancestor->property("unboundNativeArrangementRoot").toBool())
                return owner->layout() && owner->layout()->indexOf(ancestor)>=0;
        }
        return false;
    }
    static QWidget *restorationParent(QWidget *nativePage,QWidget *originalParent,QLayout *originalLayout) {
        if (!nativePage || !originalParent || !originalLayout || originalParent->layout()==originalLayout) return originalParent;
        auto retained=originalLayout->parentWidget();
        return retained && retained->layout()==originalLayout &&
            retained->property("unboundNativeLayoutRemainder").toBool() && contains(nativePage,retained)
            ? retained : originalParent;
    }
    static QWidget *logicalParent(QWidget *nativePage,QWidget *currentParent) {
        if (currentParent && ((currentParent->property("unboundNativeLayoutRemainder").toBool() && contains(nativePage,currentParent)) ||
            (currentParent->objectName()=="unboundNativeLayoutStash" && currentParent->property("unboundParkedNativePage").value<QObject *>()==nativePage))) {
            auto owner=qobject_cast<QWidget *>(currentParent->property("unboundParkedLayoutOwner").value<QObject *>());
            return owner ? owner : nativePage;
        }
        return currentParent;
    }
    QString mount(QWidget *nativePage,QWidget *arrangement,QWidget *layoutOwner=nullptr) {
        if (!layoutOwner) layoutOwner=nativePage;
        if (page || !nativePage || !layoutOwner || !layoutOwner->layout() || !arrangement || arrangement->isWindow() ||
            (layoutOwner!=nativePage && !nativePage->isAncestorOf(layoutOwner)) ||
            arrangement==layoutOwner || arrangement->isAncestorOf(layoutOwner))
            return QStringLiteral("The native workspace layout is not available.");
        logicalPage=nativePage;page=layoutOwner; surface=arrangement; main=page->window(); nativeLayout=page->layout();
        pageDestroyed=connect(page,&QObject::destroyed,this,[this] {
            if (stash) stash->deleteLater();
            clear(); logEvent("workspace.native-root.owner-destroyed");
        });
        minimum=page->minimumSize(); policy=page->sizePolicy();
        for (auto child : page->findChildren<QWidget *>(QString(),Qt::FindDirectChildrenOnly))
            if (child!=surface && !child->isWindow()) baselineVisibility.append({child,child->isHidden(),child->geometry()});
        const auto margins=nativeLayout->contentsMargins();
        stash=new QWidget(main); stash->setObjectName("unboundNativeLayoutStash"); stash->hide();
        stash->setProperty("unboundParkedNativePage",QVariant::fromValue<QObject *>(logicalPage));
        stash->setProperty("unboundParkedLayoutOwner",QVariant::fromValue<QObject *>(page));
        stash->setLayout(nativeLayout);
        if (page->layout() || stash->layout()!=nativeLayout) {
            if (!page->layout() && stash->layout()==nativeLayout) page->setLayout(nativeLayout);
            // A native callback may have installed a different page layout.
            // Retain our parked native tree rather than deleting its controls.
            if (page->layout()==nativeLayout) { delete stash.data(); clear(); }
            else logEvent("workspace.native-root.mount-rejected",{{"reason","native-layout-changed-during-transfer"}});
            return QStringLiteral("Could not preserve the native workspace layout.");
        }
        // Preserve visibility of unmanaged direct children too; native custom
        // widgets are not necessarily represented by a QLayoutItem.
        for (auto child : page->findChildren<QWidget *>(QString(),Qt::FindDirectChildrenOnly))
            if (child!=surface && !child->isWindow()) { visibility.append({child,child->isHidden(),child->geometry()}); child->hide(); }
        auto safeMargins=margins;safeMargins.setTop(qMax(margins.top(),nativeWorkspaceTopInset(page)));
        customLayout=new QVBoxLayout(page); customLayout->setContentsMargins(safeMargins); customLayout->setSpacing(0);
        customLayout->addWidget(surface);
        rootProperty=surface->property("unboundNativeArrangementRoot");
        rootPageProperty=surface->property("unboundNativeArrangementPage");
        surface->setProperty("unboundNativeArrangementRoot",true);
        surface->setProperty("unboundNativeArrangementPage",QVariant::fromValue<QObject *>(logicalPage));
        page->setMinimumSize(0,0); surface->show();
        logEvent("workspace.native-root.mount",{{"page",logicalPage->objectName()},{"layout_owner",page->objectName()},{"native_layout",nativeLayout->metaObject()->className()}});
        return {};
    }
    // Keep the still-native layout as a real leaf of the arrangement. This is
    // deliberately explicit: adopting only some panes must not hide all others.
    QString retainNativeRemainder(QWidget *container) {
        if (!active() || remainder || !container || container->layout() ||
            !contains(logicalPage,container) || container==surface || stash->isAncestorOf(container))
            return QStringLiteral("The remaining native workspace cannot be placed here.");
        remainder=container;
        auto layout=new QVBoxLayout(container); layout->setContentsMargins(0,0,0,0); layout->setSpacing(0);
        layout->addWidget(stash);
        stash->setProperty("unboundNativeLayoutRemainder",true);
        for (const auto &item : visibility) if (item.widget && item.widget->parentWidget()==page) {
            item.widget->setParent(stash); item.widget->setGeometry(item.geometry); item.widget->setVisible(!item.hidden);
        }
        stash->show();
        logEvent("workspace.native-root.remainder",{{"page",page->objectName()},{"unmanaged_controls",visibility.size()}});
        return {};
    }
    bool restore() {
        if (!page) return true;
        if (!nativeLayout || !stash || stash->layout()!=nativeLayout || page->layout()!=customLayout) {
            logEvent("workspace.native-root.restore-rejected",{{"reason","native-or-custom-layout-replaced"}});
            return false;
        }
        // Park our tree before returning the original layout. Never delete a
        // native control merely because its presentation container is retiring.
        auto parking=new QWidget(main); parking->hide(); parking->setLayout(customLayout);
        auto nativeVisibility=baselineVisibility;
        if (remainder) {
            nativeVisibility.clear();
            for (auto child : stash->findChildren<QWidget *>(QString(),Qt::FindDirectChildrenOnly))
                if (!child->isWindow()) nativeVisibility.append({child,child->isHidden(),child->geometry()});
        }
        page->setLayout(nativeLayout);
        if (page->layout()!=nativeLayout) {
            if (!page->layout()) page->setLayout(customLayout);
            if (surface && parking->isAncestorOf(surface)) {
                if (parking->layout()) parking->layout()->removeWidget(surface);
                surface->setProperty("unboundNativeArrangementRoot",rootProperty);
                surface->setProperty("unboundNativeArrangementPage",rootPageProperty);
                surface->setParent(main); surface->hide();
            }
            delete parking;
            logEvent("workspace.native-root.restore-rejected",{{"reason","native-layout-transfer-failed"}});
            return false;
        }
        if (surface) {
            if (parking->layout()) parking->layout()->removeWidget(surface);
            surface->setProperty("unboundNativeArrangementRoot",rootProperty);
            surface->setProperty("unboundNativeArrangementPage",rootPageProperty);
            surface->setParent(main); surface->hide();
        }
        page->setMinimumSize(minimum); page->setSizePolicy(policy);
        // QLayout defers showing reparented children. Apply logical visibility
        // now so an immediate command can find a just-restored native panel.
        for (const auto &item : nativeVisibility)
            if (item.widget && item.widget->parentWidget()==page) item.widget->setVisible(!item.hidden);
        for (const auto &item : visibility)
            if (item.widget) {
                if (item.widget->parentWidget()==stash) { item.widget->setParent(page); item.widget->setGeometry(item.geometry); }
                if (item.widget->parentWidget()==page) item.widget->setVisible(!item.hidden);
            }
        disconnect(pageDestroyed);
        delete parking; delete stash.data();
        logEvent("workspace.native-root.restore",{{"page",logicalPage ? logicalPage->objectName() : QString()},{"layout_owner",page->objectName()},{"native_layout_restored",true}});
        clear(); return true;
    }
private:
    void clear() {
        disconnect(pageDestroyed); pageDestroyed={};
        logicalPage=nullptr;page=nullptr; main=nullptr; surface=nullptr; stash=nullptr; remainder=nullptr; nativeLayout=nullptr; customLayout=nullptr;
        visibility.clear(); baselineVisibility.clear();
    }
    QPointer<QWidget> logicalPage,page,main,surface,stash,remainder;
    QPointer<QLayout> nativeLayout,customLayout;
    struct NativeVisibility { QPointer<QWidget> widget; bool hidden; QRect geometry; };
    QList<NativeVisibility> visibility,baselineVisibility;
    QMetaObject::Connection pageDestroyed;
    QSize minimum; QSizePolicy policy;
    QVariant rootProperty,rootPageProperty;
};
}
