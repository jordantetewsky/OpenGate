// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/core/speededitorruntimeadmission.h"
#include "../../../src/core/speededitorprofileedits.h"
namespace OpenGateTest {
using namespace Unbound;
struct RuntimeAdmissionFixture {
    using Plan=SpeedEditorRuntimeAdmission;
    static QJsonObject profile(QJsonObject controls){return QJsonObject{{"id","admission"},{"name","Admission"},{"controls",controls}};}
    static SpeedEditorRuntimeBindings::CommandCapability capability(const QJsonObject &binding) {
        return SpeedEditorRuntimeBindings::CommandCapability{binding.value("command")=="someVerifiedCommand" && binding.size()==1,{},"unsupported-command-or-parameters"};
    }
    static QJsonObject complete(QJsonObject controls,const QString &key,const QString &noAction="disabled") {
        controls=SpeedEditorProfileEdits::behavior(controls,key,"actions");
        controls=SpeedEditorProfileEdits::assign(controls,key,"press",{{"command","someVerifiedCommand"}},{});
        for(const auto &gesture:SpeedEditorProfile::gestures("actions"))if(gesture!="press")
            controls=SpeedEditorProfileEdits::assign(controls,key,gesture,{{noAction,true}},{});
        return controls;
    }
    static bool hasIssue(const Plan::Entry *entry,const QString &code,const QString &gesture=QString()) {
        if(!entry)return false;
        for(const auto &issue:entry->issues)if(issue.code==code && (gesture.isEmpty() || issue.gesture==gesture) && !issue.text.isEmpty())return true;
        return false;
    }
};
}
