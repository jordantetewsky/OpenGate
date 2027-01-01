// SPDX-License-Identifier: MIT
#pragma once
#include <QAbstractButton>
#include <QFocusEvent>
#include <QHelpEvent>
#include <QToolTip>
#include <QFontMetricsF>
#include <QMap>
#include <QPainter>
#include <QMouseEvent>
#include <QResizeEvent>
#include <QtMath>
#include <QWidget>
#include <functional>
#include "speededitorcontrols.h"

namespace Unbound {
// A selectable physical control, with native-editor keycap styling.
// Its checked state indicates editor selection, not a live hardware LED or mode.
class SpeedEditorKey : public QAbstractButton {
public:
    using Tone=SpeedEditorTone;
    SpeedEditorKey(QString id, QString legend, QString alternate, Tone tone,
                   QWidget *parent) : QAbstractButton(parent), alternate(alternate), tone(tone) {
        setObjectName("openGateSpeedEditorKey_" + id);
        setText(legend);frontLabel=alternate;
        setAccessibleName(legend.simplified());
        setToolTip(legend.simplified());
        setCheckable(true);
        setFocusPolicy(Qt::StrongFocus);
        setCursor(Qt::PointingHandCursor);
        setProperty("speedEditorKey", id);
        physicalIndicator=QStringList{"shtl","jog","scrl","snap"}.contains(id);
    }
    Tone keyTone() const { return tone; }
    void setAssignmentPreview(const QString &label,const QString &front,const QString &details,bool mode) {
        mappedLabel=label;frontLabel=front;modeIndicator=mode;setToolTip(details);setAccessibleDescription(details);update();
    }
    QString assignmentLabel() const {return mappedLabel;}
    QString secondaryLegend() const {return alternate;}
    QString secondaryAssignmentLabel() const {return frontLabel;}
    bool hasModeIndicator() const {return modeIndicator;}
    void setDiagramScale(qreal value) {diagramScale=value;update();}
    void setMonitorKey() {monitor=true;}
    void setChordTint(bool value) {chordTint=value;update();}
    void showInput(bool pressed,bool active,bool selectedMode,qreal rotation) {
        if(pressed!=isDown())setDown(pressed);
        if(live!=active || angle!=rotation || modeActive!=selectedMode) {
            live=active;
            modeActive=selectedMode;
            angle=rotation;
            update();
        }
    }
    qreal dialAngle() const {return angle;}
    static qreal gripAngle(qreal rotation) {return rotation+2.356194490192345;}

protected:
    void focusInEvent(QFocusEvent *event) override {
        keyboardFocus=event->reason()==Qt::TabFocusReason || event->reason()==Qt::BacktabFocusReason ||
                      event->reason()==Qt::ShortcutFocusReason;
        QAbstractButton::focusInEvent(event);update();
    }
    void focusOutEvent(QFocusEvent *event) override {
        keyboardFocus=false;QAbstractButton::focusOutEvent(event);update();
    }
    void mousePressEvent(QMouseEvent *event) override {
        keyboardFocus=false;QAbstractButton::mousePressEvent(event);update();
    }
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        auto paintFont=font();
        if(paintFont.pixelSize()>0)paintFont.setPixelSize(qMax(1,qRound(paintFont.pixelSize()*diagramScale)));
        else paintFont.setPointSizeF(paintFont.pointSizeF()*diagramScale);
        painter.setFont(paintFont);
        const qreal em = QFontMetricsF(paintFont).height();
        const qreal line = qMax(1., em * .065);
        const QRectF outer = QRectF(rect()).adjusted(line, line, -line, -line);
        if (tone == Tone::Dial) {
            paintDial(painter, outer, em, line);
            return;
        }
        const QColor face = tone == Tone::White ? QColor("#e5e3df") :
                            tone == Tone::Red ? QColor("#a63740") :
                            tone == Tone::DarkGray ? QColor("#2b2e31") : QColor("#51575b");
        const QColor ink = tone == Tone::White ? QColor("#343536") : QColor("#e3e4e5");
        const qreal radius = em * .22;
        painter.setPen(QPen(QColor("#101112"), line));
        QLinearGradient sides(outer.topLeft(),outer.bottomRight());
        sides.setColorAt(0,face.lighter(125));sides.setColorAt(.35,face.darker(120));sides.setColorAt(1,face.darker(185));
        painter.setBrush(sides);
        painter.drawRoundedRect(outer, radius, radius);
        QRectF top = outer.adjusted(em * .35, em * .14, -em * .35, -em * 1.02);
        if (isDown()) top.translate(0, em * .07);
        // Sloped side walls and a small face highlight follow the physical caps.
        painter.setPen(QPen(face.lighter(135),line*.6));
        painter.drawLine(outer.topLeft()+QPointF(radius,radius),top.topLeft());
        painter.drawLine(outer.bottomLeft()+QPointF(radius,-radius),top.bottomLeft());
        painter.setPen(QPen(face.darker(180),line*.7));
        painter.drawLine(top.bottomRight(),outer.bottomRight()-QPointF(radius,radius));
        painter.setPen(QPen(face.lighter(118), line * .65));
        QLinearGradient surface(top.topLeft(),top.bottomLeft());
        const auto cap=underMouse()?face.lighter(110):face;
        surface.setColorAt(0,cap.lighter(108));surface.setColorAt(.55,cap);surface.setColorAt(1,cap.darker(105));
        painter.setBrush(surface);
        painter.drawRoundedRect(top, radius * .7, radius * .7);
        if(chordTint || (chordMode && isChecked())) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(255,208,65,isChecked()?110:52));
            painter.drawRoundedRect(top,radius*.7,radius*.7);
        }
        painter.setPen(ink);
        auto legendFont = paintFont;
        if (legendFont.pixelSize() > 0)
            legendFont.setPixelSize(qMax(1, qRound(legendFont.pixelSize() * .72)));
        else legendFont.setPointSizeF(legendFont.pointSizeF() * .72);
        legendFont.setWeight(QFont::DemiBold);
        painter.setFont(legendFont);
        const auto caption=frontLabel;
        const auto legendRect=top.adjusted(em*.08,(modeIndicator||physicalIndicator)?em*.30:0,-em*.08,-em*.03);
        painter.setPen(mappedLabel=="Disabled"?ink.darker(135):ink);
        painter.drawText(legendRect,Qt::AlignCenter,mappedLabel.isEmpty()?text():fittedLegend(mappedLabel,legendRect.width(),legendFont));
        if (!caption.isEmpty()) {
            auto small = paintFont;
            if (small.pixelSize() > 0) small.setPixelSize(qMax(1, qRound(small.pixelSize() * .40)));
            else small.setPointSizeF(small.pointSizeF() * .40);
            painter.setFont(small);
            painter.setPen(ink.darker(caption=="Disabled"?135:tone == Tone::White ? 100 : 115));
            const QRectF front(top.left(),top.bottom()+em*.08,top.width(),outer.bottom()-top.bottom()-em*.16);
            painter.drawText(front,
                             Qt::AlignHCenter | Qt::AlignVCenter, fittedLegend(caption,front.width(),small));
        }
        if(modeIndicator||physicalIndicator)paintModeIndicator(painter,top,em,monitor?modeActive:modeIndicator);
        paintSelection(painter, outer, radius, line);
    }
    bool hitButton(const QPoint &point) const override {
        if (tone != Tone::Dial) return rect().contains(point);
        const QPointF distance = QPointF(point) - QRectF(rect()).center();
        const qreal radius = qMin(width(), height()) * .5;
        return distance.x() * distance.x() + distance.y() * distance.y() <= radius * radius;
    }

private:
    bool keyboardFocus=false;
    bool live=false;
    bool chordTint=false;
    bool chordMode=false;
    bool monitor=false,modeActive=false;
    qreal angle=0;
    QString alternate;
    QString mappedLabel,frontLabel;
    bool modeIndicator=false;
    bool physicalIndicator=false;
    qreal diagramScale=1.;
    Tone tone;
    friend class SpeedEditorDiagram;
    static QString fittedLegend(const QString &text,qreal width,const QFont &font) {
        const QFontMetrics metrics(font);
        if(text.contains('\n')) {
            QStringList lines;for(const auto &line:text.split('\n'))lines.append(metrics.elidedText(line,Qt::ElideRight,qRound(width)));
            return lines.join('\n');
        }
        const auto words=text.split(' ',Qt::SkipEmptyParts);QString first;int i=0;
        for(;i<words.size();++i) {
            const auto next=first.isEmpty()?words[i]:first+' '+words[i];
            if(metrics.horizontalAdvance(next)>width)break;
            first=next;
        }
        if(i==words.size())return first;
        if(first.isEmpty())return metrics.elidedText(text,Qt::ElideRight,qRound(width));
        return first+'\n'+metrics.elidedText(words.mid(i).join(' '),Qt::ElideRight,qRound(width));
    }
    static void paintModeIndicator(QPainter &painter,const QRectF &face,qreal em,bool mode) {
        // A mode-assignment symbol, deliberately not a simulated live LED state.
        const QRectF led(face.center().x()-em*.18,face.top()+em*.10,em*.36,em*.12);
        if(mode) {
            const auto glow=led.adjusted(-em*.12,-em*.09,em*.12,em*.09);
            QRadialGradient halo(glow.center(),glow.width()*.5);
            halo.setColorAt(0,QColor(255,44,52,145));halo.setColorAt(1,QColor(255,44,52,0));
            painter.setPen(Qt::NoPen);painter.setBrush(halo);painter.drawEllipse(glow);
        }
        painter.setPen(QPen(QColor(mode?"#ffadb1":"#4b4b4b"),qMax(.6,em*.035)));
        painter.setBrush(QColor(mode?"#ff3946":"#252525"));
        painter.drawRoundedRect(led,em*.04,em*.04);
    }
    void paintSelection(QPainter &painter, const QRectF &rect, qreal radius, qreal line) {
        if(live) {
            painter.setBrush(Qt::NoBrush);
            painter.setPen(QPen(isDown()?QColor("#54dbff"):QColor("#f0ac4c"),qMax(1.5,line*2)));
            painter.drawRoundedRect(rect,radius,radius);
            return;
        }
        if (!isChecked() && !keyboardFocus) return;
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(QColor(chordMode?"#ffd141":"#f0f0f0"), line * 1.7,
                            isChecked() ? Qt::SolidLine : Qt::DashLine));
        painter.drawRoundedRect(rect, radius, radius);
    }
    void paintDial(QPainter &painter, QRectF outer, qreal em, qreal line) {
        const qreal diameter = qMin(outer.width(), outer.height());
        outer = QRectF(outer.center() - QPointF(diameter / 2, diameter / 2),
                       QSizeF(diameter, diameter));
        painter.setPen(QPen(QColor("#08090a"), line * 1.6));
        painter.setBrush(QColor("#17191b"));
        painter.drawEllipse(outer);
        const auto face = outer.adjusted(em * .24, em * .24, -em * .24, -em * .24);
        QLinearGradient finish(face.topLeft(), face.bottomRight());
        finish.setColorAt(0, QColor("#35383b"));
        finish.setColorAt(1, QColor("#141618"));
        painter.setPen(QPen(QColor("#44474a"), line));
        painter.setBrush(finish);
        painter.drawEllipse(face);
        const qreal recess = diameter * .11;
        const auto position=gripAngle(angle);
        const QPointF center=face.center()+QPointF(qCos(position),qSin(position))*(diameter*.282842712474619);
        QRadialGradient grip(center, recess);
        grip.setColorAt(0, QColor("#101214"));
        grip.setColorAt(.75, QColor("#25282a"));
        grip.setColorAt(1, QColor("#303336"));
        painter.setPen(Qt::NoPen);
        painter.setBrush(grip);
        painter.drawEllipse(center, recess, recess);
        if(!mappedLabel.isEmpty()) {
            auto labelFont=painter.font();
            if(labelFont.pixelSize()>0)labelFont.setPixelSize(qMax(1,qRound(labelFont.pixelSize()*.72)));
            else labelFont.setPointSizeF(labelFont.pointSizeF()*.72);
            painter.setFont(labelFont);painter.setPen(QColor("#e3e4e5"));
            const auto labelRect=face.adjusted(diameter*.16,diameter*.25,-diameter*.16,-diameter*.25);
            painter.drawText(labelRect,Qt::AlignCenter,fittedLegend(mappedLabel,labelRect.width(),labelFont));
        }
        paintSelection(painter, outer, diameter / 2, line);
    }
};

// Owns the device diagram and selection only; profile and dispatch owners live outside it.
class SpeedEditorDiagram : public QWidget {
public:
    explicit SpeedEditorDiagram(QWidget *parent = nullptr) : QWidget(parent) {
        setObjectName("openGateSpeedEditorDiagram");
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        const auto add = [&](QString id, QString text, QString alternate,
                             SpeedEditorTone tone, qreal x, qreal y, qreal width = 1., qreal height = 1.) {
            auto key = new SpeedEditorKey(id, text, alternate, tone, this);
            keys.insert(id, key);
            positions.append({key, QRectF(x, y, width, height)});
            connect(key, &QAbstractButton::clicked, this, [this, id](bool checked) {
                if(chordSelected){chordSelected(id,checked);return;}
                setSelectedKey(checked?id:QString());
                if (selected) selected(current);
            });
        };
        visitSpeedEditorControls(add);
        setSelectedKey("roll");
    }
    QString selectedKey() const { return current; }
    void showChords(const QStringList &members,const QSet<QString> &assigned) {
        for(auto it=keys.begin();it!=keys.end();++it) {
            auto *key=it.value();
            key->chordMode=bool(chordSelected);
            key->setEnabled(!chordSelected || (it.key()!="dial" && !speedEditorNativeMode(it.key())));
            key->setChecked(chordSelected?members.contains(it.key()):it.key()==current);
            key->setChordTint(chordSelected && assigned.contains(it.key()));
        }
    }
    std::function<void(QString,bool)> chordSelected;
    void makeMonitor() {
        monitor=true;
        setSelectedKey({});
        setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Ignored);
        setFocusPolicy(Qt::NoFocus);
        for(auto *key:keys) {
            key->setMonitorKey();
            key->setFocusPolicy(Qt::NoFocus);
            key->setCursor(Qt::ArrowCursor);
            key->setAttribute(Qt::WA_TransparentForMouseEvents);
        }
        arrange();
    }
    void showInput(const QStringList &held,const QString &last,const QString &mode,qreal angle,bool turning) {
        if(!monitor)return;
        for(auto it=keys.cbegin();it!=keys.cend();++it) {
            const bool dial=it.key()=="dial";
            const bool pressed=held.contains(it.key()) || (dial && turning);
            it.value()->showInput(pressed,pressed || it.key()==last,it.key()==mode,dial?angle:0);
        }
    }
    bool setSelectedKey(const QString &id) {
        auto key = keys.value(id);
        if (!id.isEmpty() && !key) return false;
        current = id;
        for(auto candidate:keys)candidate->setChecked(candidate==key);
        return true;
    }
    void clearSelection() {
        if(chordSelected){chordSelected({},false);return;}
        if(current.isEmpty())return;
        setSelectedKey({});
        for(auto key:keys)key->clearFocus();
        if(selected)selected(current);
    }
    SpeedEditorKey *button(const QString &id) const { return keys.value(id); }
    QStringList keyIds() const { return keys.keys(); }
    std::function<void(QString)> selected;
    QSize minimumSizeHint() const override {
        if(monitor)return {0,0};
        const qreal unit = QFontMetricsF(font()).height() * 3.3;
        return QSize(qCeil(12.1 * unit), qCeil(7.1 * unit));
    }
    QSize sizeHint() const override { return minimumSizeHint(); }

protected:
    bool event(QEvent *event) override {
        if(monitor && event->type()==QEvent::ToolTip) {
            const auto *help=static_cast<QHelpEvent *>(event);
            for(const auto &position:positions) {
                const auto bounds=position.key->geometry();
                if(!bounds.contains(help->pos()))continue;
                QToolTip::showText(help->globalPos(),position.key->toolTip(),this,bounds);
                return true;
            }
            QToolTip::hideText();
            event->ignore();
            return true;
        }
        return QWidget::event(event);
    }
    void mousePressEvent(QMouseEvent *event) override {
        if(event->button()==Qt::LeftButton && deviceRect().contains(event->localPos())){clearSelection();event->accept();return;}
        QWidget::mousePressEvent(event);
    }
    void resizeEvent(QResizeEvent *) override { arrange(); }
    void changeEvent(QEvent *event) override {
        QWidget::changeEvent(event);
        if (event->type() == QEvent::FontChange) {
            updateGeometry();
            arrange();
        }
    }
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const auto bounds = deviceRect();
        const qreal em = QFontMetricsF(font()).height();
        painter.setPen(QPen(QColor("#191a1c"), qMax(1., em * .065)));
        painter.setBrush(QColor("#3a3c3f"));
        painter.drawRoundedRect(bounds, em * .65, em * .65);
    }

private:
    struct Position { SpeedEditorKey *key; QRectF units; };
    QList<Position> positions;
    QMap<QString, SpeedEditorKey *> keys;
    QString current;
    bool monitor=false;
    QRectF deviceRect() const {
        const qreal unit = qMin(width() / 12.1, height() / 7.1);
        const QSizeF size(unit * 12.1, unit * 7.1);
        return QRectF((width() - size.width()) / 2, (height() - size.height()) / 2,
                      size.width(), size.height());
    }
    void arrange() {
        const auto bounds = deviceRect();
        const qreal unit = bounds.width() / 12.1;
        const QPointF origin = bounds.topLeft() + QPointF(unit * .35, unit * .35);
        const qreal gap = unit * .045;
        for (const auto &position : positions) {
            const auto r = position.units;
            position.key->setDiagramScale(qMax(monitor?.18:1.,unit/(QFontMetricsF(font()).height()*3.3)));
            position.key->setGeometry(QRectF(origin + QPointF(r.x() * unit, r.y() * unit),
                                              QSizeF(r.width() * unit - gap, r.height() * unit - gap)).toAlignedRect());
        }
    }
};
} // namespace Unbound
