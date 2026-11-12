// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/core/speededitorassignmentrows.h"
namespace OpenGateTest {
inline Unbound::SpeedEditorAssignmentRows *assignmentRows(QWidget *page) {
    return dynamic_cast<Unbound::SpeedEditorAssignmentRows *>(page->findChild<QTreeWidget *>("openGateSpeedEditorAssignments"));
}
inline QComboBox *assignmentChoice(QWidget *page,const QString &gesture,const QString &modifier={}) {
    auto rows=assignmentRows(page);
    for(QTreeWidgetItemIterator it(rows);*it;++it)if((*it)->data(0,Qt::UserRole)==gesture &&
        (*it)->data(0,Qt::UserRole+1)==modifier)return qobject_cast<QComboBox *>(rows->itemWidget(*it,1));
    return nullptr;
}
inline void selectAssignmentRow(QWidget *page,const QString &gesture,const QString &modifier={}) {
    auto rows=assignmentRows(page);
    for(QTreeWidgetItemIterator it(rows);*it;++it)if((*it)->data(0,Qt::UserRole)==gesture &&
        (*it)->data(0,Qt::UserRole+1)==modifier){rows->setCurrentItem(*it);return;}
}
}
