// SPDX-License-Identifier: MIT
#define OPENGATE_INPUT_CUSTOMIZATION_PREVIEW 1
#include "../../../src/core/inputcustomizationpanel.h"
#include "../../../src/core/trackpadgesturesession.h"
#include <QApplication>
#include <QTemporaryDir>
#include <cassert>
#include <cstdio>

int main(int argc,char **argv) {
    QApplication app(argc,argv);
    QTemporaryDir directory;
    assert(directory.isValid());
    const auto path=directory.filePath("TrackpadPhysics.json");
    auto settings=std::make_shared<Unbound::TrackpadPreferences>(path);
    auto profiles=std::make_shared<Unbound::SpeedEditorProfiles>(directory.filePath("SpeedEditorProfiles.json"));
    QWidget page;
    Unbound::InputCustomizationPanel panel([](QWidget *parent,QString &){return new QDialog(parent);},profiles,{},settings);
    QString error;
    auto *tabs=qobject_cast<QTabWidget *>(panel.ensure(&page,error));
    assert(tabs && tabs->count()==3 && tabs->tabText(2)=="Trackpad Physics");
    auto *trackpad=tabs->widget(2);
    auto *enabled=trackpad->findChild<QCheckBox *>("trackpadEnabled");
    assert(enabled && !enabled->isChecked());
    auto *advanced=trackpad->findChild<QToolButton *>("trackpadAdvancedToggle");
    auto *controls=trackpad->findChild<QScrollArea *>("trackpadAdvancedControls");
    assert(advanced && controls && controls->isHidden() && !advanced->isChecked() && advanced->iconSize()==QSize(12,12));
    const auto *speed=controls->findChild<QComboBox *>("trackpadPreviewSpeed");
    assert(speed && controls->findChild<QWidget *>("trackpadJogDiagnostics"));
    advanced->click();assert(!controls->isHidden() && advanced->isChecked());
    advanced->click();assert(controls->isHidden() && !advanced->isChecked() && advanced->iconSize()==QSize(12,12));
    for(auto *button:trackpad->findChildren<QPushButton *>())assert(button->text()!="Preview Selected Gesture");
    trackpad->resize(1600,900);trackpad->layout()->activate();trackpad->grab();
    auto *directionPad=trackpad->findChild<QWidget *>("trackpadDirectionPad");
    auto *preview=trackpad->findChild<QWidget *>("trackpadMotionPreview");
    auto *assignmentTable=trackpad->findChild<QTreeWidget *>("trackpadActiveGestureAssignments");
    assert(directionPad && preview && assignmentTable);
    assert(directionPad->width()<=1250 && directionPad->height()<340);
    assert(std::abs(preview->mapTo(directionPad,preview->rect().center()).x()-directionPad->rect().center().x())<10);
    assert(assignmentTable->mapTo(trackpad,QPoint()).y()-directionPad->mapTo(trackpad,QPoint(0,directionPad->height())).y()<130);
    auto *flick=trackpad->findChild<QCheckBox *>("trackpadFlickEnabled");assert(flick && flick->isChecked());
    assert(settings->value().motion.flickHalfLife==0.28);
    auto *pinch=trackpad->findChild<QCheckBox *>("trackpadPinchZoom");assert(pinch && pinch->isChecked());
    pinch->click();assert(settings->value().pinchZoom);
    flick->click();assert(settings->value().flickEnabled);
    auto *save=trackpad->findChild<QPushButton *>("trackpadSave");assert(save && save->isEnabled());
    enabled->click();
    assert(settings->value().enabled);
    auto *three=trackpad->findChild<QComboBox *>("trackpadThreeMode");
    auto *four=trackpad->findChild<QComboBox *>("trackpadFourMode");
    assert(three && four);
    three->setCurrentIndex(int(Unbound::TrackpadPhysics::Mode::Circular));
    four->setCurrentIndex(int(Unbound::TrackpadPhysics::Mode::Circular));
    assert(settings->value().motion.three!=Unbound::TrackpadPhysics::Mode::Circular);
    save->click();assert(!save->isEnabled());
    Unbound::TrackpadPreferences restored(path);
    assert(restored.value().enabled && !restored.value().flickEnabled && !restored.value().pinchZoom && restored.value().motion.three==Unbound::TrackpadPhysics::Mode::Circular &&
           restored.value().motion.four==Unbound::TrackpadPhysics::Mode::Circular);
    enabled->click();
    assert(!Unbound::TrackpadPreferences(path).value().enabled);
    using Bindings=Unbound::TrackpadGestureBindings;
    using Session=Unbound::TrackpadGestureSession;
    auto value=settings->value();
    Bindings::assign(value.bindings,3,"audio","up",{{"type","command"},{"id","gainUp"},{"label","Increase Gain"},{"repeat",true}});
    Bindings::assign(value.bindings,3,"audio","down",{{"type","command"},{"id","gainDown"},{"label","Decrease Gain"},{"repeat",false}});
    assert(settings->save(value).isEmpty());
    assert(Unbound::TrackpadPreferences(path).value().bindings==value.bindings);
    Session session;session.begin(value.bindings,3,"default");
    assert(session.resolve("right",1).kind==Session::Route::Jog);
    assert(session.resolve("up",1).kind==Session::Route::None);
    for(auto kind:{Session::Route::Roll,Session::Route::TrimIn,Session::Route::TrimOut}) {
        session.begin({},3,"edit:timeline:default","default",kind);
        assert(session.resolve("clockwise",1).kind==kind);
        assert(session.resolve("left",1).kind==kind);
        assert(session.resolve("up",1).kind==Session::Route::None);
        assert(session.usedCustom());
    }
    session.begin({},3,"edit:timeline:default","selected");
    assert(session.resolve("clockwise",1).kind==Session::Route::Jog);
    assert(!session.usedCustom());
    session.begin(value.bindings,3,"audio");
    assert(session.resolve("up",2).id=="gainUp");
    assert(session.resolve("up",2.04).kind==Session::Route::None);
    assert(session.resolve("up",2.12).id=="gainUp");
    assert(session.resolve("down",2.25).id=="gainDown");
    assert(session.resolve("down",2.4).kind==Session::Route::None);
    assert(session.usedCustom());
    auto *context=trackpad->findChild<QComboBox *>("trackpadAssignmentContext");
    assert(context && trackpad->findChild<QPushButton *>("trackpadAssignment_clockwise"));
    const auto colorScope=Bindings::contextKey("color","viewer","default");
    Bindings::assign(value.bindings,3,colorScope,"up",{{"type","command"},{"id","colorAction"},{"label","Color action"},{"repeat",false}});
    assert(Bindings::valid(value.bindings));
    assert(Bindings::commandIds(value.bindings).contains("colorAction"));
    assert(Bindings::hasPage(value.bindings,3,"color"));
    assert(!Bindings::hasPage(value.bindings,4,"color"));
    session.begin(value.bindings,3,colorScope);
    assert(session.resolve("up",3).id=="colorAction");
    assert(session.resolve("right",3.2).kind==Session::Route::None);
    session.begin(value.bindings,3,Bindings::contextKey("color","timeline","audio"));
    assert(session.resolve("up",4).kind==Session::Route::None);
    session.begin(value.bindings,3,Bindings::contextKey("edit","timeline","audio"));
    assert(session.resolve("up",5).id=="gainUp");
    assert(trackpad->findChild<QComboBox *>("trackpadAssignmentPage"));
    assert(trackpad->findChild<QComboBox *>("trackpadAssignmentPanel"));
    Bindings::assign(value.bindings,3,"audio","up",{{"type","audio-level"}});
    Bindings::assign(value.bindings,3,"audio","down",{{"type","audio-level"}});
    Bindings::assign(value.bindings,4,"audio","clockwise",{{"type","audio-level"}});
    Bindings::assign(value.bindings,4,"audio","counterclockwise",{{"type","audio-level"}});
    assert(Bindings::valid(value.bindings));
    session.begin(value.bindings,3,Bindings::contextKey("edit","timeline","audio"));
    assert(session.resolve("up",6).kind==Session::Route::AudioLevel);
    assert(session.resolve("down",6.01).kind==Session::Route::AudioLevel);
    assert(session.usedCustom());
    session.begin(value.bindings,3,"default");assert(session.resolve("up",7).kind==Session::Route::None);
    session.begin(value.bindings,4,"audio");assert(session.resolve("clockwise",8).kind==Session::Route::AudioLevel);
    assert(session.resolve("counterclockwise",8.1).kind==Session::Route::AudioLevel);
    Bindings::assign(value.bindings,3,"shift+selected","clockwise",{{"type","audio-level"}});
    Bindings::assign(value.bindings,3,"shift+selected","counterclockwise",{{"type","audio-level"}});
    assert(Bindings::valid(value.bindings));
    const auto shiftedAudio=Bindings::contextKey("edit","timeline",Bindings::combinedLayer("shift","audio"));
    session.begin(value.bindings,3,shiftedAudio,"audio");assert(session.resolve("clockwise",9).kind==Session::Route::AudioLevel);
    assert(session.resolve("counterclockwise",9.1).kind==Session::Route::AudioLevel);
    session.begin(value.bindings,3,"audio");assert(session.resolve("clockwise",10).kind==Session::Route::Jog);
    session.begin(value.bindings,3,"shift");assert(session.resolve("clockwise",11).kind==Session::Route::Jog);
    const auto original=settings->activeId();
    const auto originalBindings=settings->value().bindings;
    assert(settings->create("Editing",false).isEmpty());
    assert(settings->value().pinchZoom);
    const auto second=settings->activeId();assert(second!=original && settings->value().bindings.isEmpty());
    auto separate=settings->value();separate.motion.circularSensitivity=41;assert(settings->save(separate).isEmpty());
    assert(settings->select(original).isEmpty());assert(settings->value().bindings==originalBindings && !settings->value().pinchZoom);
    assert(settings->select(second).isEmpty() && settings->value().motion.circularSensitivity==41);
    assert(settings->rename("Editing two").isEmpty());
    assert(Unbound::TrackpadPreferences(path).activeId()==second);
    assert(settings->remove().isEmpty() && settings->activeId()==original);
    assert(settings->value().bindings==originalBindings);
    const auto exportPath=directory.filePath("Export.json");assert(settings->exportProfile(exportPath).isEmpty());
    Unbound::TrackpadPreferences imported(directory.filePath("ImportedSettings.json"));
    assert(imported.importProfile(exportPath).isEmpty());assert(imported.value().bindings==settings->value().bindings);
    std::puts("Trackpad preview profiles, context, command cadence and gesture persistence passed");
}
