// SPDX-License-Identifier: MIT
#pragma once
#include <QCheckBox>
#include <QHBoxLayout>
#include <QJsonObject>
#include <QSpinBox>
#include <functional>

namespace Unbound {
// Edits a Hold assignment's repeat setting; the profile remains the sole owner.
class SpeedEditorHoldRepeatControl : public QWidget {
public:
    explicit SpeedEditorHoldRepeatControl(QWidget *parent):QWidget(parent) {
        auto layout=new QHBoxLayout(this);layout->setContentsMargins(0,0,0,0);layout->setSpacing(8);
        enabled=new QCheckBox("Repeat while held",this);enabled->setObjectName("openGateHoldRepeatEnabled");
        rate=new QSpinBox(this);rate->setObjectName("openGateHoldRepeatRate");rate->setRange(1,60);rate->setValue(10);rate->setSuffix(" / sec");
        rate->setAccessibleName("Hold actions per second");
        setToolTip("Starts after the native Hold gesture. Stops on release, wheel use, modifier or context changes.");
        layout->addWidget(enabled);layout->addWidget(rate);layout->addStretch(1);
        connect(enabled,&QCheckBox::toggled,this,[this]{changed();});
        connect(rate,qOverload<int>(&QSpinBox::valueChanged),this,[this]{changed();});
    }
    void present(QJsonObject assignment,bool writable) {
        updating=true;binding=std::move(assignment);
        enabled->setChecked(binding.contains("repeat_per_second"));
        rate->setValue(binding.value("repeat_per_second").toInt(10));
        enabled->setEnabled(writable && !binding.value("command").toString().isEmpty());
        rate->setEnabled(enabled->isEnabled() && enabled->isChecked());updating=false;
    }
    std::function<void(QJsonObject)> editRequested;
private:
    QCheckBox *enabled;QSpinBox *rate;bool updating=false;QJsonObject binding;
    void changed() {
        if(updating || !enabled->isEnabled())return;
        rate->setEnabled(enabled->isChecked());
        auto value=binding;
        if(enabled->isChecked())value.insert("repeat_per_second",rate->value());else value.remove("repeat_per_second");
        if(editRequested)editRequested(value);
    }
};
}
