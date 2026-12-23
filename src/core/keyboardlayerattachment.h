// SPDX-License-Identifier: MIT
#pragma once
#include "keyboardgesturelayerwidget.h"
#include "keyboardlayerselection.h"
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
        if((object==keyboard || object==info || object==commandsHost || object==nativeSave) && (event->type()==QEvent::Resize || event->type()==QEvent::LayoutRequest || event->type()==QEvent::Show)){place();if(object==keyboard && event->type()==QEvent::Resize && artwork && artwork->isVisible())QTimer::singleShot(0,artwork,[this]{if(artwork)artwork->measure();});}
        if(object==presetOptions && event->type()==QEvent::MouseButtonPress)QTimer::singleShot(0,this,[this]{
            if(!presetOptions)return;
            auto *menu=qobject_cast<QMenu *>(QApplication::activePopupWidget());
            if(menu && (presetOptions->isAncestorOf(menu) || (presetOptions->parentWidget() && presetOptions->parentWidget()->isAncestorOf(menu))))attachProfileOptions(menu);
        });
        if(object==commandsHost && event->type()==QEvent::Show)NativeKeyboardCommandCategories::install(commandsHost,qobject_cast<QWidget *>(parent()));
        if(object==keyboard && event->type()==QEvent::Hide)refresh.stop();
        if(object==keyboard && event->type()==QEvent::Show && button && button->isChecked())refresh.start();
        return false;
    }
private:
    QPointer<QWidget> keyboard,info,commandsHost;
    QPointer<NativeCommandBrowser> browser;
    QPointer<QPushButton> button,nativeSave,footerSave;
    QPointer<QWidget> presetOptions;
    QSizePolicy nativeCommandPolicy;
    QPointer<KeyboardGestureLayerWidget> layer;
    QPointer<KeyboardLayerArtwork> artwork;
    QKeySequence selectedKey;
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
            NativeKeyboardCommandCategories::install(commandsHost,editor);
        }
        artwork=new KeyboardLayerArtwork(keyboard);
        layer=new KeyboardGestureLayerWidget(editor,doubles,holds,currentProfile,info,std::move(state));layer->changed=[this,changed]{if(changed)changed();refreshArtwork();};layer->artworkChanged=[this]{refreshArtwork();syncSave();};layer->setInlineBrowser(browser);layer->hide();
        button=new QPushButton(tr("Double Tap"),keyboard);button->setObjectName("openGateKeyboardDoubleTapSelector");button->setCheckable(true);
        button->setFocusPolicy(Qt::NoFocus);
        button->setStyleSheet("QPushButton { color: #929292; border: 1px solid #434952; background: transparent; border-radius: 10px; } "
                              "QPushButton:hover { color: #c8c8c8; border-color: #626973; } "
                              "QPushButton:checked { color: #8cc5ff; border: 1px solid #559cf0; background: #293d52; }");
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
            layer->setVisible(selected);artwork->setVisible(selected);
            showBrowser(selected,selected?editor:nullptr);
            if(selected){layer->setInlineBrowser(browser);if(browser)browser->choiceCanceled={};layer->selectKey(selectedKey);}
            if(selected){lastPreset=layer->selectedProfile();place();layer->raise();layer->refresh();refreshArtwork();artwork->measure();refresh.start();}
            else refresh.stop();syncSave();
        });
        for(auto *candidate:editor->findChildren<QPushButton *>())if(candidate->text().trimmed()=="Save" && candidate->objectName()!="keyboardLayerSave" && !layer->isAncestorOf(candidate)) {
            nativeSave=candidate;footerSave=new QPushButton(candidate->text(),candidate->parentWidget());
            footerSave->setObjectName("openGateKeyboardFooterSave");footerSave->setFont(candidate->font());footerSave->hide();layer->useExternalSave();
            candidate->installEventFilter(this);
            connect(footerSave,&QPushButton::clicked,this,[this]{if(layer && layer->save()){syncSave();if(nativeSave && nativeSave->isEnabled())nativeSave->click();}});
            connect(candidate,&QPushButton::clicked,this,[this]{if(layer && layer->dirty())layer->save();});break;
        }
        refresh.setInterval(250);connect(&refresh,&QTimer::timeout,this,[this]{if(layer && layer->isVisible() && lastPreset!=layer->selectedProfile()){lastPreset=layer->selectedProfile();layer->selectKey(selectedKey);refreshArtwork();syncSave();}});
        auto *selection=new KeyboardLayerSelection(this);selection->selected=[this](const QKeySequence &key){selectedKey=key;if(layer)layer->selectKey(key);refreshArtwork();syncSave();if(artwork && artwork->isVisible())QTimer::singleShot(0,artwork,[this]{if(artwork && artwork->isVisible())artwork->refreshStroke();});};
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
        auto *reset=menu->addAction(tr("Reset Double Tap layer"));reset->setObjectName("openGateResetDoubleTapLayer");
        const auto visibility=[this,reset=QPointer<QAction>(reset)]{if(reset)reset->setVisible(button && button->isChecked() && layer && !layer->selectedProfile().isEmpty());};
        connect(menu,&QMenu::aboutToShow,this,visibility);visibility();
        connect(reset,&QAction::triggered,this,[this]{if(layer)layer->resetDoubleTap();});
    }
    void syncSave(){if(footerSave && nativeSave){footerSave->setGeometry(nativeSave->geometry());footerSave->setVisible(layer && layer->dirty());if(footerSave->isVisible())footerSave->raise();}}
    void showBrowser(bool visible,QWidget *editor) {
        if(!browser || !commandsHost)return;
        if(visible) {
            if(editor)browser->bind(editor);
            auto policy=nativeCommandPolicy;policy.setRetainSizeWhenHidden(true);commandsHost->setSizePolicy(policy);
            commandsHost->hide();browser->setGeometry(commandsHost->geometry());browser->show();browser->raise();
        } else {browser->hide();browser->cancelChoosing();commandsHost->setSizePolicy(nativeCommandPolicy);commandsHost->show();}
    }
    void refreshArtwork() {
        if(artwork && artwork->isVisible() && layer)artwork->setLayer(layer->doubleTapAssignments(),selectedKey);
    }
    void place() {
        if(!keyboard || !info || !button || !layer)return;
        layer->setGeometry(info->rect());syncSave();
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
            if(h<120 || keyboard->width()<h*2){button->hide();return;}
            target=QRect(qRound(h*0.12),qRound(h*0.89),qRound(h*0.35),qRound(h*0.09));
        }
        if(!keyboard->rect().contains(target)){button->hide();return;}
        button->setGeometry(target);button->setFont(keyboard->font());button->show();button->raise();
        if(artwork && artwork->isVisible()){artwork->setGeometry(keyboard->rect());artwork->raise();button->raise();}
        if(layer->isVisible())layer->raise();
    }
};
}
