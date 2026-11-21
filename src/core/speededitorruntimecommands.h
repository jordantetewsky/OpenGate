// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorruntimebindings.h"
#include "nativecommanddescriptors.h"

namespace Unbound {
// Immutable command projection for one committed profile. Assignment inheritance
// belongs exclusively to SpeedEditorRuntimeBindings; no focus or input ownership.
class SpeedEditorRuntimeCommands {
public:
    struct Context {
        QStringList ids;
        QString fingerprint,reason;
        bool valid() const {
            if(!reason.isEmpty() || ids.size()>256)return false;
            QSet<QString> seen;
            for(const auto &id:ids) {
                if(id.isEmpty() || !SpeedEditorProfile::validContext(id) || seen.contains(id))return false;
                seen.insert(id);
            }
            return true;
        }
        bool operator==(const Context &other) const {return ids==other.ids && fingerprint==other.fingerprint && reason==other.reason;}
        bool operator!=(const Context &other) const {return !(*this==other);}
    };
    SpeedEditorRuntimeCommands(const QJsonObject &profile,NativeCommandDescriptors::Snapshot catalog,
            SpeedEditorRuntimeBindings::CommandCheck check)
        :bindings(profile,std::move(check)),catalog(std::move(catalog)) {
        const auto controls=profile.value("controls").toObject();
        for(auto it=controls.begin();it!=controls.end();++it) {
            if(!it.value().toObject().value("contexts").toObject().isEmpty())contextual.insert(it.key());
            for(const auto &id:commandIds(it.value().toObject()))
                if(!this->catalog.commands.value(id).context.id.isEmpty())contextual.insert(it.key());
        }
    }
    static QSet<QString> commandIds(const QJsonObject &object) {
        QSet<QString> result;
        for(auto it=object.begin();it!=object.end();++it) {
            if(it.key()=="command" && it.value().isString())result.insert(it.value().toString());
            else if(it.value().isObject())result.unite(commandIds(it.value().toObject()));
        }
        result.remove(QString());return result;
    }
    bool requiresContext(const QString &key) const {return contextual.contains(key);}
    QHash<QString,QString> commandLabels() const {return catalog.labels;}
    int holdRepeatRate(const QString &key,const Context &context,const QStringList &modifiers={}) const {
        if(requiresContext(key) && !context.valid())return 0;
        const auto binding=bindings.resolve(key,"hold",context.valid()?context.ids:QStringList(),modifiers);
        return binding.kind==SpeedEditorRuntimeBindings::Kind::Command && binding.commandSupported?
            binding.assignment.value("repeat_per_second").toInt():0;
    }
    NativeCommandIdentity::Command resolve(const QString &key,const QString &gesture,const Context &context,
                                           const QStringList &modifiers={}) const {
        if(requiresContext(key) && !context.valid())return {};
        const auto binding=bindings.resolve(key,gesture,context.valid()?context.ids:QStringList(),modifiers);
        if(binding.kind!=SpeedEditorRuntimeBindings::Kind::Command || !binding.commandSupported)return {};
        return catalog.commands.value(binding.commandId);
    }
private:
    SpeedEditorRuntimeBindings bindings;
    NativeCommandDescriptors::Snapshot catalog;
    QSet<QString> contextual;
};
}
