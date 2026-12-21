// SPDX-License-Identifier: MIT
#pragma once
#include "../platform/nativekeyboardeditor.h"
#include "speededitorcustomization.h"
#include "inputcustomizationtabs.h"
#include "trackpadpreferences.h"
#if defined(OPENGATE_INPUT_CUSTOMIZATION_PREVIEW) && defined(Q_OS_MAC) && defined(__arm64__)
#include "trackpadphysicswidget.h"
#endif
#include "embeddeddialoganchor.h"
#include "nativekeyboardinputguard.h"
#if defined(OPENGATE_INPUT_CUSTOMIZATION_PREVIEW) && defined(Q_OS_MAC) && defined(__arm64__)
#include "keyboarddoubletaplayoutprobe.h"
#endif
#include <QPointer>
#include <QTabWidget>
#include <QTabBar>
#include <QTimer>
#include <QToolButton>
#include <QSignalBlocker>

namespace Unbound {
// Owns one native editor and its sibling device tab in a parked panel surface.
// ManagedPanelSession remains the sole owner of placement, scale and persistence.
class InputCustomizationPanel {
public:
    using Factory=std::function<QDialog *(QWidget *,QString &)>;
    explicit InputCustomizationPanel(Factory factory=NativeKeyboardEditor::create,
        std::shared_ptr<SpeedEditorProfiles> profiles={},SpeedEditorCustomization::RuntimeStatus runtimeStatus={},std::shared_ptr<TrackpadPreferences> trackpadPreferences={})
        :factory(std::move(factory)),deviceProfiles(std::move(profiles)),runtimeStatus(std::move(runtimeStatus)),trackpadPreferences(std::move(trackpadPreferences)){}
    InputCustomizationPanel(const InputCustomizationPanel &)=delete;
    InputCustomizationPanel &operator=(const InputCustomizationPanel &)=delete;
    ~InputCustomizationPanel() {
        disconnectCallbacks();
        if(abandoned)return;
        delete content;
        delete parking;
    }
    static QString id() {return "openGateInputCustomizationPanel";}
    static QString label() {return "Keyboard & Panels Customization";}
    std::function<void()> closeRequested;
    void setKeyboardLayer(std::function<void(QDialog *)> attach) {keyboardLayer=std::move(attach);if(keyboard && keyboardLayer)keyboardLayer(keyboard);}
    QWidget *ensure(QWidget *page,QString &error) {
        if(content)return content;
        if(!page){error="The Edit workspace is not available.";return nullptr;}
        auto parked=new QWidget(page);parked->setObjectName("openGateInputCustomizationParking");parked->hide();
        auto editor=factory(parked,error);
        if(!editor){delete parked;return nullptr;}
        parking=parked;
        editor->ensurePolished();
        const auto nativeSize=editor->size().expandedTo(editor->minimumSizeHint());
        auto tabs=new InputCustomizationTabs(parked);content=tabs;keyboard=editor;
        tabs->setObjectName(id());tabs->setProperty("openGateReachableOverflow",true);
        tabs->setProperty("openGateMinimumContentScale",1.0);
        tabs->setProperty("openGatePersistSelectedTab",true);
        tabs->setDocumentMode(true);
        tabs->setPalette(editor->palette());tabs->setFont(editor->font());
        editor->setParent(tabs,Qt::Widget);
        editor->setWindowModality(Qt::NonModal);
        editor->setMinimumSize(nativeSize);
        tabs->addTab(editor,"Keyboard Customization");
        new EmbeddedDialogAnchor(editor);
        NativeKeyboardInputGuard::install(editor);
        if(keyboardLayer)keyboardLayer(editor);
#if defined(OPENGATE_INPUT_CUSTOMIZATION_PREVIEW) && defined(Q_OS_MAC) && defined(__arm64__)
        KeyboardDoubleTapLayoutProbe::schedule(editor);
#endif
        if(!deviceProfiles)deviceProfiles=std::make_shared<SpeedEditorProfiles>();
        auto device=new SpeedEditorCustomization(deviceProfiles,tabs,NativeCommandIdentity::snapshot,runtimeStatus);speedEditor=device;
        tabs->addTab(device,"Speed Editor Customization");
#if defined(OPENGATE_INPUT_CUSTOMIZATION_PREVIEW) && defined(Q_OS_MAC) && defined(__arm64__)
        auto *trackpad=new TrackpadPhysicsWidget(trackpadPreferences,tabs,editor);trackpadWidget=trackpad;
        trackpad->closeRequested=[this]{if(closeRequested)closeRequested();};
        tabs->addTab(trackpad,"Trackpad Physics");
#endif
        device->bindNativeCommands(editor);
        device->closeRequested=[this]{if(closeRequested)closeRequested();};
        finishedConnection=QObject::connect(editor,&QDialog::finished,tabs,[this]{
            if(closeRequested)closeRequested();
        });
        tabConnection=QObject::connect(tabs,&QTabWidget::currentChanged,tabs,[this,device](int index){
            if(index==0 && keyboard)keyboard->show();
            if(index==1 && keyboard)device->bindNativeCommands(keyboard);
#if defined(OPENGATE_INPUT_CUSTOMIZATION_PREVIEW) && defined(Q_OS_MAC) && defined(__arm64__)
            if(index==2 && trackpadWidget)trackpadWidget->bindNativeCommands();
#endif
        });
        tabs->resize(nativeSize.width(),nativeSize.height()+tabs->tabBar()->sizeHint().height());
        tabs->setProperty("openGateFloatingMinimumSize",tabs->size());
        tabs->hide();
        return tabs;
    }
    std::shared_ptr<SpeedEditorProfiles> speedProfiles() const{return deviceProfiles;}
    std::shared_ptr<TrackpadPreferences> trackpadProfiles() const{return trackpadPreferences;}
    void selectSpeedProfile(const QString &id){if(speedEditor)speedEditor->selectProfile(id);else if(deviceProfiles)deviceProfiles->select(id);}
    void selectTrackpadProfile(const QString &id){
#if defined(OPENGATE_INPUT_CUSTOMIZATION_PREVIEW) && defined(Q_OS_MAC) && defined(__arm64__)
        if(trackpadWidget){trackpadWidget->selectProfile(id);return;}
#endif
        if(trackpadPreferences)trackpadPreferences->select(id);
    }
    void recalled() {if(keyboard && content && content->currentIndex()==0)keyboard->show();}
    void abandonForQuit() {abandoned=true;closeRequested={};disconnectCallbacks();}
private:
    Factory factory;
    std::function<void(QDialog *)> keyboardLayer;
    std::shared_ptr<SpeedEditorProfiles> deviceProfiles;
    SpeedEditorCustomization::RuntimeStatus runtimeStatus;
    std::shared_ptr<TrackpadPreferences> trackpadPreferences;
    QPointer<QWidget> parking;
    QPointer<QTabWidget> content;
    QPointer<QDialog> keyboard;
    QPointer<SpeedEditorCustomization> speedEditor;
#if defined(OPENGATE_INPUT_CUSTOMIZATION_PREVIEW) && defined(Q_OS_MAC) && defined(__arm64__)
    QPointer<TrackpadPhysicsWidget> trackpadWidget;
#endif
    QMetaObject::Connection finishedConnection,tabConnection;
    bool abandoned=false;
    void disconnectCallbacks() {
        QObject::disconnect(finishedConnection);QObject::disconnect(tabConnection);
        if(speedEditor)speedEditor->closeRequested={};
#if defined(OPENGATE_INPUT_CUSTOMIZATION_PREVIEW) && defined(Q_OS_MAC) && defined(__arm64__)
        if(trackpadWidget)trackpadWidget->closeRequested={};
#endif
    }
};
}
