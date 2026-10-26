#include <QApplication>
#include <QTemporaryDir>
#include <QVBoxLayout>
#include <QElapsedTimer>
#include <QThread>
#include "../workspacetestactivation.h"
#include <cstdio>
#include "panelsession.h"
class ShowRecorder : public QObject {
public:
    QList<bool> passive;
    bool eventFilter(QObject *o,QEvent *e) override {
        auto w=qobject_cast<QWidget *>(o);
        if(w && e->type()==QEvent::Show && w->isWindow() && w->objectName().startsWith("unboundFloating_"))
            passive.append(w->testAttribute(Qt::WA_ShowWithoutActivating));
        return false;
    }
};
int main(int argc,char **argv) {
    QApplication app(argc,argv);QTemporaryDir files;qputenv("UNBOUND_DIAGNOSTICS_DIR",files.path().toUtf8());qputenv("UNBOUND_TEST_HIDDEN_HOSTS","1");
    const bool displayed=qEnvironmentVariableIntValue("OPENGATE_TEST_DISPLAYED_RESTORE");
    if(displayed)qputenv("UNBOUND_TEST_HIDDEN_HOSTS","0");
    auto settle=[] {QElapsedTimer t;t.start();while(t.elapsed()<200){QApplication::processEvents();QThread::msleep(1);}};
    QWidget page;if(!displayed)page.setAttribute(Qt::WA_DontShowOnScreen);auto layout=new QVBoxLayout(&page);
    auto widget=new QWidget;widget->setObjectName("testPanel");widget->setLayout(new QVBoxLayout);widget->layout()->addWidget(new QLabel("native content"));layout->addWidget(widget);page.show();app.processEvents();
    ShowRecorder recorder;qApp->installEventFilter(&recorder);int failures=0;
    auto check=[&](bool ok,const char *why){if(!ok){++failures;std::fprintf(stderr,"FAIL: %s\n",why);}};
    using Session=Unbound::ManagedPanelSession;
    for(bool contents:{false,true})for(bool restoring:{false,true}) {
        if(displayed){Unbound::activateNativeWindowForTest(&page);settle();
            check(Unbound::nativeKeyWindowNumber()==Unbound::nativeWindowNumber(&page),"native baseline page is focused");}
        const auto originalKey=displayed?Unbound::nativeKeyWindowNumber():0;
        Session session;recorder.passive.clear();const auto policy=restoring?Session::InitialPresentation::Restore:Session::InitialPresentation::Interactive;
        const auto error=contents?session.undockContents(widget,&page,"Test",nullptr,policy):session.undock(widget,&page,"Test",false,false,nullptr,policy);
        check(error.isEmpty(),"both acquisition paths succeed");if(!error.isEmpty())continue;
        check(!recorder.passive.isEmpty()&&recorder.passive.first()==restoring,"initial Show receives explicit restoration activation policy");
        if(displayed){settle();const bool changed=Unbound::nativeKeyWindowNumber()!=originalKey;
            std::printf("contents=%d restoring=%d initial_key_changed=%d\n",contents,restoring,changed);
            if(restoring)check(!changed,"native key window is preserved during automatic initial show");}
        check(session.window()->isVisible()&&!session.hiddenByUser(),"restore retains visible initialized native content");
        check(!session.window()->testAttribute(Qt::WA_ShowWithoutActivating),"restore policy does not leak into later manual operations");
        session.setHiddenByUser(true);session.setHiddenByUser(false);
        check(session.window()->isVisible(),"explicit recall remains available");
        if(displayed){settle();check(Unbound::nativeKeyWindowNumber()==Unbound::nativeWindowNumber(session.window()),"explicit recall can activate its window");}
        check(session.dock().isEmpty()&&widget->parentWidget()==&page&&widget->layout(),"exact native owner and content layout restore");
    }
    qApp->removeEventFilter(&recorder);std::printf("failures=%d\n",failures);return failures?1:0;
}
