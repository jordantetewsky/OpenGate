// SPDX-License-Identifier: MIT
#pragma once
#include <QAbstractSpinBox>
#include <QComboBox>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QTextEdit>
#include <QGraphicsView>
#include <QGraphicsTextItem>
#include <QGraphicsProxyWidget>
#include <QGraphicsObject>
#include "../platform/nativebinrename.h"
namespace Unbound {
// Shared input guard; never reads or records editor contents.
inline bool textEditor(QWidget *widget)
{
    for (auto parent = widget; parent; parent = parent->parentWidget()) {
        if (qobject_cast<QLineEdit *>(parent) || qobject_cast<QTextEdit *>(parent) ||
            qobject_cast<QPlainTextEdit *>(parent) || qobject_cast<QAbstractSpinBox *>(parent)) return true;
        auto combo = qobject_cast<QComboBox *>(parent);
        if (combo && combo->isEditable()) return true;
        if (auto view = qobject_cast<QGraphicsView *>(parent); view && view->scene()) {
            auto scene = view->scene();
            for (auto item = scene->focusItem(); item; item = item->parentItem()) {
                auto text = qgraphicsitem_cast<QGraphicsTextItem *>(item);
                if (text && (text->textInteractionFlags() & Qt::TextEditable)) return true;
                auto object = item->toGraphicsObject();
                if (object && object->inherits("UiBin::UiBinWidgetEditorItemBase")) return true;
                auto proxy = qgraphicsitem_cast<QGraphicsProxyWidget *>(item);
                if (proxy && proxy->widget()) {
                    auto editor = proxy->widget()->focusWidget();
                    if (editor && editor != parent && textEditor(editor)) return true;
                }
            }
            if (nativeBinRename(*scene)) return true;
        }
        if (parent->isWindow()) break;
    }
    return false;
}

}
