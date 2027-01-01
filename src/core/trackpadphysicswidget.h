// SPDX-License-Identifier: MIT
#pragma once
#include "profileeditfooter.h"
#include "trackpadpreferences.h"
#include "trackpadprofilecontrols.h"
#include "trackpadmotionpreview.h"
#include <QMessageBox>
#include "trackpadgestureassignmentwidget.h"
#include "trackpaddragkey.h"
#include "diagnostics.h"
#include "../platform/trackpadnativejog.h"
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QToolButton>
#include <QSignalBlocker>
#include <QVBoxLayout>
#include <QWidget>
#include <memory>

namespace Unbound {
// Edits the shared persistent preferences and exposes explicit native jog tests.
// Hardware lifetime and gesture processing belong to the runtime.
class TrackpadPhysicsWidget : public QWidget {
public:
    void selectProfile(const QString &id){if(profileControls)profileControls->selectProfile(id);}
    explicit TrackpadPhysicsWidget(std::shared_ptr<TrackpadPreferences> preferences,QWidget *parent=nullptr,QWidget *editor=nullptr,NativeCommandCatalog::Loader loader=NativeCommandIdentity::snapshot)
        :QWidget(parent),preferences(std::move(preferences)),draft(std::make_shared<TrackpadProfileDraft>(this->preferences)) {
        auto *outer=new QVBoxLayout(this);outer->setContentsMargins(20,12,20,16);
        auto *layout=ProfileEditFooter::scrollBody(this,outer);layout->setContentsMargins(0,0,0,0);layout->setSpacing(8);
        auto *header=new QHBoxLayout;
        auto *enabled=new QCheckBox(tr("Enable Trackpad Physics in Resolve"),this);enabled->setObjectName("trackpadEnabled");header->addWidget(enabled);header->addStretch();
        auto *profiles=new TrackpadProfileControls(this->preferences,this);profileControls=profiles;header->addWidget(profiles);layout->addLayout(header);
        auto *flickEnabled=new QCheckBox(tr("Enable jog wheel flick"),this);flickEnabled->setObjectName("trackpadFlickEnabled");
        flickEnabled->setToolTip(tr("Let timeline jog coast after lifting your fingers. Adjust decay in Advanced Trackpad Physics Controls."));
        layout->addWidget(flickEnabled,0,Qt::AlignLeft);
        auto *overview=new QLabel(tr("Swipe or rotate to move backward and forward. Up and Down can be assigned independently."),this);
        overview->setWordWrap(true);layout->addWidget(overview);
#ifdef Q_OS_MAC
        auto *setup=new QToolButton(this);
        setup->setObjectName("trackpadSetupHelp");
        setup->setText(tr("Set up this Mac"));
        setup->setCheckable(true);
        setup->setAutoRaise(true);
        layout->addWidget(setup,0,Qt::AlignLeft);
        auto *guide=new QLabel(tr("To copy your mappings, use the profile menu’s Export Saved Preset on the other Mac and Import Preset here. Enable Trackpad Physics in Resolve on this Mac.\n\n"
            "Open Input Monitor and try the gesture over the timeline. If fingers appear but the action is missing, check the active preset, panel and modifiers. If macOS switches desktops or opens Mission Control, check the matching gesture in System Settings → Trackpad → More Gestures. OpenGate only handles input inside Resolve."),this);
        guide->setWordWrap(true);
        guide->hide();
        layout->addWidget(guide);
        connect(setup,&QToolButton::toggled,guide,&QWidget::setVisible);
#endif
        auto *settingsToggle=new QToolButton(this);settingsToggle->setObjectName("trackpadAdvancedToggle");
        settingsToggle->setText(tr("Advanced Trackpad Physics Controls"));settingsToggle->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        settingsToggle->setAutoRaise(true);settingsToggle->setArrowType(Qt::NoArrow);settingsToggle->setIconSize(QSize(12,12));settingsToggle->setCheckable(true);settingsToggle->setFixedHeight(24);
        layout->addWidget(settingsToggle,0,Qt::AlignLeft);
        auto *settingsScroll=new QScrollArea(this);settingsScroll->setObjectName("trackpadAdvancedControls");settingsScroll->setWidgetResizable(true);
        settingsScroll->setFrameShape(QFrame::NoFrame);settingsScroll->setMaximumHeight(250);settingsScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        auto *physicsSettings=new QWidget(settingsScroll);auto *form=new QFormLayout(physicsSettings);
        form->setContentsMargins(16,4,12,8);form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
        settingsScroll->setWidget(physicsSettings);layout->addWidget(settingsScroll);settingsScroll->hide();
        auto *preview=new TrackpadMotionPreview(this);
        auto *lower=new QWidget(this);auto *lowerLayout=new QHBoxLayout(lower);lowerLayout->setContentsMargins(0,0,0,0);
        auto *active=new QWidget(lower);auto *activeLayout=new QVBoxLayout(active);activeLayout->setContentsMargins(0,0,0,0);
        activeLayout->addWidget(new QLabel(tr("Active Gesture"),active));
        assignments=new TrackpadGestureAssignmentWidget(draft,editor,active);activeLayout->addWidget(assignments,1);
        layout->addWidget(assignments->gestureSelector());assignments->setMotionPreview(preview);
        lowerLayout->addWidget(active,2);
        commandBrowser=new NativeCommandBrowser(lower,std::move(loader),TrackpadGestureBindings::verticalDragCommands());
        lowerLayout->addWidget(commandBrowser,3);layout->addWidget(lower,1);
        auto *branchStyle=commandBrowser->findChild<QTreeView *>("openGateDeviceCommandCategories");
        const auto disclosure=[=](bool expanded){
            const qreal ratio=settingsToggle->devicePixelRatioF();QPixmap icon(QSize(12,12)*ratio);icon.setDevicePixelRatio(ratio);icon.fill(Qt::transparent);
            QPainter painter(&icon);QStyleOptionViewItem option;option.initFrom(branchStyle);option.rect=QRect(0,0,12,12);
            option.state=QStyle::State_Enabled|QStyle::State_Children;if(expanded)option.state|=QStyle::State_Open;
            branchStyle->style()->drawPrimitive(QStyle::PE_IndicatorBranch,&option,&painter,branchStyle);
            painter.end();settingsToggle->setIcon(QIcon(icon));settingsScroll->setVisible(expanded);
        };
        connect(settingsToggle,&QToolButton::toggled,this,disclosure);disclosure(false);
        assignments->setCommandBrowser(commandBrowser);profiles->canResetGesture=[this]{return assignments->hasSelectedGesture();};profiles->resetGestureRequested=[this]{assignments->resetSelectedGesture();};assignments->previewChanged=[preview](QString gesture,QString action,int fingers){preview->selectGesture(gesture,action,fingers);};assignments->reloadProfile();
        const auto settingRow=[&](const QString &name,QWidget *control,const QString &description){
            auto *row=new QWidget(physicsSettings);auto *fields=new QHBoxLayout(row);fields->setContentsMargins(0,0,0,0);
            control->setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Fixed);fields->addWidget(control);
            auto *help=new QLabel(description,row);help->setWordWrap(true);fields->addWidget(help,1);form->addRow(name,row);
        };
        auto *three=new QComboBox(this),*four=new QComboBox(this);
        three->setObjectName("trackpadThreeMode");four->setObjectName("trackpadFourMode");
        for(auto *mode:{three,four})mode->addItems({tr("Off"),tr("Swipes only"),tr("Rotations only"),tr("Separate swipes and rotations"),tr("Combined swipe & rotation")});
        settingRow(tr("Three fingers"),three,tr("Combined mode shares Left/Counterclockwise and Right/Clockwise. Separate mode keeps six independent assignments."));
        settingRow(tr("Four fingers"),four,tr("Choose independently for four-finger movements."));
        auto *dragKey=assignments->verticalKey();
        auto spin=[this](double minimum,double maximum,double step,int decimals) {
            auto *box=new QDoubleSpinBox(this);box->setRange(minimum,maximum);box->setSingleStep(step);box->setDecimals(decimals);return box;
        };
        auto *linear=spin(20,600,10,0),*circular=spin(2,100,1,0),*flick=spin(0,0.8,0.05,2);
        auto *precision=spin(10,100,5,0);precision->setSuffix(tr("%"));
        flick->setSuffix(tr(" s"));
        settingRow(tr("Flick decay"),flick,tr("Higher values let timeline jog coast longer after lift. Touch again to stop."));
        auto *clipMoveFollow=new QComboBox(physicsSettings);clipMoveFollow->setObjectName("trackpadClipMoveFollow");
        clipMoveFollow->addItems({tr("Smooth scroll"),tr("Page jump"),tr("Off")});
        settingRow(tr("Clip move view (all profiles)"),clipMoveFollow,tr("Applies to horizontal clip moves on Trackpad and Speed Editor. Page jump follows clips at the viewport edge. Smooth scroll uses Fixed Playhead during the move. Off keeps the view stationary."));
        settingRow(tr("Linear sensitivity"),linear,tr("Higher values move more frames or editing increments per swipe."));
        settingRow(tr("Circular sensitivity"),circular,tr("Higher values move more frames or editing increments per rotation."));
        settingRow(tr("Slow-motion sensitivity"),precision,tr("Lower values give finer control when moving slowly."));
        auto *haptic=new QCheckBox(tr("Haptic ticks for slow jog increments"),this);haptic->setObjectName("trackpadHapticFrames");
        form->addRow(haptic);
        auto *pinchZoom=new QCheckBox(tr("Pinch to zoom the Timeline"),this);pinchZoom->setObjectName("trackpadPinchZoom");
        form->addRow(pinchZoom);
        auto *invert=new QCheckBox(tr("Reverse jog direction"),this);
        form->addRow(invert);
        auto *speed=new QComboBox(physicsSettings);speed->setObjectName("trackpadPreviewSpeed");
        speed->addItem(tr("Slow"),0.25);speed->addItem(tr("Moderate"),0.75);speed->addItem(tr("Fast"),2.0);speed->setCurrentIndex(1);
        settingRow(tr("Preview animation speed"),speed,tr("Changes the local illustration only. Your actual gestures keep their configured sensitivity."));
        connect(speed,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[=]{preview->setPreviewSpeed(speed->currentData().toDouble());});

        auto *footer=new ProfileEditFooter(this);outer->addWidget(footer);
        auto *status=footer->status;
        auto *saveButton=footer->save;saveButton->setObjectName("trackpadSave");
        auto *closeButton=footer->close;closeButton->setObjectName("trackpadClose");
        const auto refreshDirty=[=] {footer->refresh(draft->dirty(),this->preferences && this->preferences->error().isEmpty(),this->preferences?this->preferences->activeName():QString());};
        const auto configurePreview=[preview](const TrackpadPreferences::Value &value){auto motion=value.motion;if(!value.flickEnabled)motion.flickHalfLife=0;preview->configure(motion);};
        const auto restore=[=] {
            if(!this->preferences)return;
            const auto value=draft->value;
            const QSignalBlocker a(enabled),b(three),c(four),d(linear),e(circular),f(flick),g(invert),h(precision),j(flickEnabled),k(pinchZoom),l(haptic),m(clipMoveFollow);
            dragKey->setKey(value.verticalDragKey);
            enabled->setChecked(value.enabled);three->setCurrentIndex(int(value.motion.three));four->setCurrentIndex(int(value.motion.four));
            linear->setValue(value.motion.linearSensitivity);circular->setValue(value.motion.circularSensitivity);
            clipMoveFollow->setCurrentIndex(int(value.clipMoveFollow));
            flick->setValue(value.motion.flickHalfLife);invert->setChecked(value.motion.invert);
            precision->setValue(value.motion.precisionGain*100);flickEnabled->setChecked(value.flickEnabled);pinchZoom->setChecked(value.pinchZoom);haptic->setChecked(value.hapticFrames);flick->setEnabled(value.flickEnabled);configurePreview(value);refreshDirty();
        };
        restore();
        dragKey->changed=[=](int key) {
            draft->value.verticalDragKey=key;
            draft->changed();
            assignments->reloadProfile();
            refreshDirty();
        };
        const auto edit=[=] {
            if(!this->preferences)return;
            auto &value=draft->value;
            value.enabled=enabled->isChecked();value.motion.three=TrackpadPhysics::Mode(three->currentIndex());
            value.motion.four=TrackpadPhysics::Mode(four->currentIndex());value.motion.linearSensitivity=linear->value();
            value.motion.circularSensitivity=circular->value();value.motion.flickHalfLife=flick->value();value.motion.invert=invert->isChecked();
            value.motion.precisionGain=precision->value()/100;
            draft->changed();flick->setEnabled(value.flickEnabled);configurePreview(value);
            status->setText(tr("Unsaved profile changes"));refreshDirty();
        };
        const auto globalEdit=[=]{
            auto value=draft->value;value.enabled=enabled->isChecked();value.flickEnabled=flickEnabled->isChecked();
            value.pinchZoom=pinchZoom->isChecked();value.hapticFrames=haptic->isChecked();value.clipMoveFollow=ClipMoveFollow(clipMoveFollow->currentIndex());
            const auto error=draft->setGlobal(value);restore();if(!error.isEmpty())status->setText(error);
        };
        for(auto *box:{enabled,haptic,flickEnabled,pinchZoom})connect(box,&QCheckBox::toggled,this,globalEdit);
        connect(clipMoveFollow,QOverload<int>::of(&QComboBox::currentIndexChanged),this,globalEdit);
        connect(invert,&QCheckBox::toggled,this,edit);
        connect(three,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[=]{edit();assignments->reloadProfile();});
        connect(four,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[=]{edit();assignments->reloadProfile();});
        for(auto *box:{linear,circular,flick,precision})connect(box,QOverload<double>::of(&QDoubleSpinBox::valueChanged),this,edit);
        const auto apply=[=] {
            const auto error=draft->save();refreshDirty();if(!error.isEmpty())status->setText(error);return error.isEmpty();
        };
        connect(saveButton,&QPushButton::clicked,this,[=]{apply();});
        const auto discard=[=]{draft->reload();restore();assignments->reloadProfile();return true;};
        const auto saveAs=[=]{
            bool ok=false;const auto name=QInputDialog::getText(this,tr("Save Trackpad profile as"),tr("Profile name"),QLineEdit::Normal,{},&ok);
            if(!ok)return false;
            const auto error=draft->saveAs(name);if(!error.isEmpty()){status->setText(error);return false;}
            profiles->refreshSaved();restore();assignments->reloadProfile();return true;
        };
        resolvePending=[=]{return footer->resolve(draft->dirty(),apply,saveAs,discard);};
        profiles->beforeChange=resolvePending;
        profiles->saveAsRequested=[=](const QString &name){return draft->saveAs(name);};
        profiles->discardRequested=[=]{discard();};
        connect(footer->discard,&QPushButton::clicked,this,[=]{discard();});
        connect(footer->saveAs,&QPushButton::clicked,this,[=]{saveAs();});
        connect(closeButton,&QPushButton::clicked,this,[=]{if(closeRequested)closeRequested();});
        assignments->changed=refreshDirty;
        if(!this->preferences || !this->preferences->error().isEmpty()) {
            enabled->setEnabled(false);three->setEnabled(false);four->setEnabled(false);
            linear->setEnabled(false);circular->setEnabled(false);flick->setEnabled(false);flickEnabled->setEnabled(false);pinchZoom->setEnabled(false);precision->setEnabled(false);invert->setEnabled(false);
            if(this->preferences)status->setText(this->preferences->error());
        }
        auto *diagnostics=new QWidget(physicsSettings);diagnostics->setObjectName("trackpadJogDiagnostics");auto *tests=new QHBoxLayout(diagnostics);tests->setContentsMargins(0,0,0,0);
        auto *check=new QPushButton(tr("Check availability"),diagnostics);
        auto *back=new QPushButton(tr("Jog backward 1 step"),diagnostics);
        auto *forward=new QPushButton(tr("Jog forward 1 step"),diagnostics);
        for(auto *button:{check,back,forward})tests->addWidget(button);tests->addStretch();
        form->addRow(tr("Test Timeline Jog"),diagnostics);
        auto *testHelp=new QLabel(tr("Check native jog support or send a single jog increment to Resolve’s timeline."),physicsSettings);testHelp->setWordWrap(true);form->addRow(testHelp);
        const auto test=[status](int delta){
            const auto result=trackpadNativeJogSend(delta);
            logEvent("trackpad.jog-test",{{"delta",delta},{"submitted",result.isEmpty()},{"status",result}});
            status->setText(result.isEmpty()?tr("Timeline jog submitted. Check the timeline playhead."):result);
        };
        connect(check,&QPushButton::clicked,this,[status]{status->setText(trackpadNativeJogReadiness());});
        connect(back,&QPushButton::clicked,this,[test]{test(-1);});
        connect(forward,&QPushButton::clicked,this,[test]{test(1);});
        profiles->profileChanged=[=](const QString &error){draft->reload();restore();assignments->reloadProfile();if(!error.isEmpty())status->setText(error);};
    }
    std::function<void()> closeRequested;
    std::function<bool()> resolvePending;
    void setNativeEditor(QWidget *value){if(assignments)assignments->setNativeEditor(value);}
    bool bindNativeCommands(){return assignments && assignments->bindNativeCommands();}
private:
    TrackpadProfileControls *profileControls=nullptr;
    std::shared_ptr<TrackpadPreferences> preferences;
    std::shared_ptr<TrackpadProfileDraft> draft;
    TrackpadGestureAssignmentWidget *assignments=nullptr;
    NativeCommandBrowser *commandBrowser=nullptr;
};
}
