// SPDX-License-Identifier: MIT
#pragma once
#include "colorpresetmenu.h"
#include <QButtonGroup>
#include <QScrollArea>
#include <QToolButton>

namespace Unbound {
// Custom marker swatches follow the native Color row. A large palette scrolls
// within the available rows without pushing the editor buttons offscreen.
class MarkerSwatchStrip : public QScrollArea {
public:
    MarkerSwatchStrip(QWidget *parent,const ColorPalette &palette,const QString &selected,
                      std::function<void(const ColorPreset &)> choose,int spacing=22)
        :QScrollArea(parent),cell(qBound(16,spacing,32)) {
        setObjectName("openGateMarkerPalette");
        setFrameShape(QFrame::NoFrame);
        setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setFocusPolicy(Qt::NoFocus);
        setWidget(new QWidget);
        widget()->setAutoFillBackground(false);
        viewport()->setAutoFillBackground(false);
        const auto &state=palette.state();
        ColorPresetMenu::addCategoryRows(state.categories,state.presets,state.presets.size(),
            [](const QString &){},[&](int i){
                const auto &paint=state.presets[i];
                auto *button=new Swatch(widget(),paint,cell);
                button->setChecked(paint.id==selected);
                buttons.append(button);
                group.addButton(button);
                connect(button,&QToolButton::clicked,this,[paint,choose]{choose(paint);});
            });
    }
    void alignWithNative(int inset) {
        if(viewportMargins().left()==inset && viewportMargins().right()==20)return;
        setViewportMargins(inset,0,20,0);
        reflow();
    }
    int cellSize() const {return cell;}
    int heightForWidth(int width) const override {
        const int columns=qMax(1,width/cell);
        return cell*qMin(4,(buttons.size()+columns-1)/columns);
    }
    void clearSelection() {
        if(auto *button=group.checkedButton()) {
            group.setExclusive(false);
            button->setChecked(false);
            group.setExclusive(true);
        }
    }
protected:
    void resizeEvent(QResizeEvent *event) override {
        QScrollArea::resizeEvent(event);
        reflow();
    }
private:
    void reflow() {
        const int columns=qMax(1,viewport()->width()/cell);
        widget()->resize(viewport()->width(),cell*((buttons.size()+columns-1)/columns));
        for(int i=0;i<buttons.size();++i)buttons[i]->move(i%columns*cell,i/columns*cell);
    }
    int cell;
    class Swatch : public QToolButton {
    public:
        Swatch(QWidget *parent,ColorPreset value,int cell):QToolButton(parent),preset(std::move(value)) {
            setObjectName("openGateMarkerSwatch_"+preset.id);
            setAccessibleName(preset.name);
            setToolTip(preset.name);
            setCheckable(true);
            setEnabled(preset.opaque());
            setFixedSize(cell,cell);
            setFocusPolicy(Qt::NoFocus);
        }
    protected:
        void paintEvent(QPaintEvent *) override {
            QPainter p(this);
            p.setRenderHint(QPainter::Antialiasing);
            p.translate(width()*.5,height()*.5);
            p.scale(.6,.6);
            p.translate(-11,-11);
            QPainterPath shape;
            shape.moveTo(4,3);
            shape.lineTo(18,3);
            shape.lineTo(18,14);
            shape.lineTo(11,19);
            shape.lineTo(4,14);
            shape.closeSubpath();
            p.save();
            p.setClipPath(shape);
            paint.fill(p,shape.boundingRect(),preset,{},ColorDisplaySettings::showTextures());
            p.restore();
            p.setPen(QPen(isChecked() || underMouse()?Qt::white:Qt::black,isChecked()?2:1));
            p.drawPath(shape);
        }
    private:
        ColorPreset preset;
        ColorPresetPaint paint;
    };
    QButtonGroup group;
    QVector<QToolButton *> buttons;
};
}
