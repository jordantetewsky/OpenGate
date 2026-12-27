// SPDX-License-Identifier: MIT
#pragma once
#include "devicecommandprojection.h"
#include <QApplication>
#include <QMouseEvent>
#include <QPainter>
#include <QStyledItemDelegate>
#include <functional>

namespace Unbound {
// Renders the existing assignment labels as removable binding chips. The
// owning profile editor performs the actual removal and supplies updated labels.
class CommandAssignmentDelegate : public QStyledItemDelegate {
public:
    using Remove=std::function<void(const QModelIndex &,const QString &)>;
    CommandAssignmentDelegate(QObject *owner,Remove remove):QStyledItemDelegate(owner),remove(std::move(remove)){}
    std::function<bool(const QModelIndex &)> canAdd;
    std::function<bool()> canRemove;
    std::function<void(const QModelIndex &)> add;
    void paint(QPainter *painter,const QStyleOptionViewItem &option,const QModelIndex &index) const override {
        const auto labels=index.data(DeviceCommandProjection::AssignmentLabelsRole).toStringList();
        const bool showAdd=canAdd && canAdd(index);
        if(labels.isEmpty() && !showAdd){QStyledItemDelegate::paint(painter,option,index);return;}
        QStyleOptionViewItem background(option);initStyleOption(&background,index);background.text.clear();
        auto *style=background.widget?background.widget->style():QApplication::style();
        style->drawControl(QStyle::CE_ItemViewItem,&background,painter,background.widget);
        painter->save();painter->setClipRect(option.rect);painter->setRenderHint(QPainter::Antialiasing);
        for(const auto &chip:chips(option,labels)) {
            painter->setPen(QPen(QColor(20,21,23),1));painter->setBrush(QColor(43,46,50));painter->drawRoundedRect(chip.rect,4,4);
            painter->setPen(option.palette.color(QPalette::Text));painter->drawText(chip.rect.adjusted(6,0,-22,0),Qt::AlignVCenter,chip.label);
            if(!canRemove || canRemove()){painter->setPen(QPen(QColor(160,163,169),1.2));const auto c=chip.remove.center();painter->drawLine(c+QPoint(-3,-3),c+QPoint(3,3));painter->drawLine(c+QPoint(-3,3),c+QPoint(3,-3));}
        }
        if(showAdd) {
            const auto box=addRect(option,labels);painter->setPen(QColor(175,180,187));painter->drawText(box,Qt::AlignCenter,"+");
        }
        painter->restore();
    }
    QSize sizeHint(const QStyleOptionViewItem &option,const QModelIndex &index) const override {
        auto size=QStyledItemDelegate::sizeHint(option,index);int width=6;
        for(const auto &label:index.data(DeviceCommandProjection::AssignmentLabelsRole).toStringList())width+=option.fontMetrics.horizontalAdvance(label)+34;
        size.setWidth(qMax(size.width(),width+24));return size;
    }
    bool editorEvent(QEvent *event,QAbstractItemModel *,const QStyleOptionViewItem &option,const QModelIndex &index) override {
        if(event->type()!=QEvent::MouseButtonRelease)return false;
        const auto *mouse=static_cast<QMouseEvent *>(event);if(mouse->button()!=Qt::LeftButton)return false;
        const auto labels=index.data(DeviceCommandProjection::AssignmentLabelsRole).toStringList();
        if(canAdd && canAdd(index) && addRect(option,labels).contains(mouse->pos())){if(add)add(index);return true;}
        for(const auto &chip:chips(option,labels)) {
            if(!chip.remove.contains(mouse->pos()) || (canRemove && !canRemove()))continue;
            if(remove)remove(index,chip.label);return true;
        }
        return false;
    }
private:
    struct Chip {QString label;QRect rect,remove;};
    Remove remove;
    static QRect addRect(const QStyleOptionViewItem &option,const QStringList &labels) {
        const auto items=chips(option,labels);
        const int x=items.isEmpty()?option.rect.left()+3:items.last().rect.right()+5;
        return QRect(x,option.rect.top(),20,option.rect.height());
    }
    static QList<Chip> chips(const QStyleOptionViewItem &option,const QStringList &labels) {
        QList<Chip> result;int x=option.rect.left()+3;
        for(const auto &label:labels) {
            const int available=option.rect.right()-x-24;
            if(available<48)break;
            const int width=qMin(available,option.fontMetrics.horizontalAdvance(label)+30);
            QRect rect(x,option.rect.top()+3,width,qMax(16,option.rect.height()-6));
            result.append({label,rect,QRect(rect.right()-20,rect.top(),20,rect.height())});x+=width+4;
        }
        return result;
    }
};
}
