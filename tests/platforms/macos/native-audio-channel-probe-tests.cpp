// SPDX-License-Identifier: MIT
#include <QApplication>
#include <QTemporaryDir>
#include <cstdio>
#include "../../../src/core/nativeaudiochannelprobe.h"
int main(int argc,char **argv) {
 QApplication app(argc,argv);QTemporaryDir dir;qputenv("UNBOUND_DIAGNOSTICS_DIR",dir.path().toUtf8());
 int calls=0,failures=0;
 QMenu root;auto channels=root.addMenu("Audio Channel");
 auto first=channels->addAction("1 - MixL");first->setData(1);first->setCheckable(true);first->setChecked(true);
 QObject::connect(first,&QAction::triggered,[&]{++calls;});
 auto second=channels->addAction("2 - MixR");second->setData(2);
 const auto geometry=root.geometry();const auto owners=first->associatedWidgets();
 Unbound::NativeAudioChannelProbe probe(nullptr);
 QMenu unrelated;unrelated.addAction("Audio Channel");probe.inspectShownMenu(&unrelated);
 root.setProperty("unboundOwnMenu",true);probe.inspectShownMenu(&root);root.setProperty("unboundOwnMenu",false);
 probe.inspectShownMenu(&root);probe.inspectShownMenu(channels);
 if(calls || !first->isChecked() || root.isVisible() || root.geometry()!=geometry || owners!=first->associatedWidgets())++failures;
 first->trigger();if(calls!=1)++failures;
 Unbound::flushDiagnostics();QFile f(dir.path()+"/events.jsonl");f.open(QIODevice::ReadOnly);auto bytes=f.readAll();
 if(bytes.count("audio.native-menu.inventory")!=2 || bytes.count("audio.native-menu.triggered")!=1)++failures;
 for(int i=0;i<100;++i)probe.inspectShownMenu(&root);
 Unbound::flushDiagnostics();f.seek(0);bytes=f.readAll();if(bytes.count("audio.native-menu.inventory")!=32)++failures;
 std::printf("native audio probe failures=%d\n",failures);return failures?1:0;
}
