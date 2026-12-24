// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/core/clipcolorselector.h"
#include "assignmentdocumentfixture.h"
#include "../workspace-callers/timelineviewportfixtures.h"

namespace OpenGateTest {
template<typename Check>
void clipColorSelectorChecks(Check check,const QString &directory) {
    Unbound::ColorPalette palette(directory+"/selector-palette.json");
    AssignmentDocumentFixture document(directory+"/selector-project.json");
    QGraphicsView view;view.setAttribute(Qt::WA_DontShowOnScreen);view.resize(800,400);
    QGraphicsScene scene;view.setScene(&scene);
    auto *first=new UiTiClipContainer;first->setProperty("fixtureNativeId","selector/first");
    auto *second=new UiTiClipContainer;second->setProperty("fixtureNativeId","selector/second");second->setPos(250,0);
    scene.addItem(first);scene.addItem(second);view.show();
    auto *adapter=Unbound::TimelineClipColorPreview::ensure(&view,&palette,&document);
    auto *bindings=Unbound::TimelineClipColorBindings::find(&view);
    const auto red=*palette.find("red"),green=palette.state().presets[1];
    first->setSelected(true);check(adapter->applySelected(red)==1,"selector fixture first original paint");
    first->setSelected(false);second->setSelected(true);check(adapter->applySelected(green)==1,"selector fixture second original paint");
    first->setSelected(true);TimelineViewportFixture::settle();
    const int before=document.history.index();
    const auto firstOriginal=document.read(first).bytes,secondOriginal=document.read(second).bytes;
    const auto path=directory+"/selector.json";
    Unbound::ClipColorSelector selector(&view,palette,path);
    auto paintIds=[&]{
        QSet<QString> ids;for(const auto &region:bindings->regions())if(region.style)ids.insert(region.style->id);
        return ids;
    };
    check(selector.open(adapter),"selector opens on mixed selected native clips");
    selector.advance(1);TimelineViewportFixture::settle();
    check(paintIds().size()==1 && document.history.index()==before &&
        document.read(first).bytes==firstOriginal && document.read(second).bytes==secondOriginal,
        "mixed selection previews a single paint without writing either clip");
    selector.cancel();TimelineViewportFixture::settle();
    check(paintIds()==QSet<QString>{red.id,green.id},"cancel restores each original display paint");
    check(Unbound::ClipColorSelector::invokeHeld(Qt::Key_P,[&]{return selector.open(adapter);}),"held selector opens");
    selector.advance(1);selector.cancel();
    check(!Unbound::ClipColorSelector::releaseHeld(Qt::Key_P) && document.history.index()==before,
        "canceled key release cannot commit");
    check(Unbound::ClipColorSelector::invokeHeld(Qt::Key_P,[&]{return selector.open(adapter);}),"held selector reopens");
    selector.advance(2);const auto chosen=paintIds();
    check(Unbound::ClipColorSelector::releaseHeld(Qt::Key_P) && document.history.index()==before+1 &&
        chosen.size()==1 && bindings->presetId(first)==bindings->presetId(second),
        "held release commits both selected clips in a single host event");
    check(!Unbound::ClipColorSelector::releaseHeld(Qt::Key_P) && document.history.index()==before+1,
        "duplicate key release cannot write another event");
    document.history.undo();TimelineViewportFixture::settle();
    check(paintIds()==QSet<QString>{red.id,green.id},"one Undo restores mixed originals");
    auto reordered=palette.state();std::reverse(reordered.presets.begin(),reordered.presets.end());
    check(palette.replace(reordered).isEmpty(),"palette reorder saves");
    Unbound::ClipColorSelector reopened(&view,palette,path);
    check(reopened.open(adapter) && paintIds()==chosen,"remembered stable ID survives palette reordering");
    second->setSelected(false);TimelineViewportFixture::settle();
    check(!Unbound::ClipColorSelector::active(),"selection change cancels selector session");
}
}
