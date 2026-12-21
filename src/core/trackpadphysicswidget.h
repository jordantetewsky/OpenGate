// SPDX-License-Identifier: MIT
#pragma once
#include "trackpadpreferences.h"
#include "trackpadprofilecontrols.h"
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
        :QWidget(parent),preferences(std::move(preferences)) {
        auto *layout=new QVBoxLayout(this);
        auto *profiles=new TrackpadProfileControls(this->preferences,this);layout->addWidget(profiles);
        auto *enabled=new QCheckBox(tr("Enable Trackpad Physics in Resolve"),this);enabled->setObjectName("trackpadEnabled");
        layout->addWidget(enabled);
        auto *form=new QFormLayout;
        layout->addLayout(form);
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
        auto *status=new QLabel(tr("Native jog delivery has not been live-tested."),this);
        status->setWordWrap(true);layout->addWidget(status);
        const auto restore=[=] {
            if(!this->preferences)return;
            const auto value=this->preferences->value();
            const QSignalBlocker a(enabled),b(three),c(four),d(linear),e(circular),f(flick),g(invert),h(precision),j(flickEnabled);
            enabled->setChecked(value.enabled);three->setCurrentIndex(int(value.motion.three));four->setCurrentIndex(int(value.motion.four));
            linear->setValue(value.motion.linearSensitivity);circular->setValue(value.motion.circularSensitivity);
            flick->setValue(value.motion.flickHalfLife);invert->setChecked(value.motion.invert);
            precision->setValue(value.motion.precisionGain*100);flickEnabled->setChecked(value.flickEnabled);flick->setEnabled(value.flickEnabled);
        };
        restore();
        const auto save=[=] {
            if(!this->preferences)return;
            auto value=this->preferences->value();
            value.enabled=enabled->isChecked();value.motion.three=TrackpadPhysics::Mode(three->currentIndex());
            value.motion.four=TrackpadPhysics::Mode(four->currentIndex());value.motion.linearSensitivity=linear->value();
            value.motion.circularSensitivity=circular->value();value.motion.flickHalfLife=flick->value();value.motion.invert=invert->isChecked();
            value.motion.precisionGain=precision->value()/100;value.flickEnabled=flickEnabled->isChecked();
            const auto error=this->preferences->save(value);
            if(!error.isEmpty()){status->setText(error);restore();}
            else flick->setEnabled(value.flickEnabled);
        };
        connect(enabled,&QCheckBox::toggled,this,save);connect(flickEnabled,&QCheckBox::toggled,this,save);connect(invert,&QCheckBox::toggled,this,save);
        connect(three,QOverload<int>::of(&QComboBox::currentIndexChanged),this,save);
        connect(four,QOverload<int>::of(&QComboBox::currentIndexChanged),this,save);
        for(auto *box:{linear,circular,flick,precision})connect(box,&QDoubleSpinBox::editingFinished,this,save);
        if(!this->preferences || !this->preferences->error().isEmpty()) {
            enabled->setEnabled(false);three->setEnabled(false);four->setEnabled(false);
            linear->setEnabled(false);circular->setEnabled(false);flick->setEnabled(false);flickEnabled->setEnabled(false);precision->setEnabled(false);invert->setEnabled(false);
            if(this->preferences)status->setText(this->preferences->error());
        }
        auto *check=new QPushButton(tr("Check Native Jog"),this);
        auto *back=new QPushButton(tr("Test Jog Backward"),this);
        auto *forward=new QPushButton(tr("Test Jog Forward"),this);
        layout->addWidget(check);layout->addWidget(back);layout->addWidget(forward);
        const auto test=[status](int delta){
            const auto result=trackpadNativeJogSend(delta);
            logEvent("trackpad.jog-test",{{"delta",delta},{"submitted",result.isEmpty()},{"status",result}});
            status->setText(result.isEmpty()?tr("Native jog submitted. Check the timeline playhead."):result);
        };
        connect(check,&QPushButton::clicked,this,[status]{status->setText(trackpadNativeJogReadiness());});
        connect(back,&QPushButton::clicked,this,[test]{test(-1);});
        connect(forward,&QPushButton::clicked,this,[test]{test(1);});
        auto *assignments=new TrackpadGestureAssignmentWidget(this->preferences,editor,this);layout->addWidget(assignments);
        profiles->profileChanged=[=](const QString &error){restore();assignments->reloadProfile();status->setText(error.isEmpty()?tr("Trackpad profile active."):error);};
        layout->addStretch();
    }
private:
    std::shared_ptr<TrackpadPreferences> preferences;
};
}
