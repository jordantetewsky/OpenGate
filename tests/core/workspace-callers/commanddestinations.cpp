// SPDX-License-Identifier: MIT
#include <QApplication>
#include <QLabel>
#include <QTemporaryDir>
#include <cstdio>
#include "../../../src/core/nativecommanddestinations.h"
int main(int argc,char **argv) {
    QApplication app(argc,argv);QTemporaryDir logs;qputenv("UNBOUND_DIAGNOSTICS_DIR",logs.path().toUtf8());
    int failures=0;auto check=[&](bool ok,const char *why){if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",why);}};
    auto turn=[] {for(int i=0;i<8;++i)QApplication::processEvents();};
    QWidget main;main.setAttribute(Qt::WA_DontShowOnScreen);QMenu native(&main);
    auto match=native.addAction("&Match Frame\tF");match->setObjectName("timelineMatchFrame");match->setShortcut(QKeySequence("F"));
    auto find=native.addAction("Find in Media Pool");find->setObjectName("clipFindClipInMediaPool");
    auto reverse=native.addAction("Reverse Match Frame");
    auto stabilize=native.addAction("OpenGate - Edit - Stabilize");stabilize->setObjectName("workspaceWIPlugins_0");
    const auto menuOrder=native.actions();const auto hosts=match->associatedWidgets();const auto shortcuts=match->shortcuts();
    int nativeCalls=0;for(auto action:native.actions())QObject::connect(action,&QAction::triggered,[&]{++nativeCalls;});
    bool managed=true;QStringList revealed;
    Unbound::NativeCommandDestinations destinations(nullptr);destinations.managed=[&]{return managed;};
    destinations.reveal=[&](const QString &id){revealed.append(id);};turn();
    match->trigger();check(nativeCalls==1&&revealed.isEmpty(),"native command runs once before queued presentation");turn();
    check(revealed==QStringList{"widgetEditSourcePlayer"}&&nativeCalls==1,"Match Frame reveals Source without replaying native command");
    find->trigger();reverse->trigger();turn();
    check(revealed==QStringList{"widgetEditSourcePlayer","frameEditPageMediaPool","frameConformTimelines"}&&nativeCalls==3,"Find and reverse Match Frame have their explicit destinations");
    const int before= revealed.size();stabilize->trigger();turn();
    check(nativeCalls==4&&revealed.size()==before,"Stabilize runs without any panel reveal");
    match->trigger();managed=false;turn();check(revealed.size()==before,"queued reveal cancels after leaving OpenGate");
    match->trigger();turn();check(revealed.size()==before,"Original Resolve UI keeps native command behavior");managed=true;
    auto late=native.addAction("Find in Media Pool");late->trigger();turn();
    check(revealed.last()=="frameEditPageMediaPool"&&revealed.size()==before+1,"late native context actions are observed before their first activation");
    auto custom=new QWidgetAction(&native);auto row=new QLabel("Match Frame");custom->setDefaultWidget(row);native.addAction(custom);custom->trigger();turn();
    check(revealed.last()=="widgetEditSourcePlayer"&&revealed.size()==before+2,"blank custom native rows use existing semantic command text");
    QMenu owned;owned.setProperty("unboundOwnMenu",true);auto impostor=owned.addAction("Find in Media Pool");impostor->trigger();turn();
    check(revealed.size()==before+2,"OpenGate-owned presentation actions cannot masquerade as navigation");
    check(native.actions().mid(0,4)==menuOrder&&match->associatedWidgets()==hosts&&match->shortcuts()==shortcuts,"native action order, hosts and remapped shortcut remain unchanged");
    std::printf("native command destinations failures=%d\n",failures);return failures?1:0;
}
