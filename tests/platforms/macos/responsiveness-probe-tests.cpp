// SPDX-License-Identifier: MIT
#include <QApplication>
#include <QTemporaryDir>
#include <QImage>
#include <cstdio>
#include "responsiveness.h"
int main(int argc,char **argv) {
    QApplication app(argc,argv);QTemporaryDir files;
    qputenv("UNBOUND_DIAGNOSTICS_DIR",files.path().toUtf8());
    Unbound::ResponsivenessProbe probe(nullptr);
    int failures=0;
    const auto check=[&](bool pass,const char *why){if(!pass){++failures;std::fprintf(stderr,"FAIL: %s\n",why);}};
    for(const auto &name:QStringList{"UiMainWindow","unboundFloating_timeline"}) {
        QWidget window;window.setObjectName(name);window.setAttribute(Qt::WA_DontShowOnScreen);
        window.resize(200,150);window.show();QApplication::processEvents();probe.flush();
        QMouseEvent input(QEvent::MouseButtonPress,QPointF(20,20),window.mapToGlobal(QPoint(20,20)),Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
        QApplication::sendEvent(&window,&input);
        QImage image(window.size(),QImage::Format_ARGB32_Premultiplied);window.render(&image);
        probe.flush();Unbound::flushDiagnostics();
        QFile log(files.path()+"/events.jsonl");log.open(QIODevice::ReadOnly);
        QJsonObject last;
        for(const auto &line:log.readAll().split('\n')) {
            const auto record=QJsonDocument::fromJson(line).object();
            if(record["event"]=="ui.responsiveness")last=record;
        }
        check(last["input_to_paint_dispatch"].toObject()["count"].toInt()==1,
            "both docked and floating windows record input-to-paint dispatch");
        check(last["scope"].toString().contains("not GPU"),"dispatch timing is not reported as display presentation");
    }
    if(!failures)std::puts("PASS: docked and floating responsiveness coverage");
    return failures?1:0;
}
