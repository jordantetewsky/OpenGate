// SPDX-License-Identifier: MIT
#pragma once
#include "keyboarddoubletapprofiles.h"
#include <QHBoxLayout>
#include <QSignalBlocker>
#include <QSlider>
#include <QSpinBox>
#include <functional>

namespace Unbound {
// One millisecond value with synchronized drag and numeric entry controls.
class KeyboardDelayControl : public QWidget {
public:
    explicit KeyboardDelayControl(const QString &name,QWidget *parent):QWidget(parent) {
        auto *layout=new QHBoxLayout(this);layout->setContentsMargins(0,0,0,0);
        slider=new QSlider(Qt::Horizontal,this);slider->setObjectName(name+"Slider");
        spin=new QSpinBox(this);spin->setObjectName(name);spin->setSuffix(tr(" ms"));
        slider->setRange(KeyboardDoubleTapProfiles::minIntervalMs,KeyboardDoubleTapProfiles::maxIntervalMs);
        spin->setRange(slider->minimum(),slider->maximum());slider->setSingleStep(1);spin->setSingleStep(1);
        layout->addWidget(slider,1);layout->addWidget(spin);
        connect(slider,&QSlider::valueChanged,this,[this](int value){const QSignalBlocker block(spin);spin->setValue(value);if(changed)changed(value);});
        connect(spin,QOverload<int>::of(&QSpinBox::valueChanged),this,[this](int value){const QSignalBlocker block(slider);slider->setValue(value);if(changed)changed(value);});
        setValue(KeyboardDoubleTapProfiles::defaultIntervalMs);
    }
    void setValue(int value){const QSignalBlocker a(slider),b(spin);slider->setValue(value);spin->setValue(value);}
    int value() const{return spin->value();}
    std::function<void(int)> changed;
private:
    QSlider *slider;
    QSpinBox *spin;
};
}
