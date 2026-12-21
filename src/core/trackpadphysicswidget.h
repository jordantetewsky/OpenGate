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
#include <QSignalBlocker>
#include <QVBoxLayout>
#include <QWidget>
#include <memory>

namespace Unbound {
// Edits the shared persistent preferences and exposes explicit native jog tests.
// Hardware lifetime and gesture processing belong to the runtime.
class TrackpadPhysicsWidget : public QWidget {
public:
    explicit TrackpadPhysicsWidget(std::shared_ptr<TrackpadPreferences> preferences,QWidget *parent=nullptr,QWidget *editor=nullptr)
        :QWidget(parent),preferences(std::move(preferences)),draft(std::make_shared<TrackpadProfileDraft>(this->preferences)) {
        auto *layout=new QVBoxLayout(this);
        auto *profiles=new TrackpadProfileControls(this->preferences,this);layout->addWidget(profiles);
        auto *enabled=new QCheckBox(tr("Enable Trackpad Physics in Resolve"),this);enabled->setObjectName("trackpadEnabled");
        layout->addWidget(enabled);
        auto *body=new QHBoxLayout;layout->addLayout(body,1);
        auto *left=new QVBoxLayout;body->addLayout(left,3);
        auto *right=new QVBoxLayout;body->addLayout(right,2);
        auto *assignments=new TrackpadGestureAssignmentWidget(draft,editor,this);left->addWidget(assignments);
        auto *form=new QFormLayout;left->addLayout(form);
        auto *preview=new TrackpadMotionPreview(this);right->addWidget(preview,1);
        auto *speed=new QComboBox(this);speed->addItem(tr("Slow"),0.25);speed->addItem(tr("Moderate"),0.75);speed->addItem(tr("Fast"),2.0);
        speed->setCurrentIndex(1);right->addWidget(speed);
        auto *play=new QPushButton(tr("Preview Jog Motion"),this);right->addWidget(play);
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
        auto *flickEnabled=new QCheckBox(tr("Continue jogging after lift"),this);flickEnabled->setObjectName("trackpadFlickEnabled");
        auto *precision=spin(10,100,5,0);precision->setSuffix(tr("%"));
        flick->setSuffix(tr(" s"));
        form->addRow(tr("Linear sensitivity"),linear);
        form->addRow(tr("Circular sensitivity"),circular);
        form->addRow(tr("Slow-motion sensitivity"),precision);
        form->addRow(flickEnabled);
        form->addRow(tr("Flick decay"),flick);
        auto *invert=new QCheckBox(tr("Reverse jog direction"),this);
        form->addRow(invert);
        auto *direction=new QLabel(tr("Clockwise jogs forward. Counterclockwise jogs backward."),this);
        direction->setWordWrap(true);layout->addWidget(direction);
        auto *status=new QLabel(this);
        status->setWordWrap(true);layout->addWidget(status);
        auto *saveButton=new QPushButton(tr("Save"),this);saveButton->setObjectName("trackpadSave");
        auto *closeButton=new QPushButton(tr("Close"),this);closeButton->setObjectName("trackpadClose");
        auto *buttons=new QHBoxLayout;buttons->addStretch();buttons->addWidget(closeButton);buttons->addWidget(saveButton);layout->addLayout(buttons);
        saveButton->setEnabled(false);
        const auto refreshDirty=[=] {saveButton->setEnabled(draft->dirty());};
        const auto restore=[=] {
            if(!this->preferences)return;
            const auto value=draft->value;
            const QSignalBlocker a(enabled),b(three),c(four),d(linear),e(circular),f(flick),g(invert),h(precision),j(flickEnabled);
            enabled->setChecked(value.enabled);three->setCurrentIndex(int(value.motion.three));four->setCurrentIndex(int(value.motion.four));
            linear->setValue(value.motion.linearSensitivity);circular->setValue(value.motion.circularSensitivity);
            flick->setValue(value.motion.flickHalfLife);invert->setChecked(value.motion.invert);
            precision->setValue(value.motion.precisionGain*100);flickEnabled->setChecked(value.flickEnabled);flick->setEnabled(value.flickEnabled);preview->configure(value.motion);refreshDirty();
        };
        restore();
        const auto edit=[=] {
            if(!this->preferences)return;
            auto &value=draft->value;
            value.enabled=enabled->isChecked();value.motion.three=TrackpadPhysics::Mode(three->currentIndex());
            value.motion.four=TrackpadPhysics::Mode(four->currentIndex());value.motion.linearSensitivity=linear->value();
            value.motion.circularSensitivity=circular->value();value.motion.flickHalfLife=flick->value();value.motion.invert=invert->isChecked();
            value.motion.precisionGain=precision->value()/100;value.flickEnabled=flickEnabled->isChecked();
            draft->changed();flick->setEnabled(value.flickEnabled);preview->configure(value.motion);
            status->setText(tr("Unsaved profile changes"));refreshDirty();
        };
        connect(enabled,&QCheckBox::toggled,this,[=](bool value){
            const auto error=draft->setEnabled(value);if(!error.isEmpty()){status->setText(error);restore();}
        });
        connect(flickEnabled,&QCheckBox::toggled,this,edit);connect(invert,&QCheckBox::toggled,this,edit);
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
        connect(closeButton,&QPushButton::clicked,this,[=]{if(resolveDraft() && closeRequested)closeRequested();});
        assignments->changed=refreshDirty;
        if(!this->preferences || !this->preferences->error().isEmpty()) {
            enabled->setEnabled(false);three->setEnabled(false);four->setEnabled(false);
            linear->setEnabled(false);circular->setEnabled(false);flick->setEnabled(false);flickEnabled->setEnabled(false);precision->setEnabled(false);invert->setEnabled(false);
            if(this->preferences)status->setText(this->preferences->error());
        }
        auto *check=new QPushButton(tr("Check Native Jog"),this);
        auto *back=new QPushButton(tr("Test Jog Backward"),this);
        auto *forward=new QPushButton(tr("Test Jog Forward"),this);
        auto *tests=new QHBoxLayout;tests->addWidget(check);tests->addWidget(back);tests->addWidget(forward);right->addLayout(tests);
        const auto test=[status](int delta){
            const auto result=trackpadNativeJogSend(delta);
            logEvent("trackpad.jog-test",{{"delta",delta},{"submitted",result.isEmpty()},{"status",result}});
            status->setText(result.isEmpty()?tr("Native jog submitted. Check the timeline playhead."):result);
        };
        connect(check,&QPushButton::clicked,this,[status]{status->setText(trackpadNativeJogReadiness());});
        connect(back,&QPushButton::clicked,this,[test]{test(-1);});
        connect(forward,&QPushButton::clicked,this,[test]{test(1);});
        profiles->profileChanged=[=](const QString &error){draft->reload();restore();assignments->reloadProfile();status->setText(error.isEmpty()?tr("Trackpad profile active."):error);};
        left->addStretch();
    }
    std::function<void()> closeRequested;
private:
    std::shared_ptr<TrackpadPreferences> preferences;
    std::shared_ptr<TrackpadProfileDraft> draft;
};
}
