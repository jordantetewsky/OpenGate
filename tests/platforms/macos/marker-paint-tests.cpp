// SPDX-License-Identifier: MIT
#include "../../../src/core/markerpaintlayer.h"
#include "../../../src/core/markerlinemenu.h"
#include "../../../src/core/markercolormenu.h"
#include "../../../src/platforms/macos/nativemarkeridentity.h"
#include <QElapsedTimer>
#include <QTemporaryDir>
#include <cassert>
#include <cstdio>

using namespace Unbound;

static void measure(MarkerPaintLayer &layer,MarkerPresentation frame,MarkerLine::Style style) {
    auto *display=ColorDisplaySettings::shared();
    assert(display->setMarkerLine({true,3,style}).isEmpty());
    QImage output(layer.size(),QImage::Format_ARGB32_Premultiplied);
    QVector<qint64> samples;
    QElapsedTimer timer;
    for(int i=0;i<220;++i) {
        frame.playhead=QRect(50+i*4,0,5,output.height());
        for(auto &marker:frame.markers)marker.head.translate(i%2?1:-1,0);
        timer.start();
        layer.present(frame);
        layer.render(&output,layer.mask().boundingRect().topLeft(),layer.mask(),QWidget::DrawChildren);
        if(i>=20)samples.append(timer.nsecsElapsed());
    }
    std::sort(samples.begin(),samples.end());
    std::printf("24 gradients, %s, 1440 x 850, moving playhead, 200 samples. median %.3f ms p95 %.3f ms\n",
                style==MarkerLine::Solid?"solid":style==MarkerLine::Dashed?"dashed":"dotted",
                samples[99]/1e6,samples[189]/1e6);
}

int main(int argc,char **argv) {
    QApplication app(argc,argv);
    QTemporaryDir temp;
    assert(temp.isValid());
    const auto path=temp.filePath("display.json");
    qputenv("OPENGATE_COLOR_DISPLAY_FILE",path.toUtf8());
    auto *display=ColorDisplaySettings::shared();
    assert(!display->markerLine().visible);
    QMenu options;
    MarkerLineMenu::global(options,*display);
    auto rows=options.actions().first()->menu()->actions();
    rows[0]->trigger();
    rows[1]->menu()->actions()[2]->trigger();
    rows[2]->menu()->actions()[1]->trigger();
    ColorDisplaySettings reloaded(nullptr,path);
    const auto defaults=reloaded.markerLine();
    assert(defaults.visible && defaults.thickness==3 && defaults.style==MarkerLine::Dashed);
    ColorPreset gradient;
    gradient.id="sunset";
    gradient.name="Sunset";
    gradient.category="custom";
    gradient.stops={{"start",Qt::red,0,1},{"end",Qt::blue,1,1}};
    gradient.angle=180;
    const MarkerAnchor ruler{"timeline",{},288},clip{"timeline","source",288};
    MarkerPaintStore store(temp.path());
    {
        // Same display value, different source frames, same native color.
        qint32 item[48]{};
        item[0xb0/4]=1;
        item[0x60/4]=6;
        const auto first=MacNativeMarkerIdentity::editFrame(std::uintptr_t(item));
        item[0x60/4]=13;
        const auto second=MacNativeMarkerIdentity::editFrame(std::uintptr_t(item));
        assert(first && second && *first==6 && *second==13);
        const MarkerAnchor a{"different-frames",{},*first},b{"different-frames",{},*second};
        const auto red=MarkerColorCommands::reference("Red");
        assert(red && store.assign(a,&gradient,"Blue") && store.recolor(b,*red,"Blue","Red"));
        MarkerPaintStore reopened(temp.path());
        assert(reopened.find(a,"Blue")->paint==gradient && reopened.find(b,"Blue")->paint==*red);
    }
    assert(store.assign(ruler,&gradient,"Blue"));
    assert(store.assign(clip,&gradient,"Blue"));
    QMenu context;
    MarkerLineMenu::individual(context,store,ruler);
    rows=context.actions().first()->menu()->actions();
    rows[0]->menu()->actions()[2]->trigger();
    rows[2]->menu()->actions()[3]->trigger();
    MarkerPaintStore restored(temp.path());
    const auto *saved=restored.find(ruler,"Blue");
    assert(saved && saved->paint==gradient && !restored.find(ruler,"Green"));
    const auto override=saved->line.resolve(defaults);
    assert(!override.visible && override.thickness==3 && override.style==MarkerLine::Dotted);
    assert(restored.find(clip)->line.resolve(defaults).visible);
    rows.last()->trigger();
    assert(store.find(ruler)->line.json().isEmpty());
    QWidget surface;
    surface.resize(1440,850);
    MarkerPaintLayer layer(&surface,store);
    MarkerPresentation frame;
    frame.tracks=QRect(0,16,1440,834);
    frame.clips=QRect(10,200,100,180);
    frame.markers.append({ruler,QRectF(44,1,12,15),"Blue"});
    frame.markers.append({clip,QRectF(94,20,12,15),"Blue"});
    QImage image(surface.size(),QImage::Format_ARGB32_Premultiplied);
    const auto draw=[&] {
        image.fill(Qt::transparent);
        layer.present(frame);
        layer.render(&image,layer.mask().boundingRect().topLeft(),layer.mask(),QWidget::DrawChildren);
    };
    draw();
    assert(image.pixelColor(50,3).red()>180 && image.pixelColor(50,12).blue()>170);
    assert(image.pixelColor(50,19).alpha()>0);
    assert(image.pixelColor(50,30).alpha()==0 && image.pixelColor(100,55).alpha()==0);
    assert(display->setMarkerLine({true,5,MarkerLine::Solid}).isEmpty());
    layer.present(frame,true);
    draw();
    assert(image.pixelColor(50,210).alpha()==0 && image.pixelColor(50,810).blue()>230);
    assert(image.pixelColor(50,395).blue()>100);
    frame.playhead=QRect(48,0,5,850);
    draw();
    assert(!layer.mask().contains(QPoint(50,400)) && image.pixelColor(50,400).alpha()==0);
    assert(image.pixelColor(50,3).red()>180);
    frame.playhead.translate(20,0);
    draw();
    assert(image.pixelColor(50,400).alpha()==255);
    assert(display->setMarkerLine({true,3,MarkerLine::Dotted}).isEmpty());
    layer.present(frame,true);
    draw();
    assert(image.pixelColor(50,17).alpha()>0 && image.pixelColor(50,21).alpha()==0);
    frame.fairlight=true;
    draw();
    assert(image.pixelColor(50,21).alpha()>0 && image.pixelColor(52,21).alpha()==0);
    frame.fairlightLines=false;
    draw();
    assert(image.pixelColor(50,21).alpha()==0);
    frame.fairlight=false;
    assert(display->setMarkerLine({true,1,MarkerLine::Solid}).isEmpty());
    const auto original=frame;
    auto horizontal=gradient;
    horizontal.angle=90;
    frame.markers[0].duration=QRectF(44,1,400,15);
    frame.markers[0].visibleDuration=frame.markers[0].duration;
    layer.present(frame);
    layer.preview(ruler,&horizontal);
    draw();
    assert(image.pixelColor(60,7).red()>230 && image.pixelColor(430,7).blue()>230);
    assert(image.pixelColor(50,20).red()>230 && image.pixelColor(50,810).blue()>230);
    const auto middle=image.pixelColor(244,7);
    frame.markers[0].head={};
    frame.markers[0].duration.translate(-200,0);
    frame.markers[0].visibleDuration=QRectF(40,1,204,15);
    draw();
    assert(image.pixelColor(44,7)==middle && image.pixelColor(20,7).alpha()==0);
    assert(image.pixelColor(0,700).alpha()==0);
    layer.preview({},nullptr);
    assert(store.find(ruler)->paint==gradient);
    frame=original;
    assert(display->setMarkerLine({true,3,MarkerLine::Dotted}).isEmpty());
    ColorPreset solid=gradient;
    solid.stops.clear();
    assert(store.assign(ruler,&solid,"Blue"));
    layer.present(frame,true);
    draw();
    assert(image.pixelColor(50,17).red()==255 && image.pixelColor(50,7).alpha()>0);
    solid.id="resolve-marker-blue";
    solid.color=Qt::blue;
    assert(store.assign(ruler,&solid,"Blue"));
    layer.present(frame,true);
    draw();
    assert(image.pixelColor(50,17).blue()==255 && image.pixelColor(50,7).alpha()==0);
    assert(store.assign(ruler,nullptr,"Blue") && !store.find(ruler));
    layer.present(frame,true);
    draw();
    assert(image.pixelColor(50,17)==MarkerColorCommands::reference("Blue")->color);
    assert(image.pixelColor(50,7).alpha()==0);
    const auto clicked=layer.markerAt(layer.mapToGlobal({50,7}));
    assert(clicked && clicked->anchor.key()==ruler.key());
    QMenu nativeMenu;
    MarkerLineMenu::individual(nativeMenu,store,ruler,"Blue");
    nativeMenu.actions().first()->menu()->actions()[1]->menu()->actions()[4]->trigger();
    assert(store.find(ruler)->line.thickness==4);
    ColorPalette palette(temp.filePath("Colors.json"));
    solid.id="solid";
    solid.name="Solid";
    assert(palette.replace({{{"custom","Custom"}},{gradient,solid}}).isEmpty());
    MarkerColorMenu colors(&nativeMenu);
    QMenu add("Add Marker");
    MarkerPresentation placed;
    placed.markers.append(*clicked);
    int placements=0;
    for(const auto &entry:MarkerColorCommands::stock()) {
        auto *action=add.addAction(entry.first);
        QObject::connect(action,&QAction::triggered,[&,name=entry.first]{
            ++placements;
            placed.markers.append({{ruler.timeline,{},800},QRectF(180,1,12,15),name});
        });
    }
    const auto place=[&](QAction &action,const ColorPreset &paint,const QString &color) {
        const auto before=placed.markerKeys();
        action.trigger();
        const auto added=placed.addedMarker(before,color);
        assert(added && added->frame==800 && paint==gradient);
        assert(!placed.addedMarker({},color));
        assert(!placed.addedMarker(placed.markerKeys(),color));
    };
    colors.prepareAdd(add,palette,place);
    const auto count=add.actions().size();
    colors.prepareAdd(add,palette,place);
    assert(count>16 && add.actions().size()==count);
    for(auto *action:add.actions())
        if(action->property("openGateCommandId")=="marker-color.preset.sunset")action->trigger();
    assert(placements==1);
    QMenu unrelated("Clip Color");
    unrelated.addAction("Blue");
    unrelated.addAction("Green");
    colors.prepareAdd(unrelated,palette,place);
    assert(unrelated.actions().size()==2);
    bool current=true;
    colors.prepare(nativeMenu,palette,store,*clicked,[&]{return current;});
    auto *menu=nativeMenu.actions().last()->menu();
    const auto actionFor=[&](const QString &id)->QAction *{
        for(auto *action:menu->actions())
            if(action->property("openGateCommandId")=="marker-color.preset."+id)return action;
        return nullptr;
    };
    auto *sunset=actionFor("sunset");
    auto *blue=actionFor("solid");
    assert(sunset && blue && sunset->isEnabled() && blue->isEnabled());
    sunset->trigger();
    assert(store.find(ruler,"Blue")->paint==gradient && store.find(ruler)->line.thickness==4);
    const auto red=MarkerColorCommands::reference("Red");
    assert(red && store.recolor(ruler,*red,{},"Red"));
    assert(store.find(ruler,"Blue")->paint==*red && store.find(ruler)->line.thickness==4);
    layer.present(frame,true);
    draw();
    assert(image.pixelColor(50,7)==red->color);
    assert(store.recolor(ruler,gradient,"Blue","Blue"));
    current=false;
    blue->trigger();
    assert(store.find(ruler)->paint==gradient && store.find(clip)->paint==gradient);
    QApplication::processEvents();
    std::puts("PASS: marker menus, inheritance, reload, clip isolation, gradient continuity, occlusion and playhead crossing");
    frame.markers.clear();
    for(int i=0;i<24;++i) {
        const MarkerAnchor anchor{"timeline",{},i};
        assert(store.assign(anchor,&gradient,"Blue"));
        frame.markers.append({anchor,QRectF(44+i*55,1,12,15),"Blue"});
    }
    for(auto style:{MarkerLine::Solid,MarkerLine::Dashed,MarkerLine::Dotted})measure(layer,frame,style);
}
