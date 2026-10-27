// SPDX-License-Identifier: MIT
#include <QApplication>
#include <QGraphicsRectItem>
#include <QVBoxLayout>
#include <QTemporaryDir>
#include <cstdio>
#include "nativeeditcommands.h"

// Models a native item's context-menu contract, including its exec() return
// path. Merely emitting QAction::triggered would not change this item's channel.
class AudioItem : public QGraphicsRectItem {
public:
    AudioItem():QGraphicsRectItem(0,0,160,40) {setFlag(ItemIsSelectable);}
    int channel=3,count=5,commits=0,menus=0;
    bool unsupported=false;
    std::function<void()> beforeChoice;
protected:
    void contextMenuEvent(QGraphicsSceneContextMenuEvent *event) override {
        ++menus;
        QMenu root;root.setAttribute(Qt::WA_DontShowOnScreen);
        root.addAction("Clip Attributes...");
        QList<QAction *> channels;
        if(!unsupported) {
            auto menu=root.addMenu("Audio Channel");menu->setAttribute(Qt::WA_DontShowOnScreen);
            for(int n=1;n<=count;++n) {
                auto action=menu->addAction(QString::number(n)+" - Source");
                action->setCheckable(true);action->setChecked(n==channel);channels.append(action);
            }
        }
        if(beforeChoice)QTimer::singleShot(0,&root,beforeChoice);
        const auto selected=root.exec(event->screenPos());
        if(selected && channels.contains(selected)) {channel=channels.indexOf(selected)+1;++commits;}
        event->accept();
    }
};
int main(int argc,char **argv) {
    QApplication app(argc,argv);QTemporaryDir logs;qputenv("UNBOUND_DIAGNOSTICS_DIR",logs.path().toUtf8());
    qputenv("UNBOUND_SHORTCUTS_FILE",(logs.path()+"/Shortcuts.json").toUtf8());
    QWidget page;page.setAttribute(Qt::WA_DontShowOnScreen);page.setObjectName("UiMainWindow");
    auto layout=new QVBoxLayout(&page);QGraphicsScene scene;
    auto view=new QGraphicsView(&scene,&page);view->setObjectName("m_TiTimelineView");layout->addWidget(view);
    AudioItem item,other;other.setPos(0,80);scene.addItem(&item);scene.addItem(&other);item.setSelected(true);
    page.resize(400,300);page.show();QApplication::setActiveWindow(&page);view->setFocus();app.processEvents();
    Unbound::NativeEditCommands commands(nullptr,[&]{return &page;});int failures=0;
    Unbound::PanelCommands registry(&page);registry.context=[] {return true;};commands.addTo(&registry);
    auto check=[&](bool ok,const char *why){if(!ok){++failures;std::fprintf(stderr,"FAIL %s\n",why);}};
    const auto selectedBefore=scene.selectedItems();
    for(auto expected:{4,5,1,2}) {
        QApplication::setActiveWindow(&page);view->setFocus();app.processEvents();
        check(registry.invoke("edit.audio.next-channel-all-source","fixture"),"registered native all-source request accepted");
        check(item.channel==expected,"native exec-return path commits next channel and wrap");
    }
    for(auto expected:{1,5,4,3}) {
        QApplication::setActiveWindow(&page);view->setFocus();app.processEvents();
        check(registry.invoke("edit.audio.previous-channel-all-source","fixture"),"registered native previous request accepted");
        check(item.channel==expected,"native exec-return path commits previous channel and wrap");
    }
    check(item.commits==8 && other.commits==0,"exactly one native commit per request, no other item changes");
    check(scene.selectedItems()==selectedBefore,"selection preserved");
    other.setSelected(true);check(!commands.audioChannel(1,false),"multiple native selections fail closed");other.setSelected(false);
    item.setSelected(false);check(!commands.audioChannel(1,false),"no selection fails closed");item.setSelected(true);
    item.unsupported=true;
    QApplication::setActiveWindow(&page);view->setFocus();app.processEvents();
    commands.audioChannel(1,false);check(item.commits==8,"unsupported native menu makes no change");
    check(!QApplication::activePopupWidget(),"failed transaction leaves no popup behind");
    item.unsupported=false;item.count=1;item.channel=1;
    QApplication::setActiveWindow(&page);view->setFocus();app.processEvents();
    commands.audioChannel(1,false);check(item.commits==8,"single-channel media makes no native commit");
    item.count=5;item.channel=3;
    item.beforeChoice=[&]{item.setSelected(false);other.setSelected(true);};
    QApplication::setActiveWindow(&page);view->setFocus();app.processEvents();
    commands.audioChannel(1,false);
    check(item.commits==8 && other.commits==0,"selection change cancels pending transaction");
    check(!QApplication::activePopupWidget(),"cancellation closes only the transaction popup");
    item.beforeChoice={};other.setSelected(false);item.setSelected(false);
    // A Timeline can contain a proxy-embedded tracks view with its own scene.
    // The focused outer scene has no selectedItems, as observed in Resolve.
    QGraphicsScene tracks;
    auto inner=new QGraphicsView(&tracks);inner->resize(200,100);
    auto proxy=scene.addWidget(inner);proxy->setPos(0,140);inner->show();
    AudioItem nested;tracks.addItem(&nested);nested.setSelected(true);
    QApplication::setActiveWindow(&page);view->setFocus();app.processEvents();
    auto snapshot=Unbound::NativeTimelineSelection::inspect(view);
    check(snapshot.reason.isEmpty() && snapshot.scene==&tracks && snapshot.item==&nested,
        "proxy tracks selection resolves without outer scene selection");
    commands.audioChannel(1,false);
    check(nested.channel==4 && nested.commits==1,"production transaction commits nested selected clip");
    item.setSelected(true);
    check(!commands.audioChannel(1,false),"selection across outer and nested scenes is ambiguous");
    item.setSelected(false);nested.beforeChoice=[&]{other.setSelected(true);};
    QApplication::setActiveWindow(&page);view->setFocus();app.processEvents();
    commands.audioChannel(1,false);
    check(nested.commits==1,"selection added in another contained scene cancels pending operation");
    tracks.removeItem(&nested);scene.removeItem(proxy);delete proxy;
    // Stack-owned native items must be removed before scene destruction.
    scene.removeItem(&item);scene.removeItem(&other);
    std::printf("native audio transaction failures=%d\n",failures);return failures?1:0;
}
