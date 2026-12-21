// SPDX-License-Identifier: MIT
#pragma once
#include "keyboardgesturelayerwidget.h"
#include "keyboardlayerselection.h"
#include "keyboardlayerartwork.h"
#include "diagnostics.h"
#include <QAbstractButton>
#include <QDialog>
#include <QPushButton>
#include <QTimer>

namespace Unbound {
// Hosts one additional layer selector and an assignment surface over the
// native Active Key area. The keyboard diagram and native command editor
// remain owned by Resolve. An exact native modifier anchor takes precedence.
class KeyboardLayerAttachment : public QObject {
public:
    static void install(QDialog *editor,KeyboardDoubleTapProfiles &doubles,KeyboardHeldEditProfiles &holds,
                        KeyboardGestureLayerWidget::Profile profile,std::function<void()> changed) {
        if(!editor || editor->findChild<QObject *>("openGateKeyboardLayerAttachment"))return;
        QWidget *keyboard=nullptr;
        for(auto *candidate:editor->findChildren<QWidget *>())if(candidate->inherits("UiKeyboardLayout")){if(keyboard)return;keyboard=candidate;}
        auto *info=editor->findChild<QWidget *>("frameKeyboardKeyInfo");
        if(!keyboard || !info){logEvent("keyboard.double-tap.layer-unavailable",{{"keyboard",bool(keyboard)},{"key_info",bool(info)}});return;}
        new KeyboardLayerAttachment(editor,keyboard,info,doubles,holds,std::move(profile),std::move(changed));
    }
protected:
    bool eventFilter(QObject *object,QEvent *event) override {
        if((object==keyboard || object==info || object==commandsHost) && (event->type()==QEvent::Resize || event->type()==QEvent::LayoutRequest || event->type()==QEvent::Show)){place();if(object==keyboard && event->type()==QEvent::Resize && artwork && artwork->isVisible())QTimer::singleShot(0,artwork,[this]{if(artwork)artwork->measure();});}
        if(object==keyboard && event->type()==QEvent::Hide)refresh.stop();
        if(object==keyboard && event->type()==QEvent::Show && button && button->isChecked())refresh.start();
        return false;
    }
private:
    QPointer<QWidget> keyboard,info,commandsHost;
    QPointer<NativeCommandBrowser> browser;
    QPointer<QPushButton> button;
    QPointer<KeyboardGestureLayerWidget> layer;
    QPointer<KeyboardLayerArtwork> artwork;
    QKeySequence selectedKey;
    QTimer refresh;
    QString lastPreset;
    KeyboardLayerAttachment(QDialog *editor,QWidget *keyboard,QWidget *info,KeyboardDoubleTapProfiles &doubles,
        KeyboardHeldEditProfiles &holds,KeyboardGestureLayerWidget::Profile profile,std::function<void()> changed)
        :QObject(editor),keyboard(keyboard),info(info) {
        setObjectName("openGateKeyboardLayerAttachment");
        auto currentProfile=[editor,profile] {
            if(auto *preset=editor->findChild<QAbstractButton *>("buttonListPresets")) {
                const auto name=preset->text().trimmed();if(!name.isEmpty() && name!="Presets")return name;
            }
            return profile?profile():QString();
        };
        for(auto *candidate:editor->findChildren<QWidget *>())if(candidate->inherits("UiActionsEditorCommandsWidgetImp")) {
            if(commandsHost){commandsHost=nullptr;break;}commandsHost=candidate;
        }
        if(commandsHost) {
            browser=new NativeCommandBrowser(commandsHost->parentWidget());browser->hide();
            commandsHost->installEventFilter(this);
        }
        artwork=new KeyboardLayerArtwork(keyboard);
        layer=new KeyboardGestureLayerWidget(editor,doubles,holds,currentProfile,info);layer->changed=[this,changed]{if(changed)changed();refreshArtwork();};layer->artworkChanged=[this]{refreshArtwork();};layer->setInlineBrowser(browser);layer->hide();
        button=new QPushButton(tr("Double Tap"),keyboard);button->setObjectName("openGateKeyboardDoubleTapSelector");button->setCheckable(true);
        button->setStyleSheet("QPushButton:checked { color: #8cc5ff; border: 1px solid #559cf0; background: #293d52; }");
        connect(button,&QPushButton::toggled,this,[this,editor](bool selected){
            if(!layer)return;
            layer->setVisible(selected);artwork->setVisible(selected);
            if(browser){browser->setVisible(selected);if(selected)browser->bind(editor);else browser->cancelChoosing();}
            if(selected){lastPreset=layer->selectedProfile();place();layer->raise();layer->refresh();artwork->measure();refreshArtwork();refresh.start();}
            else refresh.stop();
        });
        for(auto *candidate:editor->findChildren<QPushButton *>())if(candidate->text().trimmed()=="Save" && candidate->objectName()!="keyboardLayerSave" && !layer->isAncestorOf(candidate)) {
            connect(candidate,&QPushButton::clicked,this,[this]{if(layer && layer->dirty())layer->save();});break;
        }
        refresh.setInterval(250);connect(&refresh,&QTimer::timeout,this,[this]{if(layer && layer->isVisible() && lastPreset!=layer->selectedProfile()){lastPreset=layer->selectedProfile();layer->refresh();refreshArtwork();}});
        auto *selection=new KeyboardLayerSelection(this);selection->selected=[this](const QKeySequence &key){selectedKey=key;if(layer)layer->selectKey(key);refreshArtwork();};
        const auto connected=selection->bind(keyboard);
        keyboard->installEventFilter(this);info->installEventFilter(this);place();
        logEvent("keyboard.double-tap.layer",{{"native_key_selection_connected",connected},{"inline_commands",bool(browser)}});
    }
    void refreshArtwork() {
        if(artwork && artwork->isVisible() && layer)artwork->setLayer(layer->doubleTapAssignments(),selectedKey);
    }
    void place() {
        if(!keyboard || !info || !button || !layer)return;
        layer->setGeometry(info->rect());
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
