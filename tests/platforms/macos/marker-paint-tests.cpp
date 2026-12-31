// SPDX-License-Identifier: MIT
#include "../../../src/core/markerpaintlayer.h"
#include "../../../src/core/markerlinemenu.h"
#include "../../../src/core/markercolormenu.h"
#include "../../../src/core/markermove.h"
#include "../../../src/platforms/macos/nativemarkeridentity.h"
#include "../../../src/platforms/macos/nativemarkerproject.h"
#include "../../../src/platforms/macos/nativemarkerdialog.h"
#include <QLineEdit>
#include <QPushButton>
#include <QElapsedTimer>
#include <QTemporaryDir>
#include <cassert>
#include <cstdio>
#include <cstring>

using namespace Unbound;

static void checkProjectRoot() {
    struct Item : QObject {
        unsigned char padding[0x120]{};
        void parentFolder(void *handle) {
            std::memcpy(reinterpret_cast<unsigned char *>(this)+0x110,&handle,sizeof(handle));
        }
    };
    struct Link {
        Item *target;
        unsigned char padding[0x18]{};
        unsigned char flags=0;
    };
    Item root,bin,first,second;
    const auto id=QUuid::createUuid();
    root.setProperty("UniqueMediaPoolItemId",id.toString());
    bin.setProperty("UniqueMediaPoolItemId",QUuid::createUuid().toString());
    Link toRoot{&root},toBin{&bin};
    bin.parentFolder(&toRoot);
    first.parentFolder(&toBin);
    second.parentFolder(&toRoot);
    const auto table=MacNativeActiveTimeline::pointerAt(std::uintptr_t(&root));
    const auto project=[table](Item &item) {
        return MacNativeMarkerProject::rootId(std::uintptr_t(&item),table);
    };
    assert(project(first)==id && project(second)==id);
    toRoot.flags=1;
    assert(project(first).isNull());
    toRoot.flags=0;
    root.parentFolder(&toBin);
    assert(project(first).isNull());
}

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
    checkProjectRoot();
    QTemporaryDir temp;
    assert(temp.isValid());
    qputenv("UNBOUND_DIAGNOSTICS_DIR",temp.path().toUtf8());
    const auto path=temp.filePath("display.json");
    {
        MarkerPaintStore history(temp.filePath("history"));
        const MarkerAnchor anchor{"history-timeline",{},321};
        const auto blue=MarkerColorCommands::reference("Blue");
        const auto red=MarkerColorCommands::reference("Red");
        assert(blue && red);
        using Snapshot=MarkerPaintStore::Snapshot;
        QVector<std::function<bool()>> swaps;
        history.history=[&](const MarkerAnchor &at,Snapshot before,Snapshot after,const QString &label) {
            assert(label=="Marker Line" || label=="Marker Color");
            swaps.append([&,at,before,after]() mutable {
                if(!history.replace(at,before,after))return false;
                std::swap(before,after);
                return true;
            });
            return swaps.last()();
        };
        MarkerLineOverrides line;
        line.opacity=24;
        assert(history.overrideLine(anchor,line,"Blue") && swaps.size()==1);
        assert(history.recolor(anchor,*red,"Blue","Blue") && swaps.size()==2);
        assert(history.find(anchor)->paint==*red && history.find(anchor)->line.opacity==24);
        assert(swaps.last()() && history.find(anchor)->paint==*blue);
        assert(swaps.first()() && !history.find(anchor));
        assert(swaps.first()() && swaps.last()());
        assert(MarkerPaintStore(temp.filePath("history")).find(anchor)->paint==*red);
        assert(!swaps.first()() && history.find(anchor)->paint==*red);
        const MarkerAnchor a{anchor.timeline,{},20},b{anchor.timeline,{},40},c{anchor.timeline,{},60};
        const MarkerAnchor clip{anchor.timeline,"clip",40};
        assert(history.assign(a,&*red,"Red") && history.assign(b,&*blue,"Blue"));
        assert(history.assign(clip,&*red,"Red"));
        assert(!history.relocateRuler(anchor.timeline,{20},20));
        assert(history.relocateRuler(anchor.timeline,{20,40},20));
        assert(!history.find(a) && history.find(b)->paint==*red && history.find(c)->paint==*blue);
        assert(history.find(clip)->paint==*red);
        assert(history.relocateRuler(anchor.timeline,{40,60},-20));
        MarkerPaintStore restored(temp.filePath("history"));
        assert(restored.find(a)->paint==*red && restored.find(b)->paint==*blue && !restored.find(c));
        assert(restored.find(clip)->paint==*red);
    }
    qputenv("OPENGATE_COLOR_DISPLAY_FILE",path.toUtf8());
    auto *display=ColorDisplaySettings::shared();
    assert(!display->markerLine().visible);
    QMenu options;
    const auto first=QUuid::createUuid(),second=QUuid::createUuid();
    MarkerPreviewOrder preview(temp.path());
    preview.select(first);
    MarkerLineMenu::global(options,*display,preview);
    auto rows=options.actions().first()->menu()->actions();
    rows[0]->trigger();
    auto *thickness=options.findChild<QSlider *>("openGateMarkerLineThickness");
    assert(thickness && thickness->minimum()==1 && thickness->maximum()==6 && thickness->value()==1);
    int previews=0,commits=0;
    display->subscribeMarkerPreview(&options,[&]{++previews;});
    display->subscribe(&options,[&](bool){++commits;});
    thickness->setSliderDown(true);
    thickness->setValue(3);
    assert(previews==1 && commits==0);
    assert(display->markerLine().thickness==3 && display->previewingMarkerLine());
    assert(ColorDisplaySettings(nullptr,path).markerLine().thickness==1);
    thickness->setSliderDown(false);
    assert(commits==1);
    assert(!display->previewingMarkerLine() && ColorDisplaySettings(nullptr,path).markerLine().thickness==3);
    rows[2]->menu()->actions()[1]->trigger();
    rows[3]->menu()->actions()[2]->trigger();
    rows[4]->trigger();
    auto *slider=options.findChild<QSlider *>("openGateDurationTintOpacity");
    assert(slider && slider->value()==15);
    slider->setSliderDown(true);
    slider->setValue(22);
    assert(display->markerLine().opacity==22 && ColorDisplaySettings(nullptr,path).markerLine().opacity==15);
    slider->setSliderDown(false);
    auto *style=rows[2]->menu();
    style->popup({100,100});
    app.processEvents();
    style->setActiveAction(style->actions()[0]);
    QKeyEvent enter(QEvent::KeyPress,Qt::Key_Return,Qt::NoModifier);
    app.sendEvent(style,&enter);
    assert(style->isVisible() && display->markerLine().style==MarkerLine::Solid);
    style->setActiveAction(style->actions()[1]);
    app.sendEvent(style,&enter);
    assert(style->isVisible() && display->markerLine().style==MarkerLine::Dashed);
    QKeyEvent escape(QEvent::KeyPress,Qt::Key_Escape,Qt::NoModifier);
    app.sendEvent(style,&escape);
    assert(!style->isVisible());
    rows[6]->menu()->actions()[1]->trigger();
    assert(preview.notesFirst());
    preview.select(second);
    assert(!preview.notesFirst() && !preview.set(first,true));
    QMenu other;
    MarkerLineMenu::global(other,*display,preview);
    auto choices=other.actions().first()->menu()->actions()[6]->menu()->actions();
    assert(choices[0]->isChecked() && choices[0]->text()=="Name / Notes");
    assert(choices[1]->text()=="Notes / Name");
    preview.select(first);
    assert(preview.notesFirst());
    MarkerPreviewOrder reopened(temp.path());
    reopened.select(first);
    assert(reopened.notesFirst());
    reopened.select(second);
    assert(!reopened.notesFirst());
    QMenu timeline("Timeline");
    timeline.addMenu("Select Clips");
    MarkerSelectionMenu::install(timeline,*display);
    MarkerSelectionMenu::install(timeline,*display);
    const auto optionRows=options.actions();
    assert(optionRows.size()==4 && optionRows[0]->text()=="Marker Lines");
    auto *include=optionRows[1];
    assert(include->objectName()=="openGateRulerMarkersInAllTracks" && include->isChecked());
    assert(timeline.actions().size()==2 && timeline.actions().first()->isChecked());
    include->trigger();
    assert(!timeline.actions().first()->isChecked() && !ColorDisplaySettings(nullptr,path).rulerMarkersInAllTracks());
    timeline.actions().first()->trigger();
    assert(include->isChecked() && ColorDisplaySettings(nullptr,path).rulerMarkersInAllTracks());
    const auto menus=QList<QAction *>{optionRows[0],optionRows[2],optionRows[3]};
    assert(menus.size()==3 && menus[1]->text()=="Marker Wheel" && menus[2]->text()=="Clip Color Wheel");
    menus[1]->menu()->actions().first()->menu()->actions()[1]->trigger();
    menus[2]->menu()->actions().first()->menu()->actions()[3]->trigger();
    menus[1]->menu()->actions()[1]->menu()->actions()[1]->trigger();
    assert(menus[1]->menu()->actions()[2]->isChecked() && menus[2]->menu()->actions()[2]->isChecked());
    menus[1]->menu()->actions()[2]->trigger();
    menus[1]->menu()->actions()[3]->trigger();
    ColorDisplaySettings reloaded(nullptr,path);
    assert(reloaded.wheelInput(true).reversed && !reloaded.wheelInput(false).reversed);
    assert(reloaded.wheelInput(false).flick && !reloaded.wheelInput(true).flick);
    assert(reloaded.openMarkerDialog());
    const auto defaults=reloaded.markerLine();
    assert(defaults.visible && defaults.thickness==3 && defaults.style==MarkerLine::Dashed);
    assert(defaults.layer==MarkerLine::AbovePlayhead && defaults.tint && defaults.opacity==22);
    assert(defaults.placement==MarkerLine::Cursor && reloaded.clipWheel()==MarkerLine::Center);
    assert(display->setMarkerLine({true,3,MarkerLine::Dashed}).isEmpty());
    assert(display->setClipWheel(-1).isEmpty());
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
    {
        const MarkerAnchor original{"drag",{},6},other{"drag",{},8},moved{"drag",{},7};
        assert(store.assign(original,&gradient,"Blue"));
        MarkerLineOverrides line;
        line.thickness=2;
        line.tint=true;
        assert(store.overrideLine(original,line));
        const auto color=MarkerColorCommands::reference("Blue");
        assert(color && store.assign(other,&*color,"Blue"));
        MarkerPresentation before;
        before.markers.append({original,QRectF(44,1,12,15),"Blue"});
        before.markers.append({other,QRectF(144,1,12,15),"Blue"});
        auto after=before;
        after.markers[0].anchor=moved;
        after.markers[0].duration=QRectF(90,1,40,15);
        after.markers[0].visibleDuration=after.markers[0].duration;
        MarkerMove drag(store);
        drag.begin(before,before.markers[0]);
        drag.project(after);
        assert(after.markers[0].paintSource && !store.find(moved));
        drag.release();
        drag.project(after);
        MarkerPaintStore reopened(temp.path());
        assert(!reopened.find(original) && reopened.find(moved)->paint==gradient);
        assert(reopened.find(moved)->line.thickness==2 && reopened.find(moved)->line.tint==true);
        assert(reopened.find(other)->paint==*color && !store.relocate(moved,other));
        assert(!store.relocate(moved,{"drag","clip",7}));
    }
    {
        const MarkerAnchor original{"history",{},24670},moved{"history",{},22742};
        assert(store.assign(original,&gradient,"Cream"));
        assert(store.overrideLine(original,MarkerLineOverrides{true,2,MarkerLine::Dashed}));
        MarkerPresentation before;
        before.markers.append(MarkerProjection::fromBounds(original,"Cream",{40,1,160,15},{40,1,160,15},1));
        auto after=before;
        after.markers[0].anchor=moved;
        MarkerMove drag(store);
        drag.begin(before,before.markers[0]);
        drag.release();
        drag.project(after);
        assert(store.find(moved) && !store.find(original));
        drag.followHistory(after,true);
        drag.project(after);
        assert(store.find(moved) && !store.find(original));
        drag.project(before);
        assert(store.find(original)->paint==gradient && store.find(original)->line.thickness==2);
        assert(!store.find(moved));
        drag.followHistory(before,false);
        drag.project(after);
        MarkerPaintStore reopened(temp.path());
        assert(reopened.find(moved)->paint==gradient && !reopened.find(original));
        const auto token=drag.followHistory(after,true);
        auto unrelated=before;
        unrelated.markers[0].native="Blue";
        drag.project(unrelated);
        drag.expire(token);
        assert(store.find(moved) && !store.find(original));
    }
    QMenu context;
    MarkerLineMenu::individual(context,store,ruler,"Blue",true);
    rows=context.actions().first()->menu()->actions();
    rows[0]->menu()->actions()[2]->trigger();
    rows[2]->menu()->actions()[3]->trigger();
    rows[3]->menu()->actions()[1]->trigger();
    rows[4]->menu()->actions()[2]->trigger();
    context.findChild<QSlider *>("openGateDurationTintOpacity")->setValue(35);
    MarkerPaintStore restored(temp.path());
    const auto *saved=restored.find(ruler,"Blue");
    assert(saved && saved->paint==gradient && !restored.find(ruler,"Green"));
    const auto override=saved->line.resolve(defaults);
    assert(!override.visible && override.thickness==3 && override.style==MarkerLine::Dotted);
    assert(override.layer==MarkerLine::BehindClips && !override.tint && override.opacity==35);
    assert(restored.find(clip)->line.resolve(defaults).visible);
    rows.last()->trigger();
    assert(store.find(ruler)->line.json().isEmpty());
    QWidget surface;
    surface.resize(1440,850);
    MarkerPaintAudit audit(&surface);
    MarkerPaintLayer layer(&surface,store,&audit);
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
    audit.request(ruler);
    layer.present(frame,true);
    assert(audit.matches(ruler));
    draw();
    assert(!audit.matches(ruler));
    assert(image.pixelColor(50,3).red()>180 && image.pixelColor(50,12).blue()>170);
    assert(image.pixelColor(50,19).alpha()>0);
    assert(image.pixelColor(50,30).alpha()==0 && image.pixelColor(100,55).alpha()==0);
    assert(display->setMarkerLine({true,5,MarkerLine::Solid}).isEmpty());
    layer.present(frame,true);
    draw();
    assert(image.pixelColor(50,210).alpha()==255 && image.pixelColor(50,810).blue()>230);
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
    {
        MarkerProjection old{{ruler.timeline,{},115},{},{}};
        old.duration=old.visibleDuration=QRectF(110,1,230,16);
        old.swatch=QColor("#43dc00");
        frame.markers={old};
        MarkerLine line;
        line.visible=true;
        line.tint=true;
        line.opacity=25;
        assert(display->setMarkerLine(line).isEmpty());
        layer.present(frame,true);
        draw();
        assert(image.pixelColor(110,80).green()>210 && image.pixelColor(340,80).green()>210);
        assert(image.pixelColor(210,80).green()>210 && image.pixelColor(210,80).alpha()==64);
        QImage range(400,24,QImage::Format_ARGB32_Premultiplied);
        range.fill(Qt::transparent);
        QPainter p(&range);
        MarkerPaint renderer;
        renderer.glyph(p,gradient,old.span(),false);
        p.end();
        assert(range.pixelColor(106,5).alpha()>200 && range.pixelColor(344,5).alpha()>200);
        assert(range.pixelColor(200,2).alpha()==0 && range.pixelColor(200,8).alpha()>0);
        assert(range.pixelColor(103,16).alpha()==0 && range.pixelColor(347,16).alpha()==0);
        frame=original;
        assert(display->setMarkerLine({true,1,MarkerLine::Solid}).isEmpty());
    }
    auto horizontal=gradient;
    horizontal.angle=90;
    frame.markers[0].duration=QRectF(44,1,400,15);
    frame.markers[0].visibleDuration=frame.markers[0].duration;
    layer.present(frame);
    layer.preview(ruler,&horizontal);
    draw();
    assert(image.pixelColor(60,7).red()>230 && image.pixelColor(430,7).blue()>230);
    assert(image.pixelColor(44,20).red()>230 && image.pixelColor(444,810).blue()>230);
    assert(image.pixelColor(244,80).alpha()==0);
    const auto unselected=image.copy();
    layer.selectRuler(ruler.timeline,{ruler.frame});
    assert(layer.current().markers.first().selected);
    image.fill(Qt::transparent);
    layer.render(&image,layer.mask().boundingRect().topLeft(),layer.mask(),QWidget::DrawChildren);
    assert(image.copy(34,1,16,15)!=unselected.copy(34,1,16,15));
    assert(image.copy(70,1,350,15)==unselected.copy(70,1,350,15));
    layer.selectRuler(ruler.timeline,{});
    assert(!layer.current().markers.first().selected);
    frame.scrollbars=QRect(437,0,16,840);
    layer.present(frame);
    layer.selectRuler(ruler.timeline,{ruler.frame});
    layer.movePlayhead(QRect(210,0,3,840));
    assert(layer.mask().intersected(frame.scrollbars).isEmpty());
    frame.scrollbars={};
    frame.markers[0].text={"00:00:10:00","Name","Notes"};
    frame.tracks.setLeft(150);
    layer.present(frame,true);
    assert(!layer.mask().contains(QPoint(80,7)));
    assert(!layer.markerAt(layer.mapToGlobal({80,7})));
    frame.tracks=original.tracks;
    layer.present(frame,true);
    draw();
    const auto nameFirst=image.copy(frame.markers[0].labelBounds().toAlignedRect());
    layer.setPreviewOrder(preview.notesFirst());
    layer.present(frame,true);
    draw();
    assert(nameFirst!=image.copy(frame.markers[0].labelBounds().toAlignedRect()));
    frame.markers[0].text={};
    auto rangeStyle=display->markerLine();
    rangeStyle.tint=true;
    assert(rangeStyle.opacity==15 && display->setMarkerLine(rangeStyle).isEmpty());
    layer.present(frame,true);
    draw();
    assert(qAbs(image.pixelColor(244,80).alpha()-38)<=1);
    {
        // A managed canvas can reuse the old playhead column for a
        // different part of a gradient after successive zoom changes.
        QWidget surface;
        surface.resize(800,480);
        MarkerPaintLayer overlay(&surface,store,nullptr,MarkerPaintLayer::CursorClip::PaintOnly);
        MarkerPresentation zoom;
        zoom.tracks={260,41,540,420};
        zoom.clips=QRect(260,180,540,110);
        zoom.markers={MarkerProjection::fromBounds(ruler,"Blue",{300,23,200,18},{300,23,200,18},1.)};
        zoom.markers.first().text.name="Marker 2";
        zoom.playhead=QRect(377,0,4,480);
        overlay.present(zoom);
        const auto mask=overlay.mask();
        assert(mask.contains(QPoint(378,80)));
        overlay.movePlayhead(QRect(600,0,4,480));
        assert(overlay.mask()==mask);
        QImage pixels(1600,960,QImage::Format_ARGB32_Premultiplied);
        pixels.setDevicePixelRatio(2);
        for(int i=0;i<12;++i) {
            auto &marker=zoom.markers.first();
            marker.duration.setWidth(320+i*7);
            marker.visibleDuration=marker.duration;
            zoom.playhead=QRect(560+i*3,0,4,480);
            overlay.present(zoom);
            pixels.fill(Qt::transparent);
            overlay.render(&pixels,overlay.mask().boundingRect().topLeft(),overlay.mask(),QWidget::DrawChildren);
            for(int x=754;x<762;++x) {
                assert(pixels.pixelColor(x,160).alpha()>0 && pixels.pixelColor(x,800).alpha()>0);
                assert(pixels.pixelColor(x,440).alpha()==0);
            }
            assert(pixels.pixelColor(zoom.playhead.boundingRect().x()*2+2,160).alpha()==0);
        }
    }
    auto reverse=horizontal;
    reverse.angle=270;
    layer.preview(ruler,&reverse);
    draw();
    assert(image.pixelColor(44,80).blue()>230 && image.pixelColor(45,80).blue()>230);
    assert(image.pixelColor(444,80).red()>230 && image.pixelColor(443,80).red()>230);
    layer.preview(ruler,&horizontal);
    draw();
    assert(image.pixelColor(60,210).alpha()==0 && image.pixelColor(68,80).alpha()==0);
    assert(image.pixelColor(44,210).alpha()==255);
    frame.playhead=QRect(42,0,5,850);
    draw();
    assert(image.pixelColor(44,80).alpha()==0);
    MarkerLineOverrides overrides;
    overrides.layer=MarkerLine::AbovePlayhead;
    overrides.opacity=30;
    assert(store.overrideLine(ruler,overrides));
    layer.present(frame,true);
    draw();
    assert(image.pixelColor(44,80).red()==255 && qAbs(image.pixelColor(244,80).alpha()-77)<=1);
    overrides.layer=MarkerLine::BehindClips;
    assert(store.overrideLine(ruler,overrides));
    layer.present(frame,true);
    draw();
    assert(image.pixelColor(44,210).alpha()==0 && image.pixelColor(44,80).alpha()==0);
    assert(store.overrideLine(ruler,{}));
    frame.playhead=original.playhead;
    assert(display->setMarkerLine({true,1,MarkerLine::Solid}).isEmpty());
    layer.present(frame,true);
    draw();
    const auto middle=image.pixelColor(244,7);
    frame.markers[0].head={};
    frame.markers[0].duration.translate(-200,0);
    frame.markers[0].visibleDuration=QRectF(40,1,204,15);
    draw();
    assert(image.pixelColor(44,7)==middle && image.pixelColor(20,7).alpha()==0);
    assert(image.pixelColor(0,700).alpha()==0);
    assert(image.pixelColor(244,700).blue()==255 && image.pixelColor(40,700).alpha()==0);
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
    for(const auto scale:{.7,1.,2.,3.}) {
        const auto point=MarkerProjection::fromBounds(ruler,{},QRectF(44*scale,scale,12*scale,15*scale),
                                                       QRect(0,0,1440,100),scale);
        assert(point.duration.isEmpty() && point.head.center().x()==50*scale);
        const auto range=MarkerProjection::fromBounds(ruler,"Blue",QRectF(44*scale,scale,140*scale,15*scale),
                                                       QRect(0,0,1440,100),scale);
        assert(range.duration.width()==140*scale && !range.head.isEmpty());
        frame.markers[0]=point;
        draw();
        assert(layer.markerAt(layer.mapToGlobal(point.head.center().toPoint())));
        assert(image.pixelColor(qRound(50*scale),17).alpha()>0);
    }
    frame.markers[0]=*clicked;
    QMenu nativeMenu;
    MarkerLineMenu::individual(nativeMenu,store,ruler,"Blue");
    nativeMenu.actions().first()->menu()->actions()[1]->menu()->actions()[4]->trigger();
    assert(store.find(ruler)->line.thickness==4);
    ColorPalette palette(temp.filePath("Colors.json"));
    solid.id="solid";
    solid.name="Solid";
    assert(palette.replace({{{"custom","Custom"}},{gradient,solid}}).isEmpty());
    MarkerColorMenu colors(&nativeMenu);
    qputenv("OPENGATE_MARKER_DIALOG_FILE",temp.filePath("MarkerDialog.json").toUtf8());
    ColorPalette dialogPalette(temp.filePath("MarkerColors.json"));
    auto many=palette.state();
    for(int i=0;i<24;++i) {
        auto copy=solid;
        copy.id="solid-"+QString::number(i);
        copy.name=copy.id;
        many.presets.append(copy);
    }
    assert(dialogPalette.replace(many).isEmpty());
    for(const auto action:{"Cancel","Remove","Done"}) {
        QDialog dialog;
        dialog.setObjectName("UiTagNote");
        QLineEdit name(&dialog);
        name.setObjectName("m_MarkerNameValueEdit");
        QWidget footer(&dialog);
        footer.setObjectName("framePopupBtns");
        footer.setGeometry(0,40,423,40);
        QPushButton remove("Remove Marker",&footer),done("Done",&footer);
        remove.setObjectName("m_DeleteButton");
        done.setObjectName("btnDone");
        remove.setGeometry(20,10,145,24);
        done.setGeometry(258,10,145,24);
        dialog.setFixedSize(423,100);
        dialog.show();
        int commits=0;
        NativeMarkerDialog::attach(dialog,dialogPalette,"solid",[&](const ColorPreset &paint){
            assert(paint==gradient);
            ++commits;
        });
        QApplication::processEvents();
        auto *strip=dialog.findChild<QScrollArea *>("openGateMarkerPalette");
        assert(strip && strip->isVisible() && !strip->geometry().intersects(footer.geometry()));
        assert(strip->findChildren<QToolButton *>().size()==26);
        auto *first=strip->findChild<QToolButton *>("openGateMarkerSwatch_solid");
        auto *last=strip->findChild<QToolButton *>("openGateMarkerSwatch_solid-23");
        assert(first && first->isChecked() && last);
        if(QString(action)=="Cancel") {
            assert(last->y()>first->y());
            dialog.resize(680,220);
            QApplication::processEvents();
        } else assert(dialog.size()==QSize(680,220));
        assert(last->y()==first->y());
        strip->findChild<QToolButton *>("openGateMarkerSwatch_sunset")->click();
        assert(commits==0);
        if(QString(action)=="Done")done.click();
        else if(QString(action)=="Remove")remove.click();
        dialog.reject();
        assert(commits==(QString(action)=="Done"?1:0));
    }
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
    QMenu markers("Markers");
    QMenu flags("Flags");
    for(const auto &entry:MarkerColorCommands::stock()) {
        markers.addAction(entry.first);
        flags.addAction(entry.first);
    }
    colors.prepareAdd(markers,palette,place);
    colors.prepareAdd(flags,palette,place);
    assert(markers.actions().size()>16 && flags.actions().size()==16);
    QMenu unrelated("Clip Color");
    unrelated.addAction("Blue");
    unrelated.addAction("Green");
    colors.prepareAdd(unrelated,palette,place);
    assert(unrelated.actions().size()==2);
    bool current=true;
    colors.prepare(nativeMenu,palette,store,*clicked,[&]{return current;});
    auto *menu=nativeMenu.actions().last()->menu();
    int stockCount=0;
    for(auto *action:menu->actions())if(action->objectName().startsWith("openGateMarkerStock_"))++stockCount;
    assert(stockCount==16);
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
