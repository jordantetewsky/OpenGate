// SPDX-License-Identifier: MIT
#include "../../../src/core/rulermarkerpersistence.h"
#include "../../../src/core/rulermarkerselection.h"
#include <QApplication>
#include <QTemporaryDir>
#include <cassert>
#include <cstdio>

using namespace Unbound;
int main(int argc,char **argv) {
    QApplication app(argc,argv);
    QTemporaryDir dir;
    const QString timeline="visual";
    const MarkerAnchor original{timeline,{},2898},shifted{timeline,{},2790};
    MarkerPaintStore store(dir.filePath("paint"));
    MarkerBoxSession boxes(dir.filePath("fields.json"));
    QWidget surface;
    surface.resize(1300,700);
    surface.show();
    MarkerFrameAxis axis;
    axis.observe(2700,100,101,200);
    const auto present=[&]{boxes.present(&surface,timeline,surface.rect(),axis);};
    present();
    const auto paint=MarkerColorCommands::reference("Fuchsia");
    assert(paint && store.assign(original,&*paint,"Fuchsia"));
    MarkerLineOverrides line;
    line.opacity=24;
    assert(store.overrideLine(original,line,"Fuchsia"));
    const auto binding=store.historyAnchor(original);
    const MarkerBoxContent content{{"00:02:00:18","Visual","Notes"},{}};
    auto *box=boxes.open(original,content,Qt::green,surface.mapToGlobal({536,170}));
    const auto size=box->fullSize();
    RulerMarkerPersistence persistence(store,boxes);
    RulerMarkerSelection selection;
    selection.select(timeline,RulerMarkerSelection::Direction::Forward,2778,{2898});
    persistence.apply=[&](const QString &id,const RulerMarkerChanges &change,const MarkerBoxLayoutStore::Layouts &restore){
        boxes.rebind(change,restore);
        selection.rebind(id,change);
    };
    using Action=RulerMarkerPersistence::Action;
    using Snapshot=RulerMarkerChanges::Snapshot;
    const RulerMarkerChanges::Marker visual{"Visual","Notes","Fuchsia",120};
    const Snapshot before{{2898,visual}},after{{2790,visual}};
    assert(persistence.reconcile(timeline,before));
    assert(!persistence.reconcile(timeline,std::nullopt));
    assert(persistence.reconcile(timeline,after));
    present();
    assert(boxes.boxAt(2790)==box && box->pos()==QPoint(320,170) && box->fullSize()==size);
    assert(binding->frame==2790 && selection.contains(shifted));
    assert(store.find(shifted)->line.opacity==24 && !store.find(original));
    assert(persistence.reconcile(timeline,before,Action::Undo));
    present();
    assert(box->pos()==QPoint(536,170) && binding->frame==2898 && selection.contains(original));
    assert(persistence.reconcile(timeline,after,Action::Redo));
    present();
    assert(box->pos()==QPoint(320,170));
    boxes.clear();
    present();
    assert(boxes.layout(2790)->frame==2810);
    assert(persistence.reconcile(timeline,Snapshot{}));
    assert(!store.find(shifted) && !boxes.layout(2790) && selection.selected().isEmpty());
    assert(persistence.reconcile(timeline,after,Action::Undo));
    assert(store.find(shifted)->line.opacity==24 && boxes.layout(2790)->size==size);
    assert(persistence.reconcile(timeline,Snapshot{},Action::Redo));
    assert(persistence.reconcile(timeline,after));
    assert(!boxes.layout(2790) && !store.find(shifted));
    assert(store.assign(shifted,&*paint,"Fuchsia"));
    boxes.open(shifted,content,Qt::green);
    RulerMarkerPersistence::Transaction trim;
    trim.timeline=timeline;
    trim.before=after;
    trim.after=before;
    assert(persistence.swap(trim) && trim.applied);
    assert(store.find(original) && boxes.contains(2898) && !store.find(shifted));
    assert(persistence.reconcile(timeline,before));
    assert(persistence.swap(trim) && !trim.applied);
    assert(store.find(shifted) && boxes.contains(2790) && !store.find(original));
    assert(persistence.reconcile(timeline,after,Action::Undo));
    assert(persistence.swap(trim) && trim.applied);
    assert(store.find(original) && boxes.contains(2898));
    RulerMarkerPersistence::Transaction deletion;
    deletion.timeline=timeline;
    deletion.before=before;
    assert(persistence.swap(deletion) && !store.find(original) && !boxes.layout(2898));
    assert(persistence.swap(deletion) && store.find(original) && boxes.layout(2898));
    assert(persistence.swap(deletion) && !store.find(original) && !boxes.layout(2898));
    assert(!persistence.swap(trim));
    using Drop=RulerMarkerSelection::Drop;
    const QSet<qint64> frames{50,100,200},selected{100,200};
    assert(RulerMarkerSelection::drop(frames,frames,selected,100)==Drop::Move);
    assert(RulerMarkerSelection::drop(frames,{50,200,300},selected,100)==Drop::AlreadyMoved);
    assert(RulerMarkerSelection::drop(frames,{50,200,300},selected,50)==Drop::Rejected);
    assert(RulerMarkerSelection::drop(frames,frames,selected,-50)==Drop::Rejected);
    const auto move=RulerMarkerChanges::compare({{100,visual},{200,visual}},{{200,visual},{300,visual}});
    assert(move.moves.value(100)==200 && move.moves.value(200)==300);
    const auto partial=RulerMarkerChanges::compare({{100,visual},{200,visual},{300,visual}},
                                                    {{100,visual},{160,visual},{260,visual}});
    assert(!partial.ambiguous && partial.moves.size()==2 && partial.moves.value(200)==160 &&
           partial.moves.value(300)==260);
    const auto ambiguous=RulerMarkerChanges::compare({{100,visual},{200,visual}},{{90,visual},{310,visual}});
    assert(ambiguous.ambiguous && ambiguous.moves.isEmpty() && ambiguous.removed.isEmpty());
    auto first=visual,second=visual;
    first.payloadKey="copied A";
    second.payloadKey="copied B";
    const Snapshot identical{{100,first},{200,second}};
    first.token=1;
    second.token=2;
    const auto distinguish=RulerMarkerChanges::compare(identical,{{90,second},{310,first}});
    assert(!distinguish.ambiguous && distinguish.moves.value(100)==310 && distinguish.moves.value(200)==90);
    const auto exchanged=RulerMarkerChanges::compare(identical,{{100,second},{200,first}});
    assert(exchanged.moves.value(100)==200 && exchanged.moves.value(200)==100);
    auto shared=visual;
    shared.token=101;
    const auto duplicate=RulerMarkerChanges::compare({{100,shared},{200,shared}},{{90,shared},{310,visual}});
    assert(duplicate.ambiguous && duplicate.moves.isEmpty());
    assert(persistence.reconcile(timeline,Snapshot{{100,visual},{200,visual}}));
    assert(store.assign({timeline,{},100},&*paint,"Fuchsia"));
    axis=MarkerFrameAxis{};
    axis.observe(100,240,101,200);
    present();
    boxes.open({timeline,{},100},content,Qt::green);
    assert(!boxes.boxAt(100)->isHidden());
    assert(!persistence.reconcile(timeline,Snapshot{{90,visual},{310,visual}}));
    assert(!store.find({timeline,{},100}) && !boxes.contains(100));
    assert(boxes.layout(100) && boxes.boxAt(100)->isHidden());
    assert(!store.assign({timeline,{},100},&*paint,"Fuchsia"));
    assert(!boxes.open({timeline,{},100},content,Qt::green));
    assert(!store.find({timeline,{},90}) && !store.find({timeline,{},310}));
    assert(persistence.reconcile(timeline,Snapshot{{100,visual},{200,visual}},Action::Undo));
    present();
    assert(store.find({timeline,{},100}) && boxes.contains(100) && !boxes.boxAt(100)->isHidden());
    auto resized=visual;
    resized.duration=60;
    assert(RulerMarkerChanges::compare(before,{{2958,resized}}).moves.value(2898)==2958);
    resized.notes="New notes";
    assert(RulerMarkerChanges::compare(before,{{2898,resized}}).empty());
    assert(RulerMarkerChanges::compare(before,{{2999,resized}}).moves.isEmpty());
    std::puts("PASS: ripple -108, undo, redo, pending layout, deletion, frame reuse, overlapping moves and resize");
}
