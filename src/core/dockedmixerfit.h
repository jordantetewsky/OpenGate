// SPDX-License-Identifier: MIT
#pragma once
#include <QApplication>
#include <QPointer>
#include <QSplitter>
#include <QTimer>
#include <QScopedValueRollback>

namespace Unbound {
// The dock owns the surplus space. Snap only at rest, after Qt has applied
// saved proportions or the user has released the splitter handle.
class DockedMixerFit final : public QObject {
public:
    void attach(QWidget *panel,QSplitter *mixer,int strip) {
        detach();
        if(!panel || !mixer || strip<=0)return;
        auto *parent=qobject_cast<QSplitter *>(panel->parentWidget());
        if(!parent || parent->orientation()!=Qt::Horizontal || parent->count()!=2)return;
        cell=panel;
        outer=parent;
        inner=mixer;
        stripWidth=strip;
        cell->installEventFilter(this);
        if(auto *handle=outer->handle(1))handle->installEventFilter(this);
        schedule();
    }
    void detach() {
        if(cell)cell->removeEventFilter(this);
        if(outer && outer->count()>1)if(auto *handle=outer->handle(1))handle->removeEventFilter(this);
        cell=nullptr;
        outer=nullptr;
        inner=nullptr;
    }
protected:
    bool eventFilter(QObject *object,QEvent *event) override {
        if((object==cell && (event->type()==QEvent::Show || event->type()==QEvent::Resize)) ||
           event->type()==QEvent::MouseButtonRelease)schedule();
        return false;
    }
private:
    QPointer<QWidget> cell;
    QPointer<QSplitter> outer,inner;
    int stripWidth=0;
    bool pending=false;
    bool fitting=false;
    void schedule() {
        if(pending || fitting)return;
        pending=true;
        QTimer::singleShot(0,this,[this]{
            pending=false;
            if(!cell || !inner || !outer || !cell->isVisible() || !inner->isVisible() ||
               outer->count()!=2 || QApplication::mouseButtons()&Qt::LeftButton)return;
            const auto index=outer->indexOf(cell);
            if(index<0 || !outer->widget(1-index)->isVisible())return;
            const int width=inner->contentsRect().width();
            const int divider=inner->widget(1)->isHidden()?0:inner->handleWidth();
            if(width<stripWidth+divider)return;
            const int excess=(width-divider)%stripWidth;
            if(!excess)return;
            auto sizes=outer->sizes();
            if(sizes[index]-excess<cell->minimumWidth() ||
               sizes[1-index]+excess>outer->widget(1-index)->maximumWidth())return;
            sizes[index]-=excess;
            sizes[1-index]+=excess;
            QScopedValueRollback<bool> guard(fitting,true);
            outer->setSizes(sizes);
        });
    }
};
}
