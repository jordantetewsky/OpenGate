// SPDX-License-Identifier: MIT
#pragma once
#include <QStylePainter>
#include <QStyleOptionTab>
#include <QTabBar>
#include <QTabWidget>

namespace Unbound {
// Native tab chrome with text-sized labels. Resolve's fixed-width tab label
// styling must not crop these longer names, including after metric scaling.
class InputCustomizationTabBar : public QTabBar {
public:
    explicit InputCustomizationTabBar(QWidget *parent=nullptr):QTabBar(parent) {
        setExpanding(false);setElideMode(Qt::ElideNone);setUsesScrollButtons(true);
    }
protected:
    QSize tabSizeHint(int index) const override {
        const auto metrics=fontMetrics();
        const auto padding=qMax(16,metrics.height());
        auto size=QTabBar::tabSizeHint(index).expandedTo(
            QSize(metrics.horizontalAdvance(tabText(index))+2*padding,metrics.height()+padding));
        // A native style may provide less vertical padding than the size
        // hint. Fit the entire outline inside that header when text still fits.
        if(isVisible() && height()>=metrics.height()+4 && height()<size.height())size.setHeight(height());
        return size;
    }
    QSize minimumTabSizeHint(int index) const override {return tabSizeHint(index);}
    void paintEvent(QPaintEvent *) override {
        QStylePainter painter(this);
        // Let Resolve draw the native tab shape, with a full selection outline. Give the
        // label our full measured rectangle instead of its fixed text subrect.
        const auto paint=[&](int index) {
            QStyleOptionTab option;initStyleOption(&option,index);
            const auto text=option.text;option.text.clear();
            const bool selected=index==currentIndex();option.state &= ~QStyle::State_Selected;
            painter.drawControl(QStyle::CE_TabBarTab,option);
            if(selected){painter.setPen(QPen(QColor(232,61,60),1));painter.setBrush(Qt::NoBrush);painter.drawRect(tabRect(index).adjusted(1,1,-2,-2));}
            painter.setFont(font());
            const auto inset=qMax(8,fontMetrics().height()/2);
            style()->drawItemText(&painter,tabRect(index).adjusted(inset,0,-inset,0),
                Qt::AlignCenter|Qt::TextShowMnemonic,option.palette,isTabEnabled(index),text,QPalette::WindowText);
        };
        for(int index=0;index<count();++index)if(index!=currentIndex())paint(index);
        if(currentIndex()>=0)paint(currentIndex());
    }
};
class InputCustomizationTabs : public QTabWidget {
public:
    explicit InputCustomizationTabs(QWidget *parent=nullptr):QTabWidget(parent) {
        setTabBar(new InputCustomizationTabBar(this));
        connect(this,&QTabWidget::currentChanged,this,[this]{updateGeometry();});
    }
    QSize minimumSizeHint() const override {
        if(currentIndex()==0)return QTabWidget::minimumSizeHint();
        const auto minimum=currentWidget()?currentWidget()->minimumSizeHint():QSize(520,160);
        return QSize(qMax(520,minimum.width()+8),tabBar()->sizeHint().height()+qMax(160,minimum.height()));
    }
};
}
