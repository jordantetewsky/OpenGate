// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/core/inputcustomizationpanel.h"
#include "../../../src/core/panelsession.h"
#include <QApplication>
#include <QJsonDocument>

namespace OpenGateTest {
template<class Check> void speedEditorDividerChecks(QTabWidget *tabs,Unbound::ManagedPanelSession &session,QWidget *page,Check check) {
    const auto settle=[]{for(int i=0;i<6;++i)QApplication::processEvents();};
    tabs->setCurrentIndex(1);session.window()->resize(1400,1250);settle();
    auto divider=tabs->findChild<QSplitter *>("openGateSpeedEditorDivider");
    auto diagram=dynamic_cast<Unbound::SpeedEditorDiagram *>(tabs->findChild<QWidget *>("openGateSpeedEditorDiagram"));
    const auto before=divider->sizes();const auto keySize=diagram->button("cam_1")->size();
    auto handle=divider->handle(1);const auto point=handle->rect().center();
    const auto global=handle->mapToGlobal(point);
    QMouseEvent press(QEvent::MouseButtonPress,point,global,Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
    QApplication::sendEvent(handle,&press);
    QMouseEvent move(QEvent::MouseMove,point+QPoint(0,170),global+QPoint(0,170),Qt::NoButton,Qt::LeftButton,Qt::NoModifier);
    QApplication::sendEvent(handle,&move);
    QMouseEvent release(QEvent::MouseButtonRelease,point+QPoint(0,170),global+QPoint(0,170),Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
    QApplication::sendEvent(handle,&release);settle();
    const auto after=divider->sizes();
    check(after[0]>before[0] && diagram->button("cam_1")->width()>keySize.width(),
        "dragging horizontal divider enlarges the physical device preview");
    const auto geometry=diagram->geometry();diagram->button("cam_1")->click();settle();
    check(divider->sizes()==after && diagram->geometry()==geometry,"selecting a key retains the user-set diagram size");
    const auto saved=QJsonDocument::fromJson(QJsonDocument(session.interfaceState()).toJson()).object();
    const auto weights=saved["content_splitters"].toObject()[divider->objectName()].toArray();
    check(weights.size()==2 && weights[0].toDouble()>0,"divider proportions use existing session JSON");
    session.setHiddenByUser(true);session.setHiddenByUser(false);settle();
    check(divider->sizes()==after,"hide and recall retain divider size");
    {
        Unbound::InputCustomizationPanel restored([](QWidget *parent,QString &){
            auto dialog=new QDialog(parent);dialog->resize(960,720);return dialog;
        });
        QString error;auto content=restored.ensure(page,error);
        Unbound::ManagedPanelSession recreated;recreated.restoreInterfaceState(saved);
        check(recreated.undock(content,page,"Restored customization",true).isEmpty(),"recreated editor attaches through existing session owner");
        recreated.window()->resize(session.window()->size());settle();
        const auto recovered=recreated.interfaceState()["content_splitters"].toObject()[divider->objectName()].toArray();
        check(recovered.size()==2 && qAbs(recovered[0].toDouble()-weights[0].toDouble())<.015,
            "serialized divider proportion survives editor and session recreation");
        auto malformed=saved;malformed["content_splitters"]=QJsonObject{{divider->objectName(),QJsonArray{-1.,2.}}};
        const auto beforeInvalid=content->findChild<QSplitter *>(divider->objectName())->sizes();
        recreated.restoreInterfaceState(malformed);settle();
        check(content->findChild<QSplitter *>(divider->objectName())->sizes()==beforeInvalid,"invalid persisted divider weights cannot collapse content");
    }
}
}
