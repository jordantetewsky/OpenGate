// SPDX-License-Identifier: MIT
#include <QApplication>
#include "../../core/input-customization/nativecommandschecks.h"
#include "../../../src/core/nativecommandbrowser.h"
#include <QStandardItemModel>
#include <cstdio>

int main(int argc,char **argv) {
    QApplication app(argc,argv);
    int checks=0,failures=0;
    const auto check=[&](bool pass,const char *message){++checks;if(!pass){++failures;std::fprintf(stderr,"FAIL: %s\n",message);}};
    OpenGateTest::speedEditorNativeCommandChecks(check);
    QStandardItemModel source;source.setHorizontalHeaderLabels({"Command","Keystroke"});
    auto root=new QStandardItem("Mark");source.appendRow(root);
    for(const auto &id:QStringList{"markIn","markOut","markResetIn","markResetOut","markResetInOut"}) {
        auto item=new QStandardItem(id);item->setData(id,Qt::UserRole);root->appendRow(item);
    }
    const auto loader=[](QAbstractItemModel *model) {
        Unbound::NativeCommandIdentity::Snapshot result;
        auto parent=model->index(0,0);
        for(int row=0;row<model->rowCount(parent);++row) {
            const auto index=model->index(row,0,parent);result.ids.insert(index,index.data(Qt::UserRole).toString());
        }
        return result;
    };
    Unbound::NativeCommandBrowser browser(nullptr,loader);browser.setAttribute(Qt::WA_DontShowOnScreen);
    browser.bindModel(&source);QApplication::processEvents();
    auto view=browser.findChild<QTreeView *>("openGateDeviceCommands");
    for(const auto &entry:Unbound::SpeedEditorNativeCommands::entries()) {
        check(browser.revealCommand(entry.id) && browser.selectedCommand()==entry.id &&
              view->currentIndex().data().toString()==entry.name &&
              view->currentIndex().parent().data().toString()=="Speed Editor",
              "native operation reveals its named row inside the Speed Editor category");
    }
    using namespace Unbound::SpeedEditorNativeCommands;
    check(browser.revealCommand(nativeCommandId("in","double_press")) && browser.selectedCommand()=="markResetIn" &&
          browser.revealCommand(nativeCommandId("out","double_press")) && browser.selectedCommand()=="markResetOut" &&
          browser.revealCommand("markResetInOut") && browser.selectedCommand()=="markResetInOut",
          "individual double-clear commands and paired clear remain independently revealable native identities");
    check(source.rowCount()==1 && source.rowCount(source.index(0,0))==5,
          "Speed Editor descriptors do not insert or modify borrowed native command rows");
    std::printf("speed editor native names checks=%d failures=%d\n",checks,failures);return failures?1:0;
}
