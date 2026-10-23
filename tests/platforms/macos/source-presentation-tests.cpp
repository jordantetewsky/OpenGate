// SPDX-License-Identifier: MIT
#include <QApplication>
#include <QLabel>
#include <QTemporaryDir>
#include <QVBoxLayout>
#include <cstdio>
#include "sourceplayerpresentation.h"
#include "panelsession.h"
#include <QElapsedTimer>
#include <QThread>
static void settle(int milliseconds=80) {
    QElapsedTimer elapsed; elapsed.start();
    while(elapsed.elapsed()<milliseconds) { QApplication::processEvents(); QThread::msleep(1); }
}
class NativeExpansionHide : public QObject {
public:
    explicit NativeExpansionHide(QWidget *source):source(source) { qApp->installEventFilter(this); }
    ~NativeExpansionHide() override { qApp->removeEventFilter(this); }
protected:
    bool eventFilter(QObject *object,QEvent *event) override {
        if(event->type()==QEvent::Show && object->objectName().startsWith("unboundFloating_expanded_")) source->hide();
        return false;
    }
private:
    QWidget *source;
};
int main(int argc,char **argv) {
    QApplication app(argc,argv); QTemporaryDir logs; qputenv("UNBOUND_DIAGNOSTICS_DIR",logs.path().toUtf8());
    int failures=0; auto check=[&](bool pass,const char *why) { if (!pass) { ++failures; std::fprintf(stderr,"FAIL: %s\n",why); } };
    QWidget host; host.setAttribute(Qt::WA_DontShowOnScreen); auto layout=new QVBoxLayout(&host);
    auto stack=new QStackedWidget(&host); stack->setObjectName("stackedEditSourceOfflinePlayers"); layout->addWidget(stack);
    auto source=new QLabel("Native source contents"); source->setObjectName("widgetEditSourcePlayer");
    auto offline=new QLabel("Offline source"); offline->setObjectName("widgetEditOfflinePlayer"); stack->addWidget(source); stack->addWidget(offline);
    stack->setCurrentWidget(source); host.show(); QApplication::processEvents(); source->hide();
    stack->hide(); stack->show(); QApplication::processEvents();
    check(stack->isVisible() && source->isHidden(),"outer stack can be visible while explicitly hidden selected contents remain blank");
    Unbound::reconcileSourcePlayerPresentation(stack,"fixture");
    check(source->isVisible() && stack->currentWidget()==source && offline->isHidden(),"repair reveals only existing selected source page without changing selection");
    stack->setCurrentWidget(offline); offline->hide(); Unbound::reconcileSourcePlayerPresentation(stack,"offline-fixture");
    check(offline->isVisible() && stack->currentWidget()==offline && source->isHidden(),"offline page stays selected and is revealed without loading a clip");
    host.hide(); offline->hide(); Unbound::reconcileSourcePlayerPresentation(stack,"hidden-door-fixture");
    check(offline->isHidden() && host.isHidden(),"hidden Source door is not reopened by reconciliation");
    QStackedWidget unrelated; unrelated.setObjectName("otherStack"); auto child=new QLabel("Other"); unrelated.addWidget(child); child->hide();
    Unbound::reconcileSourcePlayerPresentation(&unrelated,"unrelated-fixture"); check(child->isHidden(),"unrelated native stacks are untouched");
    {
        qputenv("UNBOUND_TEST_HIDDEN_HOSTS","1");
        QWidget main; main.setAttribute(Qt::WA_DontShowOnScreen); auto outer=new QVBoxLayout(&main);
        auto page=new QWidget(&main); outer->addWidget(page); auto native=new QVBoxLayout(page);
        auto sourceStack=new QStackedWidget(page); sourceStack->setObjectName("stackedEditSourceOfflinePlayers"); native->addWidget(sourceStack);
        auto sourcePage=new QLabel("Source fixture"); sourcePage->setObjectName("widgetEditSourcePlayer");
        auto offlinePage=new QLabel("Offline fixture"); sourceStack->addWidget(sourcePage); sourceStack->addWidget(offlinePage);
        main.resize(900,600); main.show(); settle();
        Unbound::ManagedPanelSession session;
        check(session.undock(sourceStack,page,"Source Monitor").isEmpty(),"Source stack leases its native slot");
        auto body=new QWidget(&main); body->setObjectName("unboundNativeArrangement"); auto bodyLayout=new QVBoxLayout(body);
        auto cell=new QWidget(body); bodyLayout->addWidget(cell);
        Unbound::NativeRootLayout root;
        check(root.mount(page,body).isEmpty()&&session.attachToGroup(cell).isEmpty(),"Source enters the existing embedded OpenGate presentation");
        settle(); check(sourcePage->isVisible(),"managed Source is visible before expansion");
        auto retainedLayout=cell->layout();
        NativeExpansionHide nativeHide(sourceStack);
        check(session.beginGroupedExpansion(),"managed Source expands using its existing session");
        settle(); auto expanded=session.expandedWindow();
        check(sourcePage->isVisible()&&sourceStack->window()==expanded,"synchronous native hide during expansion transfer also recovers");
        // Live trial sequence 1005: Resolve explicitly hides the leased Source
        // stack during temporary expansion, with its selected page unchanged.
        sourceStack->hide(); settle();
        check(sourceStack->isVisible()&&sourcePage->isVisible()&&sourceStack->window()==expanded,
            "native hide during managed maximize recovers Source inside the expanded host");
        check(sourceStack->currentWidget()==sourcePage&&offlinePage->isHidden(),"expanded recovery preserves native Source selection");
        QWidget cinema; cinema.setAttribute(Qt::WA_DontShowOnScreen); cinema.setObjectName("UiCinemaViewerDialog"); cinema.show();
        sourceStack->hide(); settle();
        check(sourceStack->isHidden(),"expanded recovery yields while Cinema Viewer owns presentation");
        cinema.hide(); settle(180);
        check(sourcePage->isVisible()&&sourceStack->window()==expanded,"Source recovers in the same expanded host after Cinema exits");
        session.endGroupedExpansion(); settle();
        check(cell->layout()==retainedLayout&&sourcePage->isVisible()&&sourceStack->window()==&main,"restore retains the managed cell, layout and visible Source");
        session.detachFromGroup(); check(root.restore(),"Native root returns before its leased panels dock");
        check(session.dock().isEmpty(),"Source docks after expansion recovery");
        check(sourceStack->parentWidget()==page&&page->layout()==native,"Native return retains exact Source owner and native layout");
        delete body;
    }
    std::printf("source presentation failures=%d\n",failures); return failures ? 1 : 0;
}
