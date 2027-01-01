// SPDX-License-Identifier: MIT
#include "../../../src/core/speededitorcustomization.h"
#include "../../../src/core/arrangementstore.h"
#include "../../core/input-customization/assignmentchecks.h"
#include "../../core/input-customization/dialogfixture.h"
#include "../../core/input-customization/modifierprofilechecks.h"
#include "../../core/input-customization/nativecommandschecks.h"
#include "../../core/input-customization/nativemodelchecks.h"
#include "../../core/input-customization/contextassignmentchecks.h"
#include <QApplication>
#include <QTemporaryDir>
#include <QProcess>
#include <cstdio>

int main(int argc,char **argv) {
    if(argc==4 && (QByteArray(argv[1])=="--verify-profile" || QByteArray(argv[1])=="--verify-saved-profile")) {
        QCoreApplication app(argc,argv);Unbound::SpeedEditorProfiles profiles(QString::fromLocal8Bit(argv[2]));
        const auto expected=QJsonDocument::fromJson(QByteArray::fromBase64(argv[3])).object();
        return profiles.error().isEmpty() && profiles.dirty()==(QByteArray(argv[1])=="--verify-profile") && profiles.current()==expected ? 0 : 1;
    }
    QApplication app(argc,argv);QTemporaryDir directory;int failures=0;
    const auto check=[&](bool good,const char *message){if(!good){++failures;std::fprintf(stderr,"FAIL: %s\n",message);}};
    OpenGateTest::DialogFixture dialogs([&](const QString &message){++failures;std::fprintf(stderr,"FAIL: unexpected test dialog: %s\n",qPrintable(message));});
    const auto bytes=[](const QString &path){QFile file(path);return file.open(QIODevice::ReadOnly)?file.readAll():QByteArray();};
    const auto path=directory.filePath("device.json"),exportPath=directory.filePath("export.json");
    using namespace Unbound;
    qputenv("UNBOUND_ARRANGEMENTS_FILE",directory.filePath("arrangements.json").toUtf8());
    ArrangementStore arrangements;QString workspaceId;
    check(arrangements.create("Workspace",{{"page","edit"}},workspaceId).isEmpty(),"existing workspace caller uses shared atomic write");
    const auto workspaceBytes=bytes(directory.filePath("arrangements.json"));
    auto owner=std::make_shared<SpeedEditorProfiles>(path);
    {
        const auto file=directory.filePath("chords.json");
        auto settings=std::make_shared<SpeedEditorProfiles>(file);
        check(settings->create("Chords").isEmpty(),"create chord preset");
        SpeedEditorCustomization view(settings);
        view.setAttribute(Qt::WA_DontShowOnScreen);
        view.resize(990,760);
        view.show();
        auto *toggle=view.findChild<QPushButton *>("openGateSpeedEditorChordsButton");
        auto *diagram=static_cast<SpeedEditorDiagram *>(view.findChild<QWidget *>("openGateSpeedEditorDiagram"));
        auto *browser=static_cast<NativeCommandBrowser *>(view.findChild<QWidget *>("openGateDeviceCommandBrowser"));
        auto *list=view.findChild<QListWidget *>("openGateSpeedEditorAssignedChords");
        toggle->click();
        app.processEvents();
        check(list->count()==1 && list->item(0)->text().contains("IN + OUT"),"native IN and OUT appear immediately");
        diagram->button("out")->click();
        diagram->button("in")->click();
        check(diagram->button("in")->isChecked() && diagram->button("out")->isChecked() &&
              browser->choosingCommand(),"both chord members selected and browser ready");
        check(browser->revealCommand(SpeedEditorDialCommands::cycleSpeed),"select a device command for the chord");
        auto *tree=view.findChild<QTreeView *>("openGateDeviceCommands");
        emit tree->clicked(tree->currentIndex());
        check(settings->dirty() && settings->current()["chords"].toObject()["in+out"].toObject()["command"]==
              SpeedEditorDialCommands::cycleSpeed,"assign a chord through the existing command browser");
        check(SpeedEditorProfiles(file).current()==settings->current(),"chord draft survives reopening");
        for(const auto size:{QSize(780,620),QSize(1100,760),QSize(1500,900)}) {
            view.resize(size);
            app.processEvents();
            auto *surface=view.findChild<QWidget *>("openGateSpeedEditorChords");
            const auto bounds=[&](QWidget *w){return QRect(w->mapTo(&view,{}),w->size());};
            check(!bounds(toggle).intersects(bounds(diagram)) && !bounds(diagram).intersects(bounds(surface)) &&
                  !bounds(browser).intersects(bounds(surface)),"chord controls, keycaps and browser have separate bounds");
            for(auto *key:diagram->findChildren<QAbstractButton *>())
                check(diagram->rect().contains(key->geometry()),"keycap fits the diagram");
        }
        toggle->click();
        check(diagram->selectedKey()=="roll" && diagram->button("roll")->isChecked(),"return to the original selected key");
        check(settings->save().isEmpty() && SpeedEditorProfiles(file).committedProfile()==settings->committedProfile(),
              "chord survives save and restart");
        check(settings->assignChord("in+out",{}).isEmpty() &&
              SpeedEditorChords::display(settings->current())["in+out"].toObject()["native"].toBool(),"restore native IN and OUT");
        check(settings->discard().isEmpty() && settings->current()==settings->committedProfile(),"discard restores chord");
    }
    check(owner->error().isEmpty() && owner->list().size()==1 && owner->activeId()=="native","Native is first on clean launch");
    check(!owner->save().isEmpty() && !owner->rename("Changed").isEmpty() && !owner->remove().isEmpty(),"Native protected below UI");
    check(!owner->create("native speed editor").isEmpty(),"Native name cannot be reused");
    check(owner->create("Timeline").isEmpty(),"create independent custom profile");const auto id=owner->activeId();
    const QJsonObject left{{"command","resolve.timeline.zoomOut"},{"target","timeline"},{"units","native-step"},{"increment",1.0}};
    const QJsonObject right{{"command","future.vendor.zoomIn"},{"target","timeline"},{"units","native-step"},{"increment",2.0}};
    check(owner->assign("roll","hold_left",left).isEmpty() && owner->assign("roll","hold_right",right).isEmpty(),"mixed gesture assignments retain explicit target and units");
    check(owner->dirty() && owner->saved(id)["controls"].toObject().isEmpty(),"draft never overwrites saved mappings");
    {
        SpeedEditorProfiles restarted(path);
        check(restarted.activeId()==id && restarted.dirty() && restarted.current()==owner->current(),"selection and unsaved draft survive owner restart");
        check(restarted.current()["controls"].toObject()["roll"].toObject()["gestures"].toObject()["hold_right"]==right,"unavailable identity survives restart verbatim");
    }
    QProcess restart;
    restart.start(QCoreApplication::applicationFilePath(),{"--verify-profile",path,
        QString::fromLatin1(QJsonDocument(owner->current()).toJson().toBase64())});
    check(restart.waitForFinished(10000) && restart.exitStatus()==QProcess::NormalExit && restart.exitCode()==0,
        "separate process restores selected profile, assignments and unsaved draft");
    check(owner->exportProfile(exportPath).isEmpty(),"export saved preset succeeds");
    check(QJsonDocument::fromJson(bytes(exportPath)).object()["profile"].toObject()["controls"].toObject().isEmpty(),"export does not implicitly save draft");
    check(owner->save().isEmpty() && !owner->dirty(),"Save commits draft");
    check(owner->create("Copy",true).isEmpty(),"duplicate current profile");const auto copy=owner->activeId();
    check(owner->current()["controls"]==owner->saved(id)["controls"],"duplicate preserves gestures and metadata");
    check(owner->assign("roll","hold_left",{}).isEmpty(),"reset just one gesture to Native");
    const auto gestures=owner->current()["controls"].toObject()["roll"].toObject()["gestures"].toObject();
    check(!gestures.contains("hold_left") && gestures["hold_right"]==right,"gesture reset retains other side");
    check(owner->assign("in","press",left).isEmpty() && owner->resetKey("roll").isEmpty(),"whole-key reset succeeds");
    check(owner->current()["controls"].toObject().contains("in") && !owner->current()["controls"].toObject().contains("roll"),"key reset preserves another key");
    check(owner->setBehavior("in","mode").isEmpty() && owner->assign("in","left",left).isEmpty(),"persistent mode directions use same assignment format");
    const auto mode=owner->current()["controls"].toObject()["in"].toObject();
    check(mode["behavior"]=="mode" && !mode["gestures"].toObject().contains("press"),"mode selector excludes independent button actions");
    check(!owner->assign("in","hold",left).isEmpty(),"mode rejects action gesture");
    check(owner->save().isEmpty() && owner->rename("Mode Copy").isEmpty() && owner->exportProfile(exportPath).isEmpty(),"rename/save/export mode profile");
    check(owner->select("native").isEmpty() && owner->select(copy).isEmpty(),"selection independent of workspace preset");
    check(owner->remove().isEmpty() && owner->activeId()=="native","deleting active custom profile returns to Native");
    check(owner->importProfile(exportPath).isEmpty() && owner->activeId()!=copy,"import creates new identity without replacing existing profiles");
    check(owner->current()["controls"].toObject()["in"]==mode,"import preserves mode definition");
    const auto before=bytes(path);check(!owner->importProfile(exportPath).isEmpty() && bytes(path)==before,"duplicate import names fail without replacing data");
    check(owner->assign("in","right",right).isEmpty(),"UI draft preparation");
    {
        SpeedEditorCustomization view(owner);view.setAttribute(Qt::WA_DontShowOnScreen);view.show();
        auto diagram=view.findChild<QWidget *>("openGateSpeedEditorDiagram");
        auto device=dynamic_cast<SpeedEditorDiagram *>(diagram);device->button("in")->click();
        auto behavior=view.findChild<QComboBox *>("openGateSpeedEditorBehaviorPreview");
        auto rows=OpenGateTest::assignmentRows(&view);
        check(behavior->currentIndex()==1 && rows->topLevelItemCount()==1 && rows->topLevelItem(0)->childCount()==2 && OpenGateTest::assignmentChoice(&view,"left")->count()==3,"production tab projects imported mode and unavailable command");
        OpenGateTest::assignmentChoice(&view,"right")->setCurrentIndex(0);
        check(!owner->current()["controls"].toObject()["in"].toObject()["gestures"].toObject().contains("right"),"UI Native choice resets only selected direction through shared owner");
        OpenGateTest::assignmentChoice(&view,"left")->setCurrentIndex(0);
        view.hide();view.show();check(owner->dirty(),"hide/recall preserves unsaved draft");
        for(auto button:view.findChildren<QPushButton *>())if(button->text()=="Update Current Profile")button->click();
        check(!owner->dirty(),"real Save control commits profile draft");
    }
    check(bytes(directory.filePath("arrangements.json"))==workspaceBytes,"device operations never change workspace store");
    ArrangementStore reloaded;check(reloaded.find(workspaceId)["name"]=="Workspace","workspace format remains readable after extraction");
    {
        SpeedEditorProfiles stale(path);check(owner->rename("Changed externally").isEmpty(),"current writer commits");
        const auto latest=bytes(path);check(!stale.create("Stale overwrite").isEmpty() && bytes(path)==latest,"stale owner cannot overwrite another writer");
    }
    {
        const auto failingPath=directory.filePath("write-failure/device.json");SpeedEditorProfiles failing(failingPath);
        check(failing.create("Before failure").isEmpty(),"write failure fixture setup");
        const auto beforeFailure=bytes(failingPath);QDir().mkdir(failingPath+".previous");
        check(!failing.rename("Must not commit").isEmpty() && bytes(failingPath)==beforeFailure &&
            failing.current()["name"]=="Before failure","failed backup leaves disk and memory transaction unchanged");
    }
    const auto valid=bytes(path);const auto previous=bytes(path+".previous");
    check(!previous.isEmpty() && previous!=valid,"recoverable exact prior version is retained");
    check(AtomicJsonFile::replace(path,"{ corrupt"),"inject malformed profile fixture");
    SpeedEditorProfiles invalid(path);
    check(!invalid.error().isEmpty() && !invalid.create("Overwrite").isEmpty() && bytes(path)=="{ corrupt","invalid profile file is preserved and writes fail closed");
    check(invalid.recoverPrevious().isEmpty() && bytes(path)==previous,"explicit previous-file recovery restores exact valid bytes");
    check(!QDir(directory.path()).entryList({"device.json.rejected-*"},QDir::Files).isEmpty(),"recovery preserves corrupt original separately");
    check(AtomicJsonFile::replace(path,QByteArray(4*1024*1024+1,'x')), "oversized recovery fixture");
    SpeedEditorProfiles oversized(path);
    check(!oversized.error().isEmpty() && oversized.recoverPrevious().isEmpty() && bytes(path)==previous,
        "oversized invalid file can be archived and recovered without parsing");
    auto future=QJsonDocument::fromJson(valid).object();future["version"]=99;AtomicJsonFile::write(path,future);
    SpeedEditorProfiles unsupported(path);check(!unsupported.error().isEmpty() && !unsupported.save().isEmpty(),"unknown versions cannot be overwritten");
    auto bad=QJsonDocument::fromJson(bytes(exportPath)).object();auto profile=bad["profile"].toObject();profile["id"]="native";bad["profile"]=profile;
    AtomicJsonFile::write(exportPath,bad);
    check(!invalid.importProfile(exportPath).isEmpty(),"import cannot replace Native identity");
    check(!SpeedEditorProfile::validateAssignment({{"command","x"},{"increment",-1}}).isEmpty(),"invalid increments rejected");
    check(!SpeedEditorProfile::validateControls({{"unknown",QJsonObject{{"behavior","actions"},{"gestures",QJsonObject{}}}}}).isEmpty(),"unknown controls rejected");
    OpenGateTest::speedEditorAssignmentChecks(directory.filePath("assignments.json"),directory.filePath("assignments-export.json"),dialogs,check);
    OpenGateTest::contextAssignmentChecks(directory.path(),check);
    OpenGateTest::modifierProfileChecks(directory.path(),check);
    OpenGateTest::speedEditorNativeCommandChecks(check);
    OpenGateTest::speedEditorNativeModelChecks(check);
    std::printf("speed editor profile failures=%d\n",failures);return failures?1:0;
}
