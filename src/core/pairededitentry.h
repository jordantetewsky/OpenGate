// SPDX-License-Identifier: MIT
#pragma once
#include "atomicjsonfile.h"
#include "settingsprofile.h"
#include "pairedpagemenus.h"
#include <QAbstractButton>
#include <QBoxLayout>
#include <QMenu>
#include <QGraphicsEffect>
#include <QImage>
#include <QPainter>
#include <QPainterPath>
#include <QPointer>
#include <QTimer>
#include <functional>

namespace Unbound {
// Resolve paints the current page from its own page index. Preserve the native
// button and input handling while presenting its idle artwork in OpenGate.
class InactiveEditAppearance final : public QGraphicsEffect {
protected:
    void draw(QPainter *painter) override {
        QPoint offset;
        const auto source=sourcePixmap(Qt::LogicalCoordinates,&offset,NoPad);
        if (source.isNull()) return;
        auto image=source.toImage().convertToFormat(QImage::Format_ARGB32);
        const int edge=qRound(2*source.devicePixelRatio());
        const auto background=QColor("#191a1c").rgba();
        for (int y=0;y<image.height();++y) {
            auto *row=reinterpret_cast<QRgb *>(image.scanLine(y));
            for (int x=0;x<image.width();++x) {
                const auto pixel=row[x];
                const auto gray=qGray(pixel);
                if (y>=image.height()-edge || gray<20 || qAlpha(pixel)==0)
                    row[x]=background;
                else {
                    const int ink=qBound(26,gray*2/3,155);
                    row[x]=qRgb(ink,ink,ink);
                }
            }
        }
        painter->drawImage(offset,image);
    }
};

// Draw an original key in logical pixels, including on high-DPI screens.
class OpenGateEditButton final : public QAbstractButton {
public:
    explicit OpenGateEditButton(QAbstractButton *edit) : QAbstractButton(edit->parentWidget()) {
        setObjectName("openGatePage_edit");
        setAccessibleName("OpenGate");
        setToolTip("OpenGate · Restore working layout");
        setCheckable(true);
        setFocusPolicy(edit->focusPolicy());
        setSizePolicy(edit->sizePolicy());
        setMinimumSize(edit->minimumSize());
        setMaximumSize(edit->maximumSize());
        hint = edit->size().expandedTo(QSize(36, 26));
    }
    QSize sizeHint() const override { return hint; }
protected:
    // The workspace owns selection. A click requests a transition, including
    // when Resolve has to enter Edit from a different page first.
    void nextCheckState() override {}
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        if (!p.isActive()) return;
        p.setRenderHint(QPainter::Antialiasing);
        const bool lit=isChecked();
        if (lit || underMouse()) p.fillRect(rect(), QColor(0,0,0,lit?255:40));
        p.save();
        p.translate(width()/2., height()/2.-1);
        const double scale = qMin(1., qMin(width()/26., (height()-4)/23.));
        p.scale(scale,scale);
        // A three-track sequence with a gold key in the playhead position.
        p.setPen(Qt::NoPen);
        for (int row=0;row<3;++row) {
            const int y=-8+row*6;
            const int width=row==1 ? 6 : 10;
            p.setBrush(lit ? QColor(row==2?"#23a76d":"#329dd9") : QColor("#66686b"));
            p.drawRoundedRect(QRectF(-width-3,y,width,3.5),1.6,1.6);
            p.drawRoundedRect(QRectF(3,y,width-1,3.5),1.6,1.6);
        }
        p.translate(0,-1);
        p.rotate(15);
        p.scale(.90,.90);
        QPainterPath key;
        key.setFillRule(Qt::OddEvenFill);
        key.moveTo(-2,-2.36);
        key.arcTo(-5.5,-13,11,11,249,-318);
        key.lineTo(2,6);
        key.lineTo(5,6);
        key.lineTo(5,8.5);
        key.lineTo(2,8.5);
        key.lineTo(2,10);
        key.lineTo(4.5,10);
        key.lineTo(4.5,12.5);
        key.lineTo(-2,12.5);
        key.closeSubpath();
        key.addEllipse(QPointF(0,-7.5),2.7,2.7);
        QLinearGradient gold(-5,0,5,0);
        gold.setColorAt(0,QColor("#b77516"));
        gold.setColorAt(.29,QColor("#ffcf54"));
        gold.setColorAt(.44,QColor("#fff8bc"));
        gold.setColorAt(.62,QColor("#ffcf43"));
        gold.setColorAt(1,QColor("#b57215"));
        if (!lit) {
            gold.setColorAt(0,QColor("#494b4e"));
            gold.setColorAt(.29,QColor("#74767a"));
            gold.setColorAt(.44,QColor("#96989a"));
            gold.setColorAt(.62,QColor("#77797b"));
            gold.setColorAt(1,QColor("#505254"));
        }
        p.setPen(QPen(QColor(lit?"#54310c":"#333538"),.8));
        p.setBrush(gold);
        p.drawPath(key);
        p.setPen(QPen(QColor(lit?"#fffbd3":"#a0a2a5"),1.15,Qt::SolidLine,Qt::RoundCap));
        p.drawArc(QRectF(-4.6,-12.1,9.2,9.2),70*16,80*16);
        p.restore();
        if (isChecked()) p.fillRect(0,height()-2,width(),2,QColor("#ff3c33"));
    }
private:
    QSize hint;
};

// One native Edit page, two workspace destinations. Native page switches
// remain owned by Resolve. The checkbox controls visibility independently.
class PairedEditEntry final : public QObject {
public:
    using QObject::QObject;
    std::function<bool()> onEdit, managed;
    std::function<void()> original, resume;
    ~PairedEditEntry() override { detach(); }
    bool available() const { return edit && key && edit->isEnabled(); }
    void enter() {
        if (!available() || pending || (onEdit() && managed())) return;
        pending=true;
        sync();
        if (onEdit()) {
            requested=true;
            resume();
        } else {
            edit->click();
        }
        QTimer::singleShot(1500,this,[this]{pending=false;sync();});
        sync();
    }
    void loadPreference() {
        const auto workspace=qEnvironmentVariable("UNBOUND_WORKSPACE_FILE");
        preference=workspace.isEmpty() ? settingsProfilePath("PageNavigation.json")
                                       : QFileInfo(workspace).dir().filePath("PageNavigation.json");
        QFile file(preference);
        if (file.open(QIODevice::ReadOnly))
            visible=QJsonDocument::fromJson(file.readAll()).object()["show_opengate"].toBool(true);
    }
    void abandonForQuit() {
        menus.detach();
        if(nativeVisibility)disconnect(nativeVisibility,nullptr,this,nullptr);
        nativeVisibility=nullptr;
        if (edit) disconnect(edit,nullptr,this,nullptr);
        appearance=nullptr;
        if (key) disconnect(key,nullptr,this,nullptr);
        if (visibility) disconnect(visibility,nullptr,this,nullptr);
        if (destination) disconnect(destination,nullptr,this,nullptr);
        destination=nullptr;
        edit=nullptr;
        key=nullptr;
        visibility=nullptr;
        pending=false;
    }
    void detach() {
        menus.detach();
        if(nativeVisibility)disconnect(nativeVisibility,nullptr,this,nullptr);
        nativeVisibility=nullptr;
        if (edit) {
            disconnect(edit,nullptr,this,nullptr);
            if (appearance && edit->graphicsEffect()==appearance) edit->setGraphicsEffect(nullptr);
            if (onEdit && onEdit() && edit->isCheckable()) {
                const QSignalBlocker guard(edit);
                edit->setChecked(true);
            }
        }
        delete key.data();
        delete visibility.data();
        delete destination.data();
        edit=nullptr;
        pending=false;
    }
    void menuChanged(QObject *object,QEvent::Type type){menus.changed(object,type);}
    void refresh(QWidget *main, QWidget *footer) {
        if (!main || !footer || !onEdit || !managed) return;
        auto *button=footer->findChild<QAbstractButton *>("buttonConformPanel");
        if (edit != button || !key) {
            detach();
            if (!button) return;
            auto *row=qobject_cast<QBoxLayout *>(button->parentWidget()->layout());
            if (!row || row->indexOf(button)<0) return;
            edit=button;
            if (!edit->graphicsEffect()) {
                appearance=new InactiveEditAppearance;
                appearance->setEnabled(false);
                edit->setGraphicsEffect(appearance);
            }
            connect(edit,&QAbstractButton::toggled,this,[this] {
                if(pending)sync();
                QTimer::singleShot(0,this,[this]{sync();});
            });
            key=new OpenGateEditButton(edit);
            row->insertWidget(row->indexOf(edit)+1,key);
            connect(key,&QAbstractButton::clicked,this,&PairedEditEntry::enter);
            connect(edit,&QAbstractButton::clicked,this,[this] {
                if (!pending && onEdit() && managed()) original();
                sync();
            });
        }
        menus.insert=[this](QMenu &menu,QAction *before,bool show){insertPage(menu,before,show);};
        menus.nativeVisibility=[this](QAction *action){
            if(!action->isCheckable())return;
            if(action==nativeVisibility){sync();return;}
            if(nativeVisibility)disconnect(nativeVisibility,nullptr,this,nullptr);
            nativeVisibility=action;
            connect(action,&QAction::toggled,this,[this]{sync();});
            sync();
        };
        menus.attach(main);
        if (pending && onEdit() && !managed() && !requested) {
            requested=true;
            resume();
        }
        sync();
    }
private:
    void insertPage(QMenu &menu,QAction *before,bool show) {
        auto &action=show?visibility:destination;
        if(action && action->parent()!=&menu)delete action.data();
        if(!action) {
            action=new QAction("Edit OpenGate",&menu);
            action->setObjectName(show?"openGateShowEditPage":"openGateSwitchToPage");
            if(show) {
                action->setCheckable(true);
                action->setChecked(visible);
                connect(action,&QAction::toggled,this,[this](bool enabled) {
                    visible=enabled;
                    sync();
                    if (!preference.isEmpty()) {
                        QDir().mkpath(QFileInfo(preference).absolutePath());
                        if (!AtomicJsonFile::write(preference,{{"show_opengate",visible}}))
                            qWarning("OpenGate could not save the page navigation preference.");
                    }
                });
            } else connect(action,&QAction::triggered,this,&PairedEditEntry::enter);
        }
        if(before!=action)menu.insertAction(before,action);
    }
    void sync() {
        if (!key || !edit) return;
        if(pending && onEdit() && managed())pending=false;
        if(!pending)requested=false;
        const bool active=pending || (onEdit() && managed());
        if(nativeVisibility && edit->isHidden()==nativeVisibility->isChecked())
            edit->setVisible(nativeVisibility->isChecked());
        key->setVisible(visible);
        if (appearance && appearance->isEnabled()!=active) {
            appearance->setEnabled(active);
            edit->update();
        }
        if (edit->isCheckable() && onEdit() && edit->isChecked()==active && !pending) {
            const QSignalBlocker guard(edit);
            const bool exclusive=edit->autoExclusive();
            edit->setAutoExclusive(false);
            edit->setChecked(!active);
            edit->setAutoExclusive(exclusive);
        }
        key->setChecked(active);
    }
    QString preference;
    QPointer<InactiveEditAppearance> appearance;
    QPointer<QAbstractButton> edit;
    QPointer<OpenGateEditButton> key;
    QPointer<QAction> visibility, destination,nativeVisibility;
    PairedPageMenus menus;
    bool visible=true, pending=false, requested=false;
};
}
