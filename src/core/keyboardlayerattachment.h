// SPDX-License-Identifier: MIT
#pragma once
#include "keyboardgesturelayerwidget.h"
#include "keyboardlayerselection.h"
#include "keyboardchordwidget.h"
#include "textediting.h"
#include "keyboardlayerartwork.h"
#include "keyboardcustomizationheader.h"
#include "nativekeyboardcommandcategories.h"
#include "diagnostics.h"
#include <QAbstractButton>
#include <QAccessible>
#include <QDialog>
#include <QPushButton>
#include <QTimer>
#include <QMenu>
#include <QToolButton>

namespace Unbound {
// Hosts one additional layer selector and an assignment surface over the
// native Active Key area. The keyboard diagram and native command editor
// remain owned by Resolve. An exact native modifier anchor takes precedence.
class KeyboardLayerAttachment : public QObject {
public:
    static void install(QDialog *editor,KeyboardDoubleTapProfiles &doubles,KeyboardHeldEditProfiles &holds,
                        KeyboardGestureLayerWidget::Profile profile,std::function<void()> changed,NativeCommandCatalog::Loader loader=NativeCommandIdentity::snapshot,std::shared_ptr<KeyboardLayerEditingState> state={}) {
        if(!editor || editor->findChild<QObject *>("openGateKeyboardLayerAttachment"))return;
        QWidget *keyboard=nullptr;
        for(auto *candidate:editor->findChildren<QWidget *>())if(candidate->inherits("UiKeyboardLayout")){if(keyboard)return;keyboard=candidate;}
        auto *info=editor->findChild<QWidget *>("frameKeyboardKeyInfo");
        if(!keyboard || !info){logEvent("keyboard.double-tap.layer-unavailable",{{"keyboard",bool(keyboard)},{"key_info",bool(info)}});return;}
        new KeyboardLayerAttachment(editor,keyboard,info,doubles,holds,std::move(profile),std::move(changed),std::move(loader),std::move(state));
    }
protected:
    bool eventFilter(QObject *object,QEvent *event) override {
        if(chordButton && chordButton->isChecked() && chords && chords->isVisible() &&
           (event->type()==QEvent::ShortcutOverride || event->type()==QEvent::KeyPress || event->type()==QEvent::KeyRelease)) {
            auto *focus=QApplication::focusWidget();auto *editor=qobject_cast<QWidget *>(parent());
            if(focus && editor && editor->isAncestorOf(focus) && !textEditor(focus) && !QApplication::activeModalWidget()) {
                auto *key=static_cast<QKeyEvent *>(event);
                // Navigation and typing in text editors retain normal UI handling.
                if(event->type()==QEvent::ShortcutOverride){event->accept();return true;}
                if(key->isAutoRepeat())return true;
                if(event->type()==QEvent::KeyRelease){captureDown.remove(key->key());if(captureDown.isEmpty() && captureStroke.size()>1 && chords->awaitingCapture())chords->completeCapture();return true;}
                if(key->key()==Qt::Key_Return && chords->awaitingCapture()){chords->completeCapture();return true;}
                if(key->key()==Qt::Key_Escape){chords->cancelCapture();captureDown.clear();return true;}
                if(KeyboardChord::modifierKey(key->key()))return true;
                const int physical=KeyboardChord::physical(key->key()|int(key->modifiers()));
                if(captureDown.isEmpty()){captureStroke.clear();if(chords->selectedAssigned())chords->addKey(0);}
                captureDown.insert(key->key());captureStroke.insert(physical);
                if(captureStroke.size()>1)chords->selectPhysical(captureStroke,int(key->modifiers()));else chords->addKey(key->key()|int(key->modifiers()));return true;
            }
        }
        if((object==keyboard || object==info || object==commandsHost || object==nativeSave) && (event->type()==QEvent::Resize || event->type()==QEvent::LayoutRequest || event->type()==QEvent::Show)){place();if(object==keyboard && event->type()==QEvent::Resize && artwork && artwork->isVisible())QTimer::singleShot(0,artwork,[this]{if(artwork)artwork->measure();});}
        if(object==presetOptions && event->type()==QEvent::MouseButtonPress)QTimer::singleShot(0,this,[this]{
            if(!presetOptions)return;
            auto *menu=qobject_cast<QMenu *>(QApplication::activePopupWidget());
            if(menu && (presetOptions->isAncestorOf(menu) || (presetOptions->parentWidget() && presetOptions->parentWidget()->isAncestorOf(menu))))attachProfileOptions(menu);
        });
        if(object==commandsHost && event->type()==QEvent::Show)NativeKeyboardCommandCategories::install(commandsHost,qobject_cast<QWidget *>(parent()),
            &editingState->draft,[this]{return layer?layer->selectedProfile():QString{};},[this]{syncSave();});
        if(object==keyboard && event->type()==QEvent::Hide)refresh.stop();
        if(object==keyboard && event->type()==QEvent::Show && button && (button->isChecked() || (chordButton && chordButton->isChecked())))refresh.start();
        return false;
    }
private:
    QPointer<QWidget> keyboard,info,commandsHost;
    QPointer<NativeCommandBrowser> browser;
    QPointer<QPushButton> button,chordButton,nativeSave,footerSave;
    QPointer<KeyboardChordWidget> chords;
    std::shared_ptr<KeyboardLayerEditingState> editingState;
    QSet<int> captureDown,captureStroke;
    QPointer<QWidget> presetOptions;
    QSizePolicy nativeCommandPolicy;
    QPointer<KeyboardGestureLayerWidget> layer;
    QPointer<KeyboardLayerArtwork> artwork;
    QPointer<QLabel> gestureAssignment;
    QKeySequence selectedKey;
    int nativeModifiers=0,nativePhysicalModifiers=0;
    QTimer refresh;
    QString lastPreset;
    KeyboardLayerAttachment(QDialog *editor,QWidget *keyboard,QWidget *info,KeyboardDoubleTapProfiles &doubles,
        KeyboardHeldEditProfiles &holds,KeyboardGestureLayerWidget::Profile profile,std::function<void()> changed,NativeCommandCatalog::Loader loader,std::shared_ptr<KeyboardLayerEditingState> state)
        :QObject(editor),keyboard(keyboard),info(info) {
        setObjectName("openGateKeyboardLayerAttachment");
        auto currentProfile=[editor,profile] {
            const auto text=[](QWidget *widget){
                auto name=widget->property("text").toString().trimmed();
                if(name.isEmpty())name=widget->property("title").toString().trimmed();
                if(name.isEmpty())if(auto *button=qobject_cast<QAbstractButton *>(widget))name=button->text().trimmed();
                if(name.isEmpty())for(auto *label:widget->findChildren<QLabel *>())if(!label->text().trimmed().isEmpty()){name=label->text().trimmed();break;}
                if(name.isEmpty())if(auto *accessible=QAccessible::queryAccessibleInterface(widget))name=accessible->text(QAccessible::Name).trimmed();
                if(name.endsWith('*'))name.chop(1);
                return name.trimmed();
            };
            // Resolve renders the preset name separately from the dropdown button.
            if(auto *label=editor->findChild<QLabel *>("lblPresetName")) {
                const auto name=text(label);if(!name.isEmpty())return name;
                return QString();
            }
            if(editor->inherits("UiActionsEditorDialog") || editor->inherits("UiActionsEditorDialogImp"))return QString();
            for(auto *widget:editor->findChildren<QWidget *>()){
                if(widget->objectName()!="btnPresetSelectionButton" && widget->objectName()!="buttonListPresets")continue;
                const auto name=text(widget);
                if(!name.isEmpty() && name!="Presets" && name!="..." && name!=QString::fromUtf8("…"))return name;
            }
            // Resolve's persisted preset can differ from the preset displayed in
            // the dialog until Save. Never display or write another preset's layer.
            if(editor->inherits("UiActionsEditorDialog") || editor->findChild<QWidget *>("frameKeyboardKeyInfo"))return QString();
            return profile?profile():QString();
        };
        for(auto *candidate:editor->findChildren<QWidget *>())if(candidate->inherits("UiActionsEditorCommandsWidgetImp")) {
            if(commandsHost){commandsHost=nullptr;break;}commandsHost=candidate;
        }
        if(commandsHost) {
            browser=new NativeCommandBrowser(commandsHost->parentWidget(),std::move(loader));browser->setPalette(commandsHost->palette());browser->hide();nativeCommandPolicy=commandsHost->sizePolicy();
            commandsHost->installEventFilter(this);

        }
        editingState=state?state:std::make_shared<KeyboardLayerEditingState>(doubles,holds);
        if(commandsHost)NativeKeyboardCommandCategories::install(commandsHost,editor,&editingState->draft,
            currentProfile,[this]{syncSave();});
        artwork=new KeyboardLayerArtwork(keyboard);
        gestureAssignment=new QLabel(tr("Cycle Gesture Speed"),info);
        gestureAssignment->setObjectName("openGateGestureSpeedAssignment");
        gestureAssignment->setAttribute(Qt::WA_TransparentForMouseEvents);
        gestureAssignment->setAlignment(Qt::AlignCenter);
        gestureAssignment->hide();
        layer=new KeyboardGestureLayerWidget(editor,doubles,holds,currentProfile,info,editingState);layer->changed=[this,changed]{if(changed)changed();if(chords && chords->isVisible())chords->refresh(false);refreshArtwork();};layer->artworkChanged=[this]{refreshArtwork();syncSave();};layer->setInlineBrowser(browser);layer->hide();
        button=new QPushButton(tr("Double Tap"),keyboard);button->setObjectName("openGateKeyboardDoubleTapSelector");button->setCheckable(true);
        button->setFocusPolicy(Qt::NoFocus);
        button->setStyleSheet("QPushButton { color: #929292; border: 1px solid #434952; background: transparent; border-radius: 10px; } "
                              "QPushButton:hover { color: #c8c8c8; border-color: #626973; } "
                              "QPushButton:checked { color: #8cc5ff; border: 1px solid #559cf0; background: #293d52; }");
        if(editingState->chordDraft.available()) {
            chords=new KeyboardChordWidget(editingState->chordDraft,currentProfile,info);chords->hide();
            chords->changed=[this]{refreshArtwork();syncSave();};
            chordButton=new QPushButton(tr("Chords"),keyboard);chordButton->setObjectName("openGateKeyboardChordSelector");chordButton->setCheckable(true);chordButton->setFocusPolicy(Qt::NoFocus);
            chordButton->setStyleSheet("QPushButton { color: #929292; border: 1px solid #434952; background: transparent; border-radius: 10px; } QPushButton:checked { color: #e8bd61; border: 1px solid #c69b40; background: #403728; }");
            connect(chordButton,&QPushButton::toggled,this,[this,editor](bool selected){
                if(selected){const QSignalBlocker b(button);button->setChecked(false);layer->hide();chords->show();chords->setFocus(Qt::OtherFocusReason);artwork->show();showBrowser(true,editor);chords->setBrowser(browser);const int released=nativePhysicalModifiers & ~int(QApplication::keyboardModifiers());chords->selectNativeKey(selectedKey.count()==1?selectedKey[0]:0,nativeModifiers & ~released);lastPreset=layer->selectedProfile();place();chords->raise();artwork->measure();refresh.start();}
                else {chords->hide();artwork->hide();showBrowser(false,nullptr);refresh.stop();captureDown.clear();}
                refreshArtwork();syncSave();
            });
            qApp->installEventFilter(this);
        }
        presetOptions=editor->findChild<QWidget *>("btnKeyboardMappingOptions");
        if(presetOptions){
            if(auto *tool=qobject_cast<QToolButton *>(presetOptions.data()))if(tool->menu())attachProfileOptions(tool->menu());
            for(auto *menu:presetOptions->findChildren<QMenu *>())attachProfileOptions(menu);
            presetOptions->installEventFilter(this);
        }
        button->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(button,&QPushButton::customContextMenuRequested,this,[this](QPoint point){
            if(!layer || !button->isChecked() || layer->selectedProfile().isEmpty())return;
            QMenu menu(button);auto *defaults=menu.addAction(tr("Default Double Tap Delay…"));auto *reset=menu.addAction(tr("Reset Double Tap layer"));
            const auto selected=menu.exec(button->mapToGlobal(point));if(!layer)return;
            if(selected==defaults)layer->editProfileDefault();else if(selected==reset)layer->resetDoubleTap();
        });
        connect(button,&QPushButton::toggled,this,[this,editor](bool selected){
            if(!layer)return;
            if(selected && chordButton){const QSignalBlocker block(chordButton);chordButton->setChecked(false);chords->hide();captureDown.clear();}
            layer->setVisible(selected);artwork->setVisible(selected);
            showBrowser(selected,selected?editor:nullptr);
            if(selected){layer->setInlineBrowser(nullptr);layer->setInlineBrowser(browser);if(browser){browser->choiceCanceled={};browser->beginAssignment={};}layer->selectKey(selectedKey);}
            if(selected){lastPreset=layer->selectedProfile();place();layer->raise();layer->refresh();refreshArtwork();artwork->measure();refresh.start();}
            else refresh.stop();syncSave();
        });
        for(auto *candidate:editor->findChildren<QPushButton *>())if(candidate->text().trimmed()=="Save" && candidate->objectName()!="keyboardLayerSave" && !layer->isAncestorOf(candidate)) {
            nativeSave=candidate;footerSave=new QPushButton(candidate->text(),candidate->parentWidget());
            footerSave->setObjectName("openGateKeyboardFooterSave");footerSave->setFont(candidate->font());footerSave->hide();layer->useExternalSave();
            candidate->installEventFilter(this);
            connect(footerSave,&QPushButton::clicked,this,[this]{if(saveLayers()){syncSave();if(nativeSave && nativeSave->isEnabled())nativeSave->click();}});
            connect(candidate,&QPushButton::clicked,this,[this]{if(layer && layer->dirty())saveLayers();});break;
        }
        refresh.setInterval(250);connect(&refresh,&QTimer::timeout,this,[this]{if(layer && (layer->isVisible() || (chords && chords->isVisible())) && lastPreset!=layer->selectedProfile()){lastPreset=layer->selectedProfile();if(chords && chords->isVisible())chords->addKey(0);else layer->selectKey(selectedKey);refreshArtwork();syncSave();}});
        auto *selection=new KeyboardLayerSelection(this);selection->selected=[this](const QKeySequence &key){const auto before=selectedKey;selectedKey=key;if(key.count()==1){nativeModifiers=key[0]&KeyboardChord::modifierMask;nativePhysicalModifiers=nativeModifiers & int(QApplication::keyboardModifiers());}if(chords && chordButton && chordButton->isChecked()){if(key.count()==1){if(before.count()==1 && KeyboardChord::physical(before[0])==KeyboardChord::physical(key[0]) && ((before[0]^key[0])&KeyboardChord::modifierMask))chords->modifiers(key[0]);else {const bool nativeModsChanged=before.count()==1 && ((before[0]^key[0])&KeyboardChord::modifierMask);const int mods=nativeModsChanged?key[0]&KeyboardChord::modifierMask:chords->selection().modifiers;chords->addKey(KeyboardChord::physical(key[0])|mods,true);}chords->setFocus(Qt::OtherFocusReason);}}else if(layer)layer->selectKey(key);refreshArtwork();syncSave();if(artwork && artwork->isVisible())QTimer::singleShot(0,artwork,[this]{if(artwork && artwork->isVisible())artwork->refreshStroke();});};
        selection->modifiersOnly=[this](int mods){nativeModifiers=mods&KeyboardChord::modifierMask;nativePhysicalModifiers=nativeModifiers & int(QApplication::keyboardModifiers());if(chords && chordButton && chordButton->isChecked())chords->modifiers(mods);};
        const auto connected=selection->bind(keyboard);
        keyboard->installEventFilter(this);info->installEventFilter(this);
        KeyboardCustomizationHeader::install(editor,keyboard);
        place();
        logEvent("keyboard.double-tap.layer",{{"native_key_selection_connected",connected},{"inline_commands",bool(browser)}});
    }
    void attachProfileOptions(QMenu *menu) {
        if(!menu || menu->findChild<QAction *>("openGateResetDoubleTapLayer"))return;
        auto *defaults=menu->addAction(tr("Default Double Tap Delay…"));defaults->setObjectName("openGateDefaultDoubleTapDelay");
        const auto defaultVisibility=[this,defaults=QPointer<QAction>(defaults)]{if(defaults)defaults->setVisible(layer && !layer->selectedProfile().isEmpty());};
        connect(menu,&QMenu::aboutToShow,this,defaultVisibility);defaultVisibility();
        connect(defaults,&QAction::triggered,this,[this]{if(layer)layer->editProfileDefault();});
        auto *copy=menu->addAction(tr("Copy Double Tap Keys"));copy->setObjectName("openGateCopyDoubleTapKeys");
        auto *paste=menu->addAction(tr("Paste Double Tap Keys"));paste->setObjectName("openGatePasteDoubleTapKeys");
        auto *import=menu->addAction(tr("Import Double Tap Keys…"));
        auto *exportKeys=menu->addAction(tr("Export Double Tap Keys…"));
        const auto updateTransfer=[this,copy,paste,import,exportKeys]{
            const bool available=layer && !layer->selectedProfile().isEmpty();
            for(auto *action:{copy,import,exportKeys})action->setEnabled(available);
            paste->setEnabled(available && layer->canPasteDoubleTap());
        };
        connect(menu,&QMenu::aboutToShow,this,updateTransfer);updateTransfer();
        connect(copy,&QAction::triggered,this,[this]{if(layer)layer->copyDoubleTap();});
        connect(paste,&QAction::triggered,this,[this]{if(layer)layer->pasteDoubleTap();});
        connect(import,&QAction::triggered,this,[this]{if(layer)layer->importDoubleTap();});
        connect(exportKeys,&QAction::triggered,this,[this]{if(layer)layer->exportDoubleTap();});
        if(chords){
            menu->addSeparator();auto *defaultsChord=menu->addAction(tr("Default Chord Timing…"));auto *copyChord=menu->addAction(tr("Copy Chord Assignments"));auto *pasteChord=menu->addAction(tr("Paste Chord Assignments"));auto *importChord=menu->addAction(tr("Import Chords…"));auto *exportChord=menu->addAction(tr("Export Chords…"));
            pasteChord->setObjectName("openGatePasteChords");pasteChord->setEnabled(false);
            const auto updateChordTransfer=[this,defaultsChord,copyChord,pasteChord,importChord,exportChord]{const bool available=layer && !layer->selectedProfile().isEmpty() && chords;for(auto *action:{defaultsChord,copyChord,importChord,exportChord})action->setEnabled(available);pasteChord->setEnabled(available && chords->canPaste());};
            connect(menu,&QMenu::aboutToShow,this,updateChordTransfer);updateChordTransfer();
            connect(defaultsChord,&QAction::triggered,this,[this]{chords->defaultTiming();syncSave();});connect(copyChord,&QAction::triggered,this,[this]{chords->copy();});connect(pasteChord,&QAction::triggered,this,[this]{chords->paste();syncSave();});connect(importChord,&QAction::triggered,this,[this]{chords->importLayer();syncSave();});connect(exportChord,&QAction::triggered,this,[this]{chords->exportLayer();});
        }
        auto *reset=menu->addAction(tr("Reset Double Tap layer"));reset->setObjectName("openGateResetDoubleTapLayer");
        const auto visibility=[this,reset=QPointer<QAction>(reset)]{if(reset)reset->setVisible(button && button->isChecked() && layer && !layer->selectedProfile().isEmpty());};
        connect(menu,&QMenu::aboutToShow,this,visibility);visibility();
        connect(reset,&QAction::triggered,this,[this]{if(layer)layer->resetDoubleTap();});
    }
    bool saveLayers(){return layer && layer->save();}
    void syncSave(){
        if(footerSave && nativeSave){
            footerSave->setGeometry(nativeSave->geometry());
            footerSave->setVisible(layer && layer->dirty());
            if(footerSave->isVisible())footerSave->raise();
        }
        if(!gestureAssignment || !layer || !artwork || !info)return;
        const auto profile=layer->selectedProfile();
        const bool regular=layer->isHidden() && (!chords || chords->isHidden());
        const auto key=regular && !profile.isEmpty()?editingState->draft.entry(profile).speedKey:QKeySequence{};
        artwork->showGestureSpeed(key,nativeModifiers,regular);
        const bool selected=!key.isEmpty() && key==selectedKey;
        if(selected) {
            const auto width=qMax(0,info->width()-160);
            gestureAssignment->setGeometry(100,0,width,qMin(30,info->height()));
            gestureAssignment->raise();
        }
        gestureAssignment->setVisible(selected);
    }
    void showBrowser(bool visible,QWidget *editor) {
        if(!browser || !commandsHost)return;
        auto *deviceSearch=browser->findChild<QLineEdit *>("openGateDeviceCommandSearch");
        QLineEdit *nativeSearch=nullptr;
        for(auto *field:commandsHost->findChildren<QLineEdit *>()) {
            if(field->parentWidget() && field->parentWidget()->inherits("QKeySequenceEdit"))continue;
            if(field->isHidden())continue;
            if(nativeSearch){nativeSearch=nullptr;break;}
            nativeSearch=field;
        }
        if(visible) {
            if(editor)browser->bind(editor);
            if(nativeSearch && deviceSearch)deviceSearch->setText(nativeSearch->text());
            auto policy=nativeCommandPolicy;policy.setRetainSizeWhenHidden(true);commandsHost->setSizePolicy(policy);
            commandsHost->hide();browser->setGeometry(commandsHost->geometry());browser->show();browser->raise();
        } else {
            if(browser->isVisible() && nativeSearch && deviceSearch)nativeSearch->setText(deviceSearch->text());
            browser->hide();browser->cancelChoosing();commandsHost->setSizePolicy(nativeCommandPolicy);commandsHost->show();
        }
    }
    void refreshArtwork() {
        if(artwork && artwork->isVisible() && layer){if(chordButton && chordButton->isChecked() && chords)artwork->setChords(chords->bindings(),chords->selection());else artwork->setLayer(layer->doubleTapAssignments(),selectedKey);}
    }
    void place() {
        if(!keyboard || !info || !button || !layer)return;
        layer->setGeometry(info->rect());if(chords)chords->setGeometry(info->rect());syncSave();
        if(browser && commandsHost){browser->setGeometry(commandsHost->geometry());if(browser->isVisible())browser->raise();}
        QRect target;
        for(auto *candidate:keyboard->findChildren<QAbstractButton *>())if(candidate!=button && candidate->text().trimmed().endsWith("Cmd")) {
            target=QRect(candidate->mapTo(keyboard,QPoint(0,candidate->height()*2)),candidate->size());break;
        }
        if(!target.isValid()) {
            // UiKeyboardLayout draws its modifier stack internally. The exact
            // supported Mac layout reserves the lower-left modifier cell under
            // Cmd. Scale within that cell, rather than overlaying keys.
            const auto h=keyboard->height();
            if(h<120 || keyboard->width()<h*2){button->hide();if(chordButton)chordButton->hide();return;}
            target=QRect(qRound(h*0.12),qRound(h*0.89),qRound(h*0.35),qRound(h*0.09));
        }
        if(!keyboard->rect().contains(target)){button->hide();if(chordButton)chordButton->hide();return;}
        if(chordButton){
            const int available=qRound(keyboard->height()*.60);
            const int doubleWidth=keyboard->fontMetrics().horizontalAdvance(button->text())+14;
            const int chordWidth=keyboard->fontMetrics().horizontalAdvance(chordButton->text())+14;
            const int total=doubleWidth+chordWidth+4;
            if(total<=available){
                const int left=(available-total)/2;target=QRect(left,target.top(),doubleWidth,target.height());
                chordButton->setGeometry(target.right()+5,target.top(),chordWidth,target.height());
            }else{
                const auto row=target;target.moveTop(qMax(0,row.top()-row.height()-3));chordButton->setGeometry(row);
            }
            chordButton->setFont(keyboard->font());chordButton->show();chordButton->raise();
        }
        button->setGeometry(target);button->setFont(keyboard->font());button->show();button->raise();
        if(artwork && artwork->isVisible()){artwork->setGeometry(keyboard->rect());artwork->raise();button->raise();if(chordButton)chordButton->raise();}
        if(layer->isVisible())layer->raise();if(chords && chords->isVisible())chords->raise();
    }
};
}
