// SPDX-License-Identifier: MIT
#include <QApplication>
#include <QTemporaryDir>
#include <QVBoxLayout>
#include <QLabel>
#include <cstdio>
#include "panelsession.h"
#include "nativepaneldrag.h"
#include "latencystats.h"
#include <QElapsedTimer>

class PresentationObserver : public QObject {
public:
    QRect firstFrame;
    bool eventFilter(QObject *object,QEvent *event) override {
        auto widget=qobject_cast<QWidget *>(object);
        if (event->type()==QEvent::Show && dynamic_cast<Unbound::WorkspaceFloatingHost *>(widget) && firstFrame.isNull())
            firstFrame=widget->frameGeometry();
        return false;
    }
};
int main(int argc,char **argv) {
    const auto foreground=Unbound::nativeFrontmostProcessForTest();
    QApplication app(argc,argv);QTemporaryDir files;
    qputenv("UNBOUND_DIAGNOSTICS_DIR",files.path().toUtf8());
    qputenv("UNBOUND_TEST_HIDDEN_HOSTS","1");
    PresentationObserver observer;app.installEventFilter(&observer);
    int failures=0;
    Unbound::LatencyStats handoff;
    auto check=[&](bool ok,const char *why){if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",why);}};
    for(bool outside:{false,true}) for(bool contents:{false,true}) for(auto chrome:{Unbound::WindowChrome::Standard,Unbound::WindowChrome::Hidden}) {
        QWidget main;main.setAttribute(Qt::WA_DontShowOnScreen);main.setGeometry(100,100,700,400);
        auto page=new QWidget(&main);page->setGeometry(main.rect());
        auto layout=new QVBoxLayout(page);auto panel=new QWidget(page);panel->setObjectName("fixturePanel");layout->addWidget(panel);
        auto inner=new QVBoxLayout(panel);inner->addWidget(new QLabel("Native content",panel));
        main.show();page->show();app.processEvents();
        Unbound::ManagedPanelSession session;session.setConstrained(false);session.setChrome(chrome);
        Unbound::NativePanelDrag drag(nullptr);
        const auto pointer=QCursor::pos();
        const QRect original(pointer-QPoint(173,59),QSize(320,210));
        const QPoint press=pointer-(outside?QPoint(495,237):QPoint(95,37));
        const QRect expected=outside?QRect(pointer,original.size()):original.translated(pointer-press);
        QElapsedTimer clock;
        clock.start();
        drag.begin("fixture",original,press);
        bool preparedBeforeShow=false;
        session.prepareFloating=[&](Unbound::WorkspaceFloatingHost *host){preparedBeforeShow=!host->isVisible();drag.prepare("fixture",host);};
        observer.firstFrame={};
        const auto error=contents?session.undockContents(panel,page,"Fixture"):session.undock(panel,page,"Fixture");
        handoff.add(clock.nsecsElapsed());
        check(error.isEmpty(),"native source transfers to a floating host");
        auto host=static_cast<Unbound::WorkspaceFloatingHost *>(session.window());
        if(!preparedBeforeShow || observer.firstFrame.topLeft()!=expected.topLeft())std::fprintf(stderr,"chrome=%d before=%d first=%d,%d expected=%d,%d final=%d,%d\n",int(chrome),preparedBeforeShow,observer.firstFrame.x(),observer.firstFrame.y(),expected.x(),expected.y(),host->frameGeometry().x(),host->frameGeometry().y());
        check(preparedBeforeShow && observer.firstFrame.topLeft()==expected.topLeft(),"first visible frame preserves an internal grab point or anchors an external control at the panel edge");
        const auto placed=host->geometry();
        drag.prepare("another-panel",host);
        check(host->geometry()==placed,"another panel's readiness cannot move the pending gesture");
        QKeyEvent escape(QEvent::KeyPress,Qt::Key_Escape,Qt::NoModifier);QApplication::sendEvent(host,&escape);
        host->move(400,300);const auto cancelled=host->geometry();drag.prepare("fixture",host);
        check(!drag.waiting() && host->geometry()==cancelled,"cancelled gestures cannot reposition a later host");
        check(session.dock().isEmpty() && panel->parentWidget()==page,"presentation hook preserves native owner restoration");
    }
    check(Unbound::nativeFrontmostProcessForTest()==foreground,"hidden presentation checks preserve the foreground application");
    std::printf("Hidden host transfer, 8 cases, median %.3f ms, max %.3f ms\n",
                handoff.summary()["p50_ms"].toDouble(),handoff.summary()["max_ms"].toDouble());
    if(!failures)std::puts("PASS: native tear-off first presentation, grab anchor, cancellation and native return");
    return failures?1:0;
}
