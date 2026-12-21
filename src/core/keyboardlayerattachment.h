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
        if((object==keyboard || object==info || object==commandsHost || object==nativeSave) && (event->type()==QEvent::Resize || event->type()==QEvent::LayoutRequest || event->type()==QEvent::Show)){place();if(object==keyboard && event->type()==QEvent::Resize && artwork && artwork->isVisible())QTimer::singleShot(0,artwork,[this]{if(artwork)artwork->measure();});}
        if(object==keyboard && event->type()==QEvent::Hide)refresh.stop();
        if(object==keyboard && event->type()==QEvent::Show && button && button->isChecked())refresh.start();
        return false;
    }
private:
    QPointer<QWidget> keyboard,info,commandsHost;
    QPointer<NativeCommandBrowser> browser;
    QPointer<QPushButton> button,nativeSave,footerSave;
    QPointer<QLineEdit> nativeSearch;
    QSizePolicy nativeCommandPolicy;
    bool semanticSearch=false;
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
                auto name=preset->text().trimmed();if(name.endsWith('*'))name.chop(1);if(!name.isEmpty() && name!="Presets")return name.trimmed();
            }
            return profile?profile():QString();
        };
        for(auto *candidate:editor->findChildren<QWidget *>())if(candidate->inherits("UiActionsEditorCommandsWidgetImp")) {
            if(commandsHost){commandsHost=nullptr;break;}commandsHost=candidate;
        }
        if(commandsHost) {
            browser=new NativeCommandBrowser(commandsHost->parentWidget());browser->setPalette(commandsHost->palette());browser->hide();nativeCommandPolicy=commandsHost->sizePolicy();
            nativeSearch=commandsHost->findChild<QLineEdit *>();
            commandsHost->installEventFilter(this);
        }
        artwork=new KeyboardLayerArtwork(keyboard);
        layer=new KeyboardGestureLayerWidget(editor,doubles,holds,currentProfile,info);layer->changed=[this,changed]{if(changed)changed();refreshArtwork();};layer->artworkChanged=[this]{refreshArtwork();syncSave();};layer->setInlineBrowser(browser);layer->hide();
        button=new QPushButton(tr("Double Tap"),keyboard);button->setObjectName("openGateKeyboardDoubleTapSelector");button->setCheckable(true);
        button->setStyleSheet("QPushButton:checked { color: #8cc5ff; border: 1px solid #559cf0; background: #293d52; border-radius: 10px; }");
        connect(button,&QPushButton::toggled,this,[this,editor](bool selected){
            if(!layer)return;
            layer->setVisible(selected);artwork->setVisible(selected);
            semanticSearch=false;showBrowser(selected,editor);
            if(selected){layer->setInlineBrowser(browser);if(browser)browser->choiceCanceled={};}
            if(selected){lastPreset=layer->selectedProfile();place();layer->raise();layer->refresh();artwork->measure();refreshArtwork();refresh.start();}
            else refresh.stop();syncSave();
        });
        for(auto *candidate:editor->findChildren<QPushButton *>())if(candidate->text().trimmed()=="Save" && candidate->objectName()!="keyboardLayerSave" && !layer->isAncestorOf(candidate)) {
            nativeSave=candidate;footerSave=new QPushButton(candidate->text(),candidate->parentWidget());
            footerSave->setObjectName("openGateKeyboardFooterSave");footerSave->setFont(candidate->font());footerSave->hide();layer->useExternalSave();
            candidate->installEventFilter(this);
            connect(footerSave,&QPushButton::clicked,this,[this]{if(layer && layer->save()){syncSave();if(nativeSave && nativeSave->isEnabled())nativeSave->click();}});
            connect(candidate,&QPushButton::clicked,this,[this]{if(layer && layer->dirty())layer->save();});break;
        }
        if(nativeSearch && browser)connect(nativeSearch,&QLineEdit::textChanged,this,[this,editor](const QString &query){
            if(button->isChecked() || semanticSearch || query.trimmed().size()<2)return;
            bool recovered=QString("speed editor").contains(query.trimmed(),Qt::CaseInsensitive);
            for(const auto &entry:SpeedEditorNativeCommands::entries())if(entry.name.contains(query.trimmed(),Qt::CaseInsensitive))recovered=true;
            if(!recovered)return;
            semanticSearch=true;showBrowser(true,editor);browser->searchFor(query);
            browser->chooseFor(selectedKey.toString(QKeySequence::NativeText),false);
            browser->assignRequested=[this]{
                const auto id=browser->selectedCommand();
                if(SpeedEditorNativeCommands::find(id)){
                    if(!selectedKey.isEmpty() && layer->assignOperationFromCatalog(id))button->setChecked(true);
                    else browser->showNotice(tr("Select a key and a supported held operation. Jog and dial modes require a motion input."));
                } else {
                    const auto source=browser->nativeIndex(id);showBrowser(false,nullptr);
                    if(nativeSearch)nativeSearch->clear();semanticSearch=false;
                    revealNativeCommand(source);
                }
            };
            browser->choiceCanceled=[this]{showBrowser(false,nullptr);semanticSearch=false;if(nativeSearch)nativeSearch->setFocus();};
        });
        refresh.setInterval(250);connect(&refresh,&QTimer::timeout,this,[this]{if(layer && layer->isVisible() && lastPreset!=layer->selectedProfile()){lastPreset=layer->selectedProfile();layer->refresh();refreshArtwork();}});
        auto *selection=new KeyboardLayerSelection(this);selection->selected=[this](const QKeySequence &key){selectedKey=key;if(layer)layer->selectKey(key);refreshArtwork();};
        const auto connected=selection->bind(keyboard);
        keyboard->installEventFilter(this);info->installEventFilter(this);place();
        logEvent("keyboard.double-tap.layer",{{"native_key_selection_connected",connected},{"inline_commands",bool(browser)}});
    }
    void revealNativeCommand(const QModelIndex &source){
        if(!commandsHost || !source.isValid())return;
        for(auto *view:commandsHost->findChildren<QTreeView *>()){
            QList<QAbstractProxyModel *> proxies;auto *model=view->model();
            while(auto *proxy=qobject_cast<QAbstractProxyModel *>(model)){proxies.prepend(proxy);model=proxy->sourceModel();}
            if(model!=source.model() || view->model()->columnCount()<2)continue;
            auto index=source;for(auto *proxy:proxies)index=proxy->mapFromSource(index);
            if(!index.isValid())continue;
            for(auto parent=index.parent();parent.isValid();parent=parent.parent())view->expand(parent);
            view->setCurrentIndex(index);view->scrollTo(index);view->setFocus();return;
        }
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
