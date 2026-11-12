// SPDX-License-Identifier: MIT
#pragma once
namespace OpenGateTest {
class TearOffFirstShow : public QObject {
public:
    QRect frame;
protected:
    bool eventFilter(QObject *object,QEvent *event) override {
        if(event->type()==QEvent::Show && frame.isNull())
            if(auto widget=qobject_cast<QWidget *>(object))frame=widget->frameGeometry();
        return false;
    }
};
template<class Check,class Settle>
void checkTearOffGesture(QWidget *cell,Unbound::WorkspaceFloatingHost *host,Check check,Settle settle) {
    auto title=cell?cell->findChild<QLabel *>("unboundGroupHeader"):nullptr;
    check(title,"tear-off continuity exposes actual title gesture");
    if(title) {
        const QPoint start(12,12),delta(35,10);
        const QRect expected(cell->mapToGlobal(QPoint())+delta,cell->size());
        const auto pointer=title->mapToGlobal(start+delta);
        TearOffFirstShow first;host->installEventFilter(&first);
        QMouseEvent down(QEvent::MouseButtonPress,start,title->mapToGlobal(start),Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
        QMouseEvent move(QEvent::MouseMove,start+delta,pointer,Qt::NoButton,Qt::LeftButton,Qt::NoModifier);
        QApplication::sendEvent(title,&down);QApplication::sendEvent(title,&move);settle(100);
        if(first.frame!=expected || host->frameGeometry()!=expected)qWarning()<<"tearoff frames expected/first/final"<<expected<<first.frame<<host->frameGeometry();
        check(first.frame==expected,"first floating presentation preserves panel size and original grab point");
        check(host->frameGeometry()==expected,"tear-off does not correct placement after showing the host");
        QMouseEvent release(QEvent::MouseButtonRelease,host->mapFromGlobal(pointer),pointer,Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
        QApplication::sendEvent(host,&release);host->removeEventFilter(&first);
    }
 }
template<class Check,class Settle>
void tearOffContinuityChecks(QWidget *main,QWidget *page,QWidget *panel,Check check,Settle settle) {
    Unbound::ManagedPanelSession session;
    check(session.undock(panel,page,"Panel").isEmpty(),"tear-off continuity prepares retained session");
    auto host=dynamic_cast<Unbound::WorkspaceFloatingHost *>(session.window());
    if(!host)return;
    host->setGeometry(800,600,450,250);
    const auto id=panel->objectName();
    Unbound::NativeWorkspaceBinding binding(main);binding.registerPanel(id,&session);
    check(binding.dock(page,{{id,&session}},{{"panel",id}},Unbound::nativeRemainderId(),Qt::Horizontal,false).isEmpty(),
        "tear-off continuity mounts existing native panel");settle(100);
    auto cell=page->findChild<QWidget *>("unboundGroupCell_"+id);
    checkTearOffGesture(cell,host,check,settle);
    check(session.floating()&&!binding.contains(id),"title gesture transfers the existing panel");
    binding.release(true);session.dock();
}
template<class Check,class Settle>
void floatingTearOffContinuityChecks(QWidget *page,QWidget *firstPanel,QWidget *secondPanel,Check check,Settle settle) {
    Unbound::ManagedPanelSession first,second;
    check(first.undock(firstPanel,page,"First").isEmpty() && second.undock(secondPanel,page,"Second").isEmpty(),
        "floating-group continuity prepares retained panels");
    auto host=dynamic_cast<Unbound::WorkspaceFloatingHost *>(first.window());
    if(!host)return;
    host->setGeometry(800,600,450,250);
    Unbound::PanelGroup group(page);
    check(group.join(&first,&second,Qt::Horizontal,QRect(100,100,1000,600)).isEmpty(),"floating-group continuity joins existing sessions");
    settle(100);
    auto cell=group.window()?group.window()->findChild<QWidget *>("unboundGroupCell_"+firstPanel->objectName()):nullptr;
    checkTearOffGesture(cell?cell->parentWidget():nullptr,host,check,settle);
    check(first.floating()&&!first.grouped(),"floating-group title transfers existing panel");
    group.dissolve(true);first.dock();second.dock();
}

}
