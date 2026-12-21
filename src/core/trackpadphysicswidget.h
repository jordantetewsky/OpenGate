// SPDX-License-Identifier: MIT
#pragma once
#include "trackpadpreferences.h"
#include "trackpadprofilecontrols.h"
#include "trackpadmotionpreview.h"
#include <QMessageBox>
#include "trackpadgestureassignmentwidget.h"
#include "diagnostics.h"
#include "../platform/trackpadnativejog.h"
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
#include <QSplitter>
#include <QSignalBlocker>
#include <QVBoxLayout>
#include <QWidget>
#include <memory>

namespace Unbound {
// Edits the shared persistent preferences and exposes explicit native jog tests.
// Hardware lifetime and gesture processing belong to the runtime.
class TrackpadPhysicsWidget : public QWidget {
public:
    explicit TrackpadPhysicsWidget(std::shared_ptr<TrackpadPreferences> preferences,QWidget *parent=nullptr,QWidget *editor=nullptr,NativeCommandCatalog::Loader loader=NativeCommandIdentity::snapshot)
        :QWidget(parent),preferences(std::move(preferences)),draft(std::make_shared<TrackpadProfileDraft>(this->preferences)) {
        auto *layout=new QVBoxLayout(this);layout->setContentsMargins(20,12,20,16);
        auto *header=new QHBoxLayout;header->addWidget(new QLabel(tr("Trackpad Physics"),this));header->addStretch();
        auto *profiles=new TrackpadProfileControls(this->preferences,this);header->addWidget(profiles);layout->addLayout(header);
        auto *enabled=new QCheckBox(tr("Enable Trackpad Physics in Resolve"),this);enabled->setObjectName("trackpadEnabled");header->insertWidget(1,enabled);
        auto *splitter=new QSplitter(Qt::Vertical,this);splitter->setObjectName("openGateTrackpadDivider");
        splitter->setProperty("openGatePersistSplitter",true);splitter->setHandleWidth(7);splitter->setChildrenCollapsible(false);layout->addWidget(splitter,1);
        auto *upper=new QWidget(splitter);auto *left=new QVBoxLayout(upper);left->setContentsMargins(0,0,0,0);
        auto *previewControls=new QHBoxLayout;
        auto *physicsSettings=new QWidget(upper);auto *form=new QFormLayout(physicsSettings);
        auto *settingsToggle=new QPushButton(tr("Physics Settings"),upper);settingsToggle->setCheckable(true);left->addWidget(settingsToggle);left->addWidget(physicsSettings);physicsSettings->hide();
        connect(settingsToggle,&QPushButton::toggled,physicsSettings,&QWidget::setVisible);
        auto *preview=new TrackpadMotionPreview(upper);
        auto *lower=new QWidget(splitter);auto *lowerLayout=new QHBoxLayout(lower);lowerLayout->setContentsMargins(0,0,0,0);
        auto *active=new QWidget(lower);auto *activeLayout=new QVBoxLayout(active);activeLayout->setContentsMargins(0,0,0,0);
        activeLayout->addWidget(new QLabel(tr("Active Gesture"),active));
        assignments=new TrackpadGestureAssignmentWidget(draft,editor,active);activeLayout->addWidget(assignments,1);left->insertWidget(0,assignments->gestureSelector());assignments->setMotionPreview(preview);left->insertLayout(1,previewControls);
        lowerLayout->addWidget(active,2);commandBrowser=new NativeCommandBrowser(lower,std::move(loader));lowerLayout->addWidget(commandBrowser,3);
        assignments->setCommandBrowser(commandBrowser);profiles->canResetGesture=[this]{return assignments->hasSelectedGesture();};profiles->resetGestureRequested=[this]{assignments->resetSelectedGesture();};assignments->previewChanged=[preview](QString gesture,QString action,int fingers){preview->selectGesture(gesture,action,fingers);};assignments->reloadProfile();splitter->setStretchFactor(0,0);splitter->setStretchFactor(1,1);
        auto *speed=new QComboBox(this);speed->addItem(tr("Slow"),0.25);speed->addItem(tr("Moderate"),0.75);speed->addItem(tr("Fast"),2.0);
        speed->setCurrentIndex(1);previewControls->addStretch();previewControls->addWidget(speed);
        auto *play=new QPushButton(tr("Preview Selected Gesture"),this);previewControls->addWidget(play);
        connect(play,&QPushButton::clicked,this,[=]{preview->play(speed->currentData().toDouble());});
        auto *three=new QComboBox(this),*four=new QComboBox(this);
        three->setObjectName("trackpadThreeMode");four->setObjectName("trackpadFourMode");
        for(auto *mode:{three,four})mode->addItems({tr("Off"),tr("Directional only"),tr("Circular only"),tr("Directional + circular")});
        form->addRow(tr("Three fingers"),three);
        form->addRow(tr("Four fingers"),four);
        auto spin=[this](double minimum,double maximum,double step,int decimals) {
            auto *box=new QDoubleSpinBox(this);box->setRange(minimum,maximum);box->setSingleStep(step);box->setDecimals(decimals);return box;
        };
        auto *linear=spin(20,600,10,0),*circular=spin(2,100,1,0),*flick=spin(0,0.8,0.05,2);
        auto *flickEnabled=new QCheckBox(tr("Jog wheel inertia (flick)"),this);flickEnabled->setObjectName("trackpadFlickEnabled");
        auto *precision=spin(10,100,5,0);precision->setSuffix(tr("%"));
        flick->setSuffix(tr(" s"));
        form->addRow(tr("Linear sensitivity"),linear);
        form->addRow(tr("Circular sensitivity"),circular);
        form->addRow(tr("Slow-motion sensitivity"),precision);
        form->addRow(flickEnabled);
        form->addRow(tr("Flick decay"),flick);
        auto *flickHelp=new QLabel(tr("Like a physical jog wheel, jogging decelerates after lift. Touch the trackpad again to stop it."),physicsSettings);
        flickHelp->setWordWrap(true);form->addRow(flickHelp);
        auto *pinchZoom=new QCheckBox(tr("Pinch to zoom the Timeline"),this);pinchZoom->setObjectName("trackpadPinchZoom");
        form->addRow(pinchZoom);
        auto *invert=new QCheckBox(tr("Reverse jog direction"),this);
        form->addRow(invert);

        auto *status=new QLabel(this);
        status->setWordWrap(true);layout->addWidget(status);
        auto *saveButton=new QPushButton(tr("Save"),this);saveButton->setObjectName("trackpadSave");
        auto *closeButton=new QPushButton(tr("Cancel"),this);closeButton->setObjectName("trackpadClose");
        auto *buttons=new QHBoxLayout;buttons->addStretch();buttons->addWidget(closeButton);buttons->addWidget(saveButton);layout->addLayout(buttons);
        saveButton->setEnabled(false);
        const auto refreshDirty=[=] {saveButton->setEnabled(draft->dirty());};
        const auto configurePreview=[preview](const TrackpadPreferences::Value &value){auto motion=value.motion;if(!value.flickEnabled)motion.flickHalfLife=0;preview->configure(motion);};
        const auto restore=[=] {
            if(!this->preferences)return;
            const auto value=draft->value;
            const QSignalBlocker a(enabled),b(three),c(four),d(linear),e(circular),f(flick),g(invert),h(precision),j(flickEnabled),k(pinchZoom);
            enabled->setChecked(value.enabled);three->setCurrentIndex(int(value.motion.three));four->setCurrentIndex(int(value.motion.four));
            linear->setValue(value.motion.linearSensitivity);circular->setValue(value.motion.circularSensitivity);
            flick->setValue(value.motion.flickHalfLife);invert->setChecked(value.motion.invert);
            precision->setValue(value.motion.precisionGain*100);flickEnabled->setChecked(value.flickEnabled);pinchZoom->setChecked(value.pinchZoom);flick->setEnabled(value.flickEnabled);configurePreview(value);refreshDirty();
        };
        restore();
        const auto edit=[=] {
            if(!this->preferences)return;
            auto &value=draft->value;
            value.enabled=enabled->isChecked();value.motion.three=TrackpadPhysics::Mode(three->currentIndex());
            value.motion.four=TrackpadPhysics::Mode(four->currentIndex());value.motion.linearSensitivity=linear->value();
            value.motion.circularSensitivity=circular->value();value.motion.flickHalfLife=flick->value();value.motion.invert=invert->isChecked();
            value.motion.precisionGain=precision->value()/100;value.flickEnabled=flickEnabled->isChecked();value.pinchZoom=pinchZoom->isChecked();
            draft->changed();flick->setEnabled(value.flickEnabled);configurePreview(value);
            status->setText(tr("Unsaved profile changes"));refreshDirty();
        };
        connect(enabled,&QCheckBox::toggled,this,[=](bool value){
            const auto error=draft->setEnabled(value);if(!error.isEmpty()){status->setText(error);restore();}
        });
        connect(flickEnabled,&QCheckBox::toggled,this,edit);connect(pinchZoom,&QCheckBox::toggled,this,edit);connect(invert,&QCheckBox::toggled,this,edit);
        connect(three,QOverload<int>::of(&QComboBox::currentIndexChanged),this,edit);
        connect(four,QOverload<int>::of(&QComboBox::currentIndexChanged),this,edit);
        for(auto *box:{linear,circular,flick,precision})connect(box,QOverload<double>::of(&QDoubleSpinBox::valueChanged),this,edit);
        const auto apply=[=] {
            const auto error=draft->save();status->setText(error.isEmpty()?tr("Profile saved"):error);refreshDirty();return error.isEmpty();
        };
        connect(saveButton,&QPushButton::clicked,this,[=]{apply();});
        const auto resolveDraft=[=] {
            if(!draft->dirty())return true;
            const auto response=QMessageBox::question(this,tr("Trackpad profile"),tr("Save changes to this profile?"),QMessageBox::Save|QMessageBox::Discard|QMessageBox::Cancel);
            if(response==QMessageBox::Save)return apply();
            if(response==QMessageBox::Discard){draft->reload();restore();assignments->reloadProfile();return true;}
            return false;
        };
        profiles->beforeChange=resolveDraft;
        profiles->saveAsRequested=[=](const QString &name){return draft->saveAs(name);};
        profiles->discardRequested=[=]{draft->reload();restore();assignments->reloadProfile();status->setText(tr("Pending changes discarded"));};
        connect(closeButton,&QPushButton::clicked,this,[=]{draft->reload();restore();assignments->reloadProfile();if(closeRequested)closeRequested();});
        assignments->changed=refreshDirty;
        if(!this->preferences || !this->preferences->error().isEmpty()) {
            enabled->setEnabled(false);three->setEnabled(false);four->setEnabled(false);
            linear->setEnabled(false);circular->setEnabled(false);flick->setEnabled(false);flickEnabled->setEnabled(false);pinchZoom->setEnabled(false);precision->setEnabled(false);invert->setEnabled(false);
            if(this->preferences)status->setText(this->preferences->error());
        }
        auto *check=new QPushButton(tr("Check Native Jog"),this);
        auto *back=new QPushButton(tr("Test Jog Backward"),this);
        auto *forward=new QPushButton(tr("Test Jog Forward"),this);
        auto *diagnostics=new QToolButton(this);diagnostics->setText(tr("Diagnostics"));diagnostics->setPopupMode(QToolButton::InstantPopup);auto *menu=new QMenu(diagnostics);diagnostics->setMenu(menu);previewControls->addWidget(diagnostics);previewControls->addStretch();
        for(auto *button:{check,back,forward}){button->hide();auto *action=menu->addAction(button->text());connect(action,&QAction::triggered,button,&QPushButton::click);}
        const auto test=[status](int delta){
            const auto result=trackpadNativeJogSend(delta);
            logEvent("trackpad.jog-test",{{"delta",delta},{"submitted",result.isEmpty()},{"status",result}});
            status->setText(result.isEmpty()?tr("Timeline jog submitted. Check the timeline playhead."):result);
        };
        connect(check,&QPushButton::clicked,this,[status]{status->setText(trackpadNativeJogReadiness());});
        connect(back,&QPushButton::clicked,this,[test]{test(-1);});
        connect(forward,&QPushButton::clicked,this,[test]{test(1);});
        profiles->profileChanged=[=](const QString &error){draft->reload();restore();assignments->reloadProfile();status->setText(error.isEmpty()?tr("Trackpad profile active."):error);};
        left->addStretch();
    }
    std::function<void()> closeRequested;
    bool bindNativeCommands(){return assignments && assignments->bindNativeCommands();}
private:
    std::shared_ptr<TrackpadPreferences> preferences;
    std::shared_ptr<TrackpadProfileDraft> draft;
    TrackpadGestureAssignmentWidget *assignments=nullptr;
    NativeCommandBrowser *commandBrowser=nullptr;
};
}
