// SPDX-License-Identifier: MIT
#pragma once
// Reuses the assembled Native entry fixture, production Save/Restore actions,
// real panel sessions and retained NativeWorkspaceBinding.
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
        const auto first=save(kind+" horizontal");
        auto alternate=initial;auto tree=alternate["tree"].toObject();tree["orientation"]="vertical";alternate["tree"]=tree;
        auto visibility=alternate["panels"].toObject();visibility[source->objectName()]=QJsonObject{{"hidden",true}};alternate["panels"]=visibility;
        check(binding->restorePresentation(alternate).isEmpty(),"second preset changes the existing layout presentation");settle(150);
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
    auto managed=restoration->checkpoint();auto plan=managed["native_arrangement"].toObject();
    plan["kind"]="managed";plan.remove("anchor");managed["native_arrangement"]=plan;
    restoration->preset({{"id","fixture-managed-owner"},{"workspace",managed}},true);settle(300);
    check(!restoration->active() && binding->saved()["kind"]=="managed",
          "different ownership uses full restoration before testing whole-workspace preset retention");
    exercise("Managed");
}
