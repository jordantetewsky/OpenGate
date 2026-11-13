// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/core/speededitorassignmentrows.h"
namespace OpenGateTest {
inline Unbound::SpeedEditorAssignmentRows *assignmentRows(QWidget *page) {
    return dynamic_cast<Unbound::SpeedEditorAssignmentRows *>(page->findChild<QTreeWidget *>("openGateSpeedEditorAssignments"));
}
inline QWidget *assignmentCell(QWidget *page,const QString &gesture,const QString &modifier={}) {
    auto rows=assignmentRows(page);
    for(QTreeWidgetItemIterator it(rows);*it;++it)if((*it)->data(0,Qt::UserRole)==gesture &&
        (*it)->data(0,Qt::UserRole+1)==modifier && (*it)->data(0,Qt::UserRole+2).toString()==rows->selectedContext())return rows->itemWidget(*it,1);
    return nullptr;
}
inline QComboBox *assignmentChoice(QWidget *page,const QString &gesture,const QString &modifier={}) {
    auto cell=assignmentCell(page,gesture,modifier);return cell?cell->findChild<QComboBox *>():nullptr;
}
inline QLineEdit *assignmentCommand(QWidget *page,const QString &gesture,const QString &modifier={}) {
    auto cell=assignmentCell(page,gesture,modifier);return cell?cell->findChild<QLineEdit *>():nullptr;
}
inline bool assignmentDisplays(QWidget *page,const QString &gesture,const QString &label,const QString &modifier={}) {
    const auto field=assignmentCommand(page,gesture,modifier);
    return field && field->toolTip().contains("\n"+label+"\n") &&
        (field->text()==label || (field->text().endsWith(QChar(0x2026)) && label.startsWith(field->text().chopped(1))));
}
inline void chooseAssignment(QWidget *page,const QString &gesture,const QString &modifier={}) {
    auto field=assignmentCommand(page,gesture,modifier);
    QMouseEvent release(QEvent::MouseButtonRelease,QPointF(3,3),Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
    QApplication::sendEvent(field,&release);
}
inline void selectAssignmentRow(QWidget *page,const QString &gesture,const QString &modifier={}) {
    auto rows=assignmentRows(page);
    for(QTreeWidgetItemIterator it(rows);*it;++it)if((*it)->data(0,Qt::UserRole)==gesture &&
        (*it)->data(0,Qt::UserRole+1)==modifier && (*it)->data(0,Qt::UserRole+2).toString()==rows->selectedContext()){rows->setCurrentItem(*it);return;}
}
}
