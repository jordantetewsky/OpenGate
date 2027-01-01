// SPDX-License-Identifier: MIT
#include <QApplication>
#include <QTemporaryDir>
#include <cstdio>
#include "floatinghost.h"

// Exercise the production drag owner without displaying test windows or moving
// the user's pointer. Window-order substitution covers overlap deterministically.
class HiddenDragWindows : public QObject {
    bool eventFilter(QObject *object,QEvent *event) override {
        if(event->type()==QEvent::Polish)
            if(auto widget=qobject_cast<QWidget *>(object))
                if(widget->isWindow())widget->setAttribute(Qt::WA_DontShowOnScreen);
        return false;
    }
};
int main(int argc,char **argv) {
    const auto foreground=Unbound::nativeFrontmostProcessForTest();
    QApplication app(argc,argv);HiddenDragWindows hidden;app.installEventFilter(&hidden);
    QTemporaryDir files;qputenv("UNBOUND_DIAGNOSTICS_DIR",files.path().toUtf8());
    int failures=0;
    const auto check=[&](bool passed,const char *why){if(!passed){++failures;std::fprintf(stderr,"FAIL: %s\n",why);}};
    QWidget target;target.setObjectName("unboundFloating_target");target.setGeometry(100,100,400,300);target.show();
    Unbound::WorkspaceFloatingHost moving;moving.setObjectName("unboundFloating_source");moving.setGeometry(650,100,250,200);moving.show();
    QWidget title(&target);title.setGeometry(0,0,400,28);title.show();
    Unbound::registerDockTitle(&target,&title);
    const QPoint inside=title.mapToGlobal(title.rect().center());
    const QPoint body=target.mapToGlobal(QPoint(80,80));
    const QPoint center=target.mapToGlobal(target.rect().center());
    const QPoint outside(1200,850);
    int queries=0;
    QList<qint64> order;
    const auto ordered=[&]{++queries;return order;};
    check(Unbound::resolveDockDestination(&moving,inside,{},ordered).surface==&target && queries==0,
        "a single destination does not synchronously query the system window stack");
    check(!Unbound::resolveDockDestination(&moving,outside,{},ordered).surface && queries==0,
        "free movement does not query the window stack");
    QWidget blocker;blocker.setGeometry(target.geometry());blocker.show();
    const auto blockerId=Unbound::nativeWindowNumber(&blocker),targetId=Unbound::nativeWindowNumber(&target);
    order={blockerId,targetId};
    for (int i=0;i<120;++i)
        check(!Unbound::resolveDockDestination(&moving,body+QPoint(i%20,0),{},ordered).surface,
            "overlapping neutral panel content remains free movement");
    check(queries==0,"neutral movement does not query the system window stack even with overlapping windows");
    check(!Unbound::resolveDockDestination(&moving,inside,{},ordered).surface && queries==1,
        "an overlapping non-dockable window blocks a destination behind it");
    order={targetId,blockerId};
    check(Unbound::resolveDockDestination(&moving,inside,{},ordered).surface==&target && queries==2,
        "changed overlap order is resolved freshly without a cache");
    const auto edgePoint=target.frameGeometry().topLeft()+QPoint(26,150);
    check(!Unbound::resolveDockDestination(&moving,edgePoint,{},ordered).surface && queries==2,
        "a new drag does not acquire the edge retention band");
    const auto retained=Unbound::resolveDockDestination(&moving,edgePoint,{},ordered,&target,Unbound::DropPlacement::Left);
    check(retained.surface==&target && retained.drop.placement==Unbound::DropPlacement::Left && queries==3,
        "an existing edge preview retains its small hysteresis band and live occlusion check");
    blocker.hide();
    int attachments=0;QWidget *attached=nullptr;
    moving.attachRequested=[&](QWidget *surface,Qt::Edge){++attachments;attached=surface;};
    const auto send=[&](QEvent::Type type,QPoint point,Qt::MouseButtons buttons,Qt::KeyboardModifiers modifiers=Qt::NoModifier){
        QMouseEvent event(type,moving.mapFromGlobal(point),point,
            type==QEvent::MouseButtonRelease?Qt::LeftButton:Qt::NoButton,buttons,modifiers);
        QApplication::sendEvent(&moving,&event);
    };
    const auto beginOnly=[&]{moving.setGeometry(650,100,250,200);moving.beginPointerDrag(moving.mapToGlobal(QPoint(80,12)),true);};
    const auto begin=[&]{beginOnly();send(QEvent::MouseMove,inside,Qt::LeftButton);};
    beginOnly();send(QEvent::MouseButtonRelease,inside,Qt::NoButton);QApplication::processEvents();
    check(attachments==0,"release cannot discover and commit an unpreviewed target");
    beginOnly();send(QEvent::MouseMove,body,Qt::LeftButton);send(QEvent::MouseButtonRelease,body,Qt::NoButton);QApplication::processEvents();
    check(attachments==0,"quick tear-off over panel content floats without a hold or modifier");
    moving.beginPointerDrag(inside,true);send(QEvent::MouseMove,inside+QPoint(8,0),Qt::LeftButton);
    send(QEvent::MouseButtonRelease,inside+QPoint(8,0),Qt::NoButton);QApplication::processEvents();
    check(attachments==0,"initial title region cannot immediately recapture a torn-off tab");
    begin();
    auto preview=moving.findChild<QWidget *>("unboundSnapPreview");
    check(preview && preview->isVisible() && attachments==0,
        "hovering displays a preview without committing a dock");
    send(QEvent::MouseMove,outside,Qt::NoButton);QApplication::processEvents();
    check(attachments==0 && QWidget::mouseGrabber()!=&moving && (!preview || !preview->isVisible()),
        "losing the button flag clears capture and preview without committing the stale target");
    begin();send(QEvent::MouseButtonRelease,outside,Qt::NoButton);QApplication::processEvents();
    check(attachments==0,"releasing outside the previous preview leaves the panel floating");
    begin();send(QEvent::MouseButtonRelease,inside,Qt::NoButton,Qt::AltModifier);QApplication::processEvents();
    check(attachments==0,"Option at release bypasses docking");
    begin();send(QEvent::MouseButtonRelease,target.mapToGlobal(QPoint(399,150)),Qt::NoButton);QApplication::processEvents();
    check(attachments==0,"release over a different edge cannot silently replace the previewed tab target");
    const auto tabPoint=target.mapToGlobal(QPoint(200,120));
    beginOnly();
    send(QEvent::MouseMove,tabPoint,Qt::LeftButton);
    check(preview->isVisible(),"the initial content area offers a tab preview");
    title.resize(400,150);
    send(QEvent::MouseMove,tabPoint,Qt::LeftButton);
    check(!preview->isVisible(),"resizing the header invalidates the previous tab region");
    title.resize(400,28);
    send(QEvent::MouseMove,tabPoint,Qt::LeftButton);
    check(preview->isVisible(),"the same drag recognizes the restored tab region");
    title.resize(400,150);
    send(QEvent::MouseButtonRelease,tabPoint,Qt::NoButton);
    QApplication::processEvents();
    check(attachments==0,"release rechecks the current header geometry");
    title.resize(400,28);
    moving.beginPointerDrag(inside,true);send(QEvent::MouseMove,body,Qt::LeftButton);send(QEvent::MouseMove,inside,Qt::LeftButton);
    send(QEvent::MouseButtonRelease,inside,Qt::NoButton);QApplication::processEvents();
    check(attachments==1 && attached==&target,"an actual release commits the current destination exactly once");
    send(QEvent::MouseButtonRelease,inside,Qt::NoButton);QApplication::processEvents();
    check(attachments==1,"duplicate release delivery cannot dock twice");
    moving.beginPointerDrag(center,true);send(QEvent::MouseMove,center+QPoint(8,0),Qt::LeftButton);
    send(QEvent::MouseButtonRelease,center+QPoint(8,0),Qt::NoButton);QApplication::processEvents();
    check(attachments==1,"a newly detached panel is not recaptured by the center target beneath its starting point");
    moving.beginPointerDrag(center,true);send(QEvent::MouseMove,body,Qt::LeftButton);send(QEvent::MouseMove,center,Qt::LeftButton);
    send(QEvent::MouseButtonRelease,center,Qt::NoButton);QApplication::processEvents();
    check(attachments==2 && attached==&target,"leaving and deliberately returning to the center commits the tab destination once");
    check(Unbound::nativeFrontmostProcessForTest()==foreground,"drag checks preserve the user's foreground app");
    if(!failures)std::puts("PASS: drag previews, release-only docking and live overlap resolution");
    return failures?1:0;
}
