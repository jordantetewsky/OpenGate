// SPDX-License-Identifier: MIT
#pragma once
#include "nativecommanddispatch.h"
#include "colorpreset.h"
#include "nativeshortcutcontext.h"
#include <QImage>

namespace Unbound {
// Resolve owns marker placement and determines whether the active target is a
// clip or the timeline. Only native Add Marker actions can commit a color.
class MarkerColorCommands {
public:
    using References=QVector<QPair<QString,QString>>;
    explicit MarkerColorCommands(NativeCommandDispatch dispatch=NativeCommandDispatch::menuActions())
        : dispatch(std::move(dispatch)) {}
    static QString id(const QString &color) {return "markAddMarker"+color;}
    static QString selectorId(){return "marker-color.selector";}
    static QString selectorLabel(){return "Add / Edit Marker Color";}
    static bool isSelector(const QString &id) {
        return id==selectorId() || id=="OpenGate - "+selectorLabel().replace(" / ","-");
    }
    static ColorPreset stockPreset(const QString &name,QColor color) {
        ColorPreset preset;
        preset.name=name;
        preset.id="resolve-marker-"+name.toLower();
        preset.color=color;
        preset.category="resolve";
        return preset;
    }
    static std::optional<ColorPreset> reference(const QString &name) {
        for(const auto &entry:stock())
            if(entry.first==name)return stockPreset(name,QColor(entry.second));
        return {};
    }
    static ColorPreset unknown() {
        return stockPreset("Unknown",QColor("#a7a7b0"));
    }
    static bool accepts(const QString &name) {
        if(name=="markAddMarkerCurrentSelected" || name=="markAddMarker")return true;
        for(const auto &entry:stock())if(name==id(entry.first))return true;
        return false;
    }
    static QString shortcut(const QStringList &owners, const QString &page,const QKeySequence &sequence={}) {
        QString found,viewer;
        for(const auto &owner:owners) {
            if(owner.startsWith("Viewer.Context_markerColor") || owner.startsWith("Viewer..Context_markerColor")) {
                const auto command=id(owner.section("markerColor",1));
                if(!accepts(command) || (!viewer.isEmpty() && viewer!=command))return {};
                viewer=command;
                continue;
            }
            if(!NativeShortcutContext::active(owner,page,page=="edit"?"frameConformTimelines":"FL Timeline"))continue;
            if(!found.isEmpty())return {};
            if(isSelector(owner))found=selectorId();
            else if(accepts(owner))found=owner;
            else return {};
        }
        if(!found.isEmpty())return found;
        if(sequence.isEmpty())return viewer;
        // Resolve's preset contains overrides. A default shortcut may only
        // be present on the actual menu action, alongside a Viewer override.
        QSet<QString> ids{"markAddMarker","markAddMarkerCurrentSelected"};
        for(const auto &entry:stock())ids.insert(id(entry.first));
        const auto actions=NativeCommandDispatch::menuActions().availableActions(ids);
        for(auto it=actions.cbegin();it!=actions.cend();++it) {
            if(!it.value() || !it.value()->shortcuts().contains(sequence))continue;
            if(!found.isEmpty())return {};
            found=it.key();
        }
        return found.isEmpty()?viewer:found;
    }
    bool available(const QString &name) const {
        return accepts(name) && dispatch.availableAction({name,name,{}});
    }
    bool apply(const QString &name) const {
        return accepts(name) && dispatch.execute({name,name,{}}).status==NativeCommandDispatch::Status::Invoked;
    }
    References colors() const {
        QSet<QString> ids;
        for(const auto &entry:stock())ids.insert(id(entry.first));
        const auto actions=dispatch.availableActions(ids);
        References result;
        for(const auto &entry:stock()) {
            const auto name=id(entry.first);
            const auto action=actions.value(name);
            if(!action)continue;
            const auto color=sample(*action);
            result.append({entry.first,color.isValid()?color.name():entry.second});
        }
        return result;
    }
    // Approximate display references for actions that expose neither a color
    // nor a colored icon. Native command names, not RGB, determine assignment.
    static const References &stock() {
        static const References values{
            {"Blue","#3689DB"},{"Cyan","#00B7CC"},{"Green","#5DA647"},{"Yellow","#F1BE2D"},
            {"Red","#E54335"},{"Pink","#ED86B5"},{"Purple","#9266BE"},{"Fuchsia","#DA46AE"},
            {"Rose","#C06776"},{"Lavender","#AF9ED2"},{"Sky","#7BC6ED"},{"Mint","#86D1B0"},
            {"Lemon","#E5E77C"},{"Sand","#D2AC78"},{"Cocoa","#8F5B44"},{"Cream","#E5D4B6"}};
        return values;
    }
private:
    NativeCommandDispatch dispatch;
    static QColor sample(const QAction &action) {
        const auto data=action.data();
        if(data.type()==QVariant::Color)return data.value<QColor>();
        if(action.icon().isNull())return {};
        const auto image=action.icon().pixmap(24,24).toImage();
        QColor best;
        int strength=0;
        for(int y=0;y<image.height();++y)for(int x=0;x<image.width();++x) {
            const auto color=image.pixelColor(x,y);
            const int score=color.alpha()*color.saturation()*color.value();
            if(score>strength){best=color;strength=score;}
        }
        return best;
    }
};
}
