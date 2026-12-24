// SPDX-License-Identifier: MIT
#pragma once
#include "atomicjsonfile.h"
#include "settingsprofile.h"
#include <QAbstractButton>
#include <QBoxLayout>
#include <QMenu>
#include <QPainter>
#include <QPainterPath>
#include <QPointer>
#include <QTimer>
#include <functional>

namespace Unbound {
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
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        if (!p.isActive()) return;
        p.setRenderHint(QPainter::Antialiasing);
        const bool lit=isChecked() || underMouse();
        if (lit) p.fillRect(rect(), QColor(0,0,0,isChecked()?255:65));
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
    void loadPreference() {
        const auto workspace=qEnvironmentVariable("UNBOUND_WORKSPACE_FILE");
        preference=workspace.isEmpty() ? settingsProfilePath("PageNavigation.json")
                                       : QFileInfo(workspace).dir().filePath("PageNavigation.json");
        QFile file(preference);
        if (file.open(QIODevice::ReadOnly))
            visible=QJsonDocument::fromJson(file.readAll()).object()["show_opengate"].toBool(true);
    }
    void abandonForQuit() {
        if (edit) disconnect(edit,nullptr,this,nullptr);
        if (key) disconnect(key,nullptr,this,nullptr);
        if (visibility) disconnect(visibility,nullptr,this,nullptr);
        edit=nullptr;
        key=nullptr;
        visibility=nullptr;
        pending=false;
    }
    void detach() {
        if (edit) {
            disconnect(edit,nullptr,this,nullptr);
            if (onEdit && onEdit() && edit->isCheckable()) {
                const QSignalBlocker guard(edit);
                edit->setChecked(true);
            }
        }
        delete key.data();
        delete visibility.data();
        edit=nullptr;
        pending=false;
        searched=false;
    }
    void refresh(QWidget *main, QWidget *footer) {
        if (!main || !footer || !onEdit || !managed) return;
        auto *button=footer->findChild<QAbstractButton *>("buttonConformPanel");
        if (edit != button || !key) {
            detach();
            if (!button) return;
            auto *row=qobject_cast<QBoxLayout *>(button->parentWidget()->layout());
            if (!row || row->indexOf(button)<0) return;
            edit=button;
            connect(edit,&QAbstractButton::toggled,this,[this] {
                QTimer::singleShot(0,this,[this]{sync();});
            });
            key=new OpenGateEditButton(edit);
            row->insertWidget(row->indexOf(edit)+1,key);
            connect(key,&QAbstractButton::clicked,this,[this] {
                if (onEdit()) {
                    if (!managed()) resume();
                } else {
                    pending=true;
                    edit->click();
                    QTimer::singleShot(1500,this,[this]{pending=false;});
                }
                sync();
            });
            connect(edit,&QAbstractButton::clicked,this,[this] {
                if (!pending && onEdit() && managed()) original();
                sync();
            });
        }
        if (!visibility && !searched) {
            searched=true;
            for (auto *menu:main->findChildren<QMenu *>()) {
                auto title=menu->title();
                if (title.remove('&')!="Show Page") continue;
                const auto actions=menu->actions();
                for (int i=0;i<actions.size();++i) {
                    auto name=actions[i]->text();
                    if (name.remove('&').section('\t',0,0).trimmed()!="Edit") continue;
                    visibility=new QAction("OpenGate",menu);
                    visibility->setObjectName("openGateShowEditPage");
                    visibility->setCheckable(true);
                    visibility->setChecked(visible);
                    menu->insertAction(actions.value(i+1),visibility);
                    connect(visibility,&QAction::toggled,this,[this](bool show) {
                        visible=show;
                        sync();
                        if (!preference.isEmpty()) {
                            QDir().mkpath(QFileInfo(preference).absolutePath());
                            if (!AtomicJsonFile::write(preference,{{"show_opengate",visible}}))
                                qWarning("OpenGate could not save the page navigation preference.");
                        }
                    });
                    break;
                }
                if (visibility) break;
            }
        }
        if (pending && onEdit()) {
            pending=false;
            if (!managed()) resume();
        }
        sync();
    }
private:
    void sync() {
        if (!key || !edit) return;
        const bool active=onEdit() && managed();
        key->setVisible(visible);
        key->setChecked(active);
        if (edit->isCheckable() && onEdit() && edit->isChecked()==active) {
            const QSignalBlocker guard(edit);
            const bool exclusive=edit->autoExclusive();
            edit->setAutoExclusive(false);
            edit->setChecked(!active);
            edit->setAutoExclusive(exclusive);
        }
    }
    QString preference;
    QPointer<QAbstractButton> edit;
    QPointer<OpenGateEditButton> key;
    QPointer<QAction> visibility;
    bool visible=true, pending=false, searched=false;
};
}
