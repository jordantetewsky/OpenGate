// SPDX-License-Identifier: MIT
#pragma once
#include <QTreeView>
#include <QDialog>
#include <QShortcut>
#include "../../../src/core/panelcommands.h"
#include "../../../src/core/nativekeyboardinputguard.h"
namespace OpenGateTest {
class NativeShortcutRecordingTree : public QTreeView {
public:
    using QTreeView::QTreeView;
    int presses=0,releases=0;
protected:
    void keyPressEvent(QKeyEvent *event) override {++presses;event->accept();}
    void keyReleaseEvent(QKeyEvent *event) override {++releases;event->accept();}
};
template<class Check> void nativeShortcutInputChecks(Check check,QWidget &host,const QString &settings) {
    qputenv("UNBOUND_SHORTCUTS_FILE",settings.toUtf8());
    Unbound::PanelCommands commands(nullptr);commands.context=[]{return true;};
    int calls=0;
    commands.add({"inspect-fixture","Fixture",[]{return true;},[&]{++calls;}});
    commands.nativeMatch=[](const QKeySequence &key){return Unbound::PanelCommands::NativeMatch{
        key==QKeySequence(Qt::Key_F23)?QString("inspect-fixture"):QString(),{}};};
    QDialog editor(&host);editor.setObjectName("UiActionsEditorDialog");editor.setParent(&host,Qt::Widget);
    NativeShortcutRecordingTree recorder(&editor),ordinary(&host);
    recorder.setObjectName("treeViewActionsList");
    Unbound::NativeKeyboardInputGuard::install(&editor);
    editor.resize(240,180);recorder.resize(200,150);ordinary.move(250,0);
    editor.show();recorder.show();ordinary.show();
    const auto settle=[] {for(int i=0;i<3;++i)QApplication::processEvents();};
    const auto focus=[&](QWidget *widget){QApplication::setActiveWindow(&host);widget->setFocus();settle();};
    const auto press=[&](QWidget *widget){
        QKeyEvent over(QEvent::ShortcutOverride,Qt::Key_F23,Qt::NoModifier);QApplication::sendEvent(widget,&over);
        QKeyEvent key(QEvent::KeyPress,Qt::Key_F23,Qt::NoModifier);QApplication::sendEvent(widget,&key);settle();
    };
    focus(&recorder);
    check(QApplication::activeWindow()==&host && QApplication::focusWidget()==&recorder,
          "native recording fixture is focused inside an ordinary QWidget host");
    check(Unbound::PanelCommandContext::blocked()=="native-shortcut-editing",
          "embedded native shortcut recorder is recognized without text-field or modal assumptions");
    press(&recorder);
    check(calls==0 && recorder.presses==1,"embedded native recorder receives input without workspace command execution");
    check(!commands.invoke("inspect-fixture","fixture") && calls==0,
          "direct workspace invocation cannot bypass the native recording context");
    commands.nativeMatch={};
    check(commands.save({{"inspect-fixture","F23"}}).isEmpty(),"fixture configures independent legacy binding");
    press(&recorder);
    check(calls==0 && recorder.presses==2,"legacy panel shortcuts also yield to embedded native recording");
    focus(&ordinary);press(&ordinary);
    check(Unbound::PanelCommandContext::blocked().isEmpty() && calls==1 && ordinary.presses==0,
          "normal tree focus resumes workspace shortcuts while the editor remains visible");
    QKeyEvent queued(QEvent::KeyPress,Qt::Key_F23,Qt::NoModifier);QApplication::sendEvent(&ordinary,&queued);
    focus(&recorder);
    check(calls==1,"a queued legacy command cannot execute after focus enters native recording");

    int nativeShortcutCalls=0;
    QShortcut competing(QKeySequence(Qt::Key_1),&host);
    competing.setContext(Qt::ApplicationShortcut);
    QObject::connect(&competing,&QShortcut::activated,&host,[&]{++nativeShortcutCalls;});
    const auto pressOne=[&](QWidget *widget){
        QKeyEvent key(QEvent::KeyPress,Qt::Key_1,Qt::NoModifier,"1");
        QApplication::sendEvent(widget,&key);settle();
    };
    const int before=recorder.presses;
    // The mouse event stands in for the native remove/cell-selection click.
    // This checks Qt input delivery, not Resolve's private shortcut mutation.
    QMouseEvent click(QEvent::MouseButtonPress,QPointF(20,20),Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
    QApplication::sendEvent(recorder.viewport(),&click);
    pressOne(&recorder);
    check(nativeShortcutCalls==0 && recorder.presses==before+1,
          "native recorder receives key 1 after a cell click despite a competing application QShortcut");
    QKeyEvent release(QEvent::KeyRelease,Qt::Key_1,Qt::NoModifier,"1");
    QApplication::sendEvent(&recorder,&release);
    check(recorder.releases==1,"native recorder retains the key release lifecycle");
    const int outsideBefore=nativeShortcutCalls;
    focus(&ordinary);pressOne(&ordinary);
    check(nativeShortcutCalls==outsideBefore+1,"the same native QShortcut works outside the embedded recorder");
}
}
