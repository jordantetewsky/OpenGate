// SPDX-License-Identifier: MIT
#pragma once
// Reuses the assembled Native entry fixture, production Save/Restore actions,
// real panel sessions and retained NativeWorkspaceBinding.
class PresetWindowObserver : public QObject {
public:
    int temporaryShows=0;
    bool eventFilter(QObject *object,QEvent *event) override {
        auto widget=qobject_cast<QWidget *>(object);
        if(event->type()==QEvent::Show && widget && widget->isWindow() &&
           dynamic_cast<Unbound::WorkspaceFloatingHost *>(widget))++temporaryShows;
        return false;
    }
};
template<class Check>
void checkRetainedPresets(PanelControls &controls,QWidget *source,Check check) {
    using namespace Unbound;
    auto binding=component<NativeWorkspaceBinding>(&controls);
    auto menu=component<WorkspaceArrangements>(&controls);
    auto restoration=component<WorkspaceRestoration>(&controls);
    auto selection=controls.findChild<QComboBox *>("arrangements");
    check(binding && menu && restoration && selection,"preset fixture reaches assembled workspace owners");
    if(!binding || !menu || !restoration || !selection)return;
    auto save=[&](const QString &name) {
        QTimer answer;answer.setInterval(10);
        QObject::connect(&answer,&QTimer::timeout,[&] {
            for(auto widget:QApplication::topLevelWidgets())if(auto dialog=qobject_cast<QInputDialog *>(widget)) {
                dialog->setTextValue(name);dialog->accept();
            }
        });
        answer.start();menu->invoke(QString::fromUtf8("Save As…"),{});answer.stop();settle(100);
        return selection->currentData().toString();
    };
    auto exercise=[&](const QString &kind) {
        const auto initial=binding->saved();
        const auto notify=binding->changed;int fullChanges=0;
        binding->changed=[&]{++fullChanges;if(notify)notify();};
        Unbound::LatencyStats previousWork,currentWork;
        for(int i=0;i<12;++i) {
            QElapsedTimer timer;timer.start();
            const auto oldError=binding->restorePresentation(initial);
            if(notify)notify(); // Previous unconditional coordinator refresh.
            previousWork.add(timer.nsecsElapsed());
            timer.restart();
            const auto newError=binding->restorePresentation(initial);
            currentWork.add(timer.nsecsElapsed());
            check(oldError.isEmpty() && newError.isEmpty() && fullChanges==0,
                  "restoring an unchanged checkpoint reconciles headers without a full workspace refresh");
        }
        std::printf("%s unchanged restore CPU p95: old %.3f ms, new %.3f ms\n",qPrintable(kind),
            previousWork.summary()["p95_ms"].toDouble(),currentWork.summary()["p95_ms"].toDouble());
        const auto first=save(kind+" horizontal");
        QPointer<QWidget> splitContainer=source->parentWidget()->parentWidget();
        auto alternate=initial;auto tree=alternate["tree"].toObject();tree["orientation"]="vertical";alternate["tree"]=tree;
        auto visibility=alternate["panels"].toObject();visibility[source->objectName()]=QJsonObject{{"hidden",true}};alternate["panels"]=visibility;
        const int beforeChange=fullChanges;
        check(binding->restorePresentation(alternate).isEmpty() && fullChanges>beforeChange,"second preset changes the existing layout presentation and notifies the workspace");settle(150);
        binding->changed=notify;
        check(splitContainer && source->parentWidget()->parentWidget()==splitContainer,
              "axis and proportion changes preserve the native panel container without reparenting");
        const auto second=save(kind+" vertical");
        auto tabs=initial;tree=tabs["tree"].toObject();tree["orientation"]="tabs";tree["selected"]=1;tree.remove("sizes");tabs["tree"]=tree;
        check(binding->restorePresentation(tabs).isEmpty(),"tabbed preset uses the same retained panel sessions");settle(150);
        const auto third=save(kind+" tabs");
        check(!first.isEmpty() && first!=second,"Save as New creates both named preset entries");
        QPointer<QWidget> originalCell=source->parentWidget();
        QPointer<QWidget> originalOwner=source->window();
        for(const auto &id:{first,second,third,second,first}) {
            menu->invoke("Restore",id);
            check(originalCell && source->parentWidget()==originalCell && source->window()==originalOwner,
                  "named preset dispatch retains the native content cell without docking and reacquisition");
            settle(200);
            const auto orientation=binding->saved()["tree"].toObject()["orientation"].toString();
            const auto expected=id==second?alternate:(id==third?tabs:initial);
            check(!restoration->active() && orientation==expected["tree"].toObject()["orientation"].toString(),
                  "retained preset completes the requested layout through production Restore");
            check(binding->saved()["panels"]==expected["panels"],"retained preset applies visibility in both directions");
            if(id==third)check(binding->saved()["tree"].toObject()["selected"]==1,"retained preset restores the selected tab");
        }
        check(binding->restorePresentation(initial).isEmpty(),"fixture returns the original panel proportions");settle(100);
    };
    exercise("Scoped");
    const auto scoped=restoration->checkpoint();auto managed=scoped;auto plan=managed["native_arrangement"].toObject();
    plan["kind"]="managed";plan.remove("anchor");managed["native_arrangement"]=plan;
    auto members=plan["panels"].toObject();members["frameEditAudioMeter"]=QJsonObject{{"hidden",false}};
    plan["panels"]=members;plan["tree"]=QJsonObject{{"orientation","horizontal"},{"children",QJsonArray{plan["tree"],QJsonObject{{"panel","frameEditAudioMeter"}}}}};
    managed["native_arrangement"]=plan;
    auto states=managed["panels"].toObject();states["frameEditAudioMeter"]=QJsonObject{{"floating",true},{"hidden",false}};managed["panels"]=states;
    PresetWindowObserver observer;qApp->installEventFilter(&observer);
    restoration->preset({{"id","fixture-managed-owner"},{"workspace",managed}},true);
    check(!restoration->active(),"ready full preset completes acquisition in the dispatch turn");
    settle(300);qApp->removeEventFilter(&observer);
    check(observer.temporaryShows==0,"full native preset never shows temporary floating panel windows");
    check(!restoration->active() && binding->saved()["kind"]=="managed",
          "different ownership uses full restoration before testing whole-workspace preset retention");
    check(binding->contains("frameEditAudioMeter"),"full preset acquires nested Mixer before staging its Timeline ancestor");
    if(restoration->active())return;
    exercise("Managed");
    auto mixerToggle=source->window()->findChild<QPushButton *>("btnEditToggleMixerInSSM");
    check(mixerToggle,"nested preset fixture has the native Mixer activation control");
    if(!mixerToggle)return;
    mixerToggle->setProperty("fixtureDelayedReveal",true);
    for(int attempt=0;attempt<2;++attempt) {
        restoration->preset({{"id","fixture-scoped-return"},{"workspace",scoped}},true);settle(150);
        check(!restoration->active(),"full preset can return from the managed owner to its scoped checkpoint");
        auto mixer=Unbound::panelSurface(source->window(),"frameEditAudioMeter");
        if(mixer)mixer->hide();
        observer.temporaryShows=0;qApp->installEventFilter(&observer);
        restoration->preset({{"id","fixture-delayed-mixer"},{"workspace",managed}},true);
        check(restoration->active(),"delayed native Mixer activation remains a pending transaction");
        settle(450);qApp->removeEventFilter(&observer);
        check(!restoration->active() && binding->contains("frameEditAudioMeter"),"delayed nested Mixer acquisition completes on repeated full preset loads");
        check(observer.temporaryShows==0,"waiting for nested native activation does not expose staging windows");
    }
}
