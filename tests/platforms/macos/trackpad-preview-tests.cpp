// SPDX-License-Identifier: MIT
#define OPENGATE_INPUT_CUSTOMIZATION_PREVIEW 1
#include "../../../src/core/inputcustomizationpanel.h"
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
    auto *enabled=trackpad->findChild<QCheckBox *>();
    assert(enabled && !enabled->isChecked());
    enabled->click();
    assert(settings->value().enabled);
    auto combos=trackpad->findChildren<QComboBox *>();
    assert(combos.size()==2);
    combos[0]->setCurrentIndex(int(Unbound::TrackpadPhysics::Mode::Circular));
    combos[1]->setCurrentIndex(int(Unbound::TrackpadPhysics::Mode::Circular));
    Unbound::TrackpadPreferences restored(path);
    assert(restored.value().enabled && restored.value().motion.three==Unbound::TrackpadPhysics::Mode::Circular &&
           restored.value().motion.four==Unbound::TrackpadPhysics::Mode::Circular);
    enabled->click();
    assert(!Unbound::TrackpadPreferences(path).value().enabled);
    std::puts("Trackpad preview tab, enablement and gesture persistence passed");
}
