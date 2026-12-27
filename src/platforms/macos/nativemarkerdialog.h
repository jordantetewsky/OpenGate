// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/markerswatchstrip.h"
#include "../../core/markercolorcommands.h"
#include "../../core/atomicjsonfile.h"
#include "../../core/settingsprofile.h"
#include <QBoxLayout>
#include <QDialog>
#include <QSizeGrip>
#include <QTimer>

namespace Unbound {
// Expand the existing native editor. Resolve keeps its own fields, color
// buttons, acceptance signals and popup anchor.
class NativeMarkerDialog : public QObject {
public:
    using Commit=std::function<void(const ColorPreset &)>;
    static void attach(QWidget &dialog,ColorPalette &palette,QString current,Commit commit,Commit preview={}) {
        if(dialog.objectName()!="UiTagNote" || !dialog.findChild<QWidget *>("m_MarkerNameValueEdit"))return;
        auto *footer=dialog.findChild<QWidget *>("framePopupBtns");
        if(!footer || dialog.findChild<QWidget *>("openGateMarkerPalette"))return;
        auto *remove=footer->findChild<QAbstractButton *>("m_DeleteButton");
        if(!remove)return;
        QAbstractButton *done=nullptr;
        for(auto *button:footer->findChildren<QAbstractButton *>()) {
            if(button==remove || button->geometry().left()<=remove->geometry().right())continue;
            if(done)return;
            done=button;
        }
        if(done)new NativeMarkerDialog(dialog,*footer,*remove,*done,palette,std::move(current),
                                       std::move(commit),std::move(preview));
    }
private:
    QPointer<QWidget> dialog,footer;
    QPointer<QAbstractButton> firstNative;
    QPointer<MarkerSwatchStrip> strip;
    QPointer<QSizeGrip> grip;
    const QString path=qEnvironmentVariable("OPENGATE_MARKER_DIALOG_FILE",settingsProfilePath("MarkerDialog.json"));
    QSize original,minimum,maximum;
    QRect footerBounds;
    QLayout::SizeConstraint constraint=QLayout::SetDefaultConstraint;
    std::optional<ColorPreset> draft;
    Commit commit;
    int inset=20;
    bool managed=false,arranging=false;
    NativeMarkerDialog(QWidget &window,QWidget &buttons,QAbstractButton &remove,QAbstractButton &done,
                       ColorPalette &palette,QString current,Commit apply,Commit preview)
        :QObject(&window),dialog(&window),footer(&buttons),grip(new QSizeGrip(&window)),
         original(window.size()),minimum(window.minimumSize()),maximum(window.maximumSize()),
         footerBounds(buttons.geometry()),commit(std::move(apply)) {
        const auto blue=window.findChild<QAbstractButton *>("btnBlue");
        firstNative=blue;
        const auto cyan=window.findChild<QAbstractButton *>("btnCyan");
        const int spacing=blue && cyan?cyan->mapTo(&window,{}).x()-blue->mapTo(&window,{}).x():22;
        if(blue)inset=qMax(0,blue->mapTo(&window,{}).x()+blue->width()/2-spacing/2);
        strip=new MarkerSwatchStrip(&window,palette,current,[this,preview](const ColorPreset &paint){
            draft=paint;
            if(preview)preview(paint);
        },spacing);
        for(const auto &entry:MarkerColorCommands::stock()) {
            auto *button=window.findChild<QAbstractButton *>("btn"+entry.first);
            if(!button)continue;
            connect(button,&QAbstractButton::clicked,this,[this,entry,preview]{
                strip->clearSelection();
                draft=MarkerColorCommands::stockPreset(entry.first,QColor(entry.second));
                if(preview)preview(*draft);
            });
        }
        auto *layout=qobject_cast<QBoxLayout *>(buttons.parentWidget()->layout());
        if(layout && layout->indexOf(&buttons)>=0 && layout->direction()==QBoxLayout::TopToBottom) {
            layout->insertWidget(layout->indexOf(&buttons),strip);
            managed=true;
        }
        connect(&remove,&QAbstractButton::pressed,this,[this]{draft.reset();});
        connect(&done,&QAbstractButton::clicked,this,[this]{accept();});
        if(auto *native=qobject_cast<QDialog *>(&window))
            connect(native,&QDialog::accepted,this,[this]{accept();});
        window.installEventFilter(this);
        if(window.layout()) {
            constraint=window.layout()->sizeConstraint();
            window.layout()->setSizeConstraint(QLayout::SetNoConstraint);
        }
        window.setMaximumSize(QWIDGETSIZE_MAX,QWIDGETSIZE_MAX);
        const auto base=original.expandedTo(QSize(320,footerBounds.bottom()+1));
        if(managed) {
            const auto minimumWidth=qMax(320,window.layout()?window.layout()->minimumSize().width():minimum.width());
            window.setMinimumWidth(qMin(base.width(),minimumWidth));
        }
        window.setMinimumSize(managed?window.minimumWidth():base.width(),base.height()+strip->heightForWidth(base.width()-inset-20));
        QFile file(path);
        QSize restored;
        if(file.open(QIODevice::ReadOnly) && file.size()<1024) {
            const auto value=QJsonDocument::fromJson(file.readAll()).object();
            restored=QSize(value["width"].toInt(),value["height"].toInt());
        }
        if(!restored.isValid())restored=base.expandedTo(window.minimumSize());
        window.resize(restored.boundedTo(QSize(1400,1000)).expandedTo(window.minimumSize()));
        grip->resize(grip->sizeHint());
        arrange();
        strip->show();
        grip->show();
        grip->raise();
    }
    void accept() {
        if(!draft)return;
        const auto paint=*draft;
        draft.reset();
        commit(paint);
    }
    void arrange() {
        if(!dialog || !footer || !strip || !grip || arranging)return;
        arranging=true;
        const auto width=dialog->width();
        if(firstNative)inset=qMax(0,firstNative->mapTo(dialog,{}).x()+firstNative->width()/2-strip->cellSize()/2);
        if(managed) {
            const auto relative=qMax(0,inset-strip->mapTo(dialog,{}).x());
            strip->alignWithNative(relative);
            const auto height=strip->heightForWidth(strip->width()-relative-20);
            if(strip->height()!=height)strip->setFixedHeight(height);
        } else {
            const auto height=strip->heightForWidth(width-inset-20);
            const int top=footerBounds.top();
            strip->setGeometry(inset,top,width-inset-20,height);
            footer->move(footerBounds.left(),top+height);
        }
        grip->move(width-grip->width(),dialog->height()-grip->height());
        arranging=false;
    }
    bool eventFilter(QObject *object,QEvent *event) override {
        if(object==dialog && event->type()==QEvent::Hide) {
            AtomicJsonFile::write(path,{{"width",dialog->width()},{"height",dialog->height()}});
            dialog->removeEventFilter(this);
            if(strip) {
                if(managed && footer && footer->parentWidget()->layout())
                    footer->parentWidget()->layout()->removeWidget(strip);
                strip->hide();
                strip->setObjectName({});
                strip->deleteLater();
            }
            if(grip)grip->deleteLater();
            if(footer && !managed)footer->setGeometry(footerBounds);
            if(dialog->layout())dialog->layout()->setSizeConstraint(constraint);
            dialog->setMinimumSize(minimum);
            dialog->setMaximumSize(maximum);
            dialog->resize(original);
            deleteLater();
        } else if(object==dialog && (event->type()==QEvent::Resize || event->type()==QEvent::LayoutRequest))arrange();
        return false;
    }
};
}
