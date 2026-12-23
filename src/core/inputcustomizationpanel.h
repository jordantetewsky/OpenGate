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
#include "nativekeyboardpreseteditor.h"
#include "keyboardcustomizationheader.h"
#include "keyboardcommandreadability.h"
#include <QLayout>
#include <QPushButton>
#if defined(OPENGATE_INPUT_CUSTOMIZATION_PREVIEW) && defined(Q_OS_MAC) && defined(__arm64__)
#include "keyboarddoubletaplayoutprobe.h"
#endif
#include <QPointer>
#include <QTabWidget>
#include <QTabBar>
#include <QTimer>
#include <QToolButton>
#include <QSignalBlocker>
#include <QScopedValueRollback>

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
        disconnectCallbacks();setProfileSelectionChanged({});
        if(abandoned)return;
        delete content;
        delete parking;
    }
    static QString id() {return "openGateInputCustomizationPanel";}
    static QString label() {return "Keyboard & Panels Customization";}
    std::function<void()> closeRequested;
    void setProfileSelectionChanged(std::function<void()> notify){if(deviceProfiles)deviceProfiles->selectionChanged=notify;if(trackpadPreferences)trackpadPreferences->selectionChanged=notify;}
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
        prepareKeyboard(editor);
        tabs->addTab(editor,"Keyboard Customization");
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

        tabConnection=QObject::connect(tabs,&QTabWidget::currentChanged,tabs,[this,device](int index){
            if(index==0){synchronizeKeyboard();if(keyboard)keyboard->show();}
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
    bool resolvePendingProfiles(){
        if(speedEditor && speedEditor->resolvePending && !speedEditor->resolvePending())return false;
#if defined(OPENGATE_INPUT_CUSTOMIZATION_PREVIEW) && defined(Q_OS_MAC) && defined(__arm64__)
        if(trackpadWidget && trackpadWidget->resolvePending && !trackpadWidget->resolvePending())return false;
#endif
        return true;
    }
    bool nativeKeyboardDraftPending() const{return NativeKeyboardPresetEditor::pending(keyboard);}
    void setActiveKeyboardPreset(QString preset) {
        if(preset.isEmpty() || preset==activeNativePreset)return;
        activeNativePreset=std::move(preset);
        if(content && content->isVisible())synchronizeKeyboard();
    }
    void recalled() {synchronizeKeyboard();if(keyboard && content && content->currentIndex()==0)keyboard->show();}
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
    QString activeNativePreset;
    bool syncingKeyboard=false;
    QPointer<QLabel> keyboardPlaceholder;
    void prepareKeyboard(QDialog *editor) {
        editor->ensurePolished();const auto nativeSize=editor->size().expandedTo(editor->minimumSizeHint());
        editor->setParent(content,Qt::Widget);editor->setWindowModality(Qt::NonModal);editor->setMinimumSize(nativeSize);
        new EmbeddedDialogAnchor(editor);NativeKeyboardInputGuard::install(editor);if(keyboardLayer)keyboardLayer(editor);
        // Apply the native readability delegate before the first visible frame.
        if(auto *commands=findCommandsWidget(editor))wireKeyboardCommandReadability(commands);
        finishedConnection=QObject::connect(editor,&QDialog::finished,content,[this]{if(closeRequested)closeRequested();});
    }
    static QWidget *findCommandsWidget(QDialog *editor) {
        QWidget *result=nullptr;
        for(auto *widget:editor->findChildren<QWidget *>())if(widget->inherits("UiActionsEditorCommandsWidgetImp")) {
            if(result)return nullptr;
            result=widget;
        }
        return result;
    }
    void synchronizeKeyboard() {
        if(!content || !parking || activeNativePreset.isEmpty())return;
        const auto displayed=NativeKeyboardPresetEditor::displayed(keyboard);
        if(keyboard && (displayed.isEmpty() || displayed==activeNativePreset || nativeKeyboardDraftPending()))return;
        // Resolve allows only one live native editor. Retain its visible
        // frame during reconstruction, with the remaining tabs intact.
        if(syncingKeyboard)return;
        QScopedValueRollback<bool> syncing(syncingKeyboard,true);
        const QSignalBlocker blocker(content);const int selected=content->currentIndex();
        if(keyboard) {
            auto *placeholder=new QLabel(content);
            placeholder->setObjectName("openGateKeyboardPresetTransition");
            placeholder->setAlignment(Qt::AlignLeft|Qt::AlignTop);
            placeholder->setMinimumSize(keyboard->minimumSize());
            if(selected==0 && keyboard->isVisible())placeholder->setPixmap(keyboard->grab());
            keyboardPlaceholder=placeholder;
            content->insertTab(0,placeholder,"Keyboard Customization");
            content->setCurrentIndex(selected==0?0:selected+1);
            QObject::disconnect(finishedConnection);
            content->removeTab(content->indexOf(keyboard));delete keyboard.data();
        }
        QString error;auto *replacement=factory(parking,error);
        if(!replacement) {
            if(keyboardPlaceholder)keyboardPlaceholder->setText(error.isEmpty()?QString("Keyboard preset could not be refreshed."):error);
            logEvent("keyboard.preset.editor-refresh-failed",{{"requested",activeNativePreset},{"error",error}});
            return;
        }
        const bool restoreUpdates=content->updatesEnabled();
        if(restoreUpdates)content->setUpdatesEnabled(false);
        keyboard=replacement;prepareKeyboard(replacement);
        content->insertTab(0,replacement,"Keyboard Customization");
        if(keyboardPlaceholder){content->removeTab(content->indexOf(keyboardPlaceholder));delete keyboardPlaceholder.data();}
        content->setCurrentIndex(selected);
        // Only the visible device tab needs its newly created native model
        // immediately. The existing tab entry path binds the others on recall.
        if(selected==1 && speedEditor)speedEditor->bindNativeCommands(keyboard);
#if defined(OPENGATE_INPUT_CUSTOMIZATION_PREVIEW) && defined(Q_OS_MAC) && defined(__arm64__)
        if(trackpadWidget){trackpadWidget->setNativeEditor(keyboard);if(selected==2)trackpadWidget->bindNativeCommands();}
#endif
        if(selected==0){
            keyboard->show();
            if(keyboard->layout())keyboard->layout()->activate();
            KeyboardCustomizationHeader::settle(keyboard);
            if(keyboard->layout())keyboard->layout()->activate();
            if(auto *commands=findCommandsWidget(keyboard))wireKeyboardCommandReadability(commands);
        }
        if(restoreUpdates)content->setUpdatesEnabled(true);
        logEvent("keyboard.preset.editor-synchronized",{{"requested",activeNativePreset},{"displayed",NativeKeyboardPresetEditor::displayed(keyboard)}});
    }
    void disconnectCallbacks() {
        QObject::disconnect(finishedConnection);QObject::disconnect(tabConnection);
        if(speedEditor)speedEditor->closeRequested={};
#if defined(OPENGATE_INPUT_CUSTOMIZATION_PREVIEW) && defined(Q_OS_MAC) && defined(__arm64__)
        if(trackpadWidget)trackpadWidget->closeRequested={};
#endif
    }
};
}
