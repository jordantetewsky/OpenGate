// SPDX-License-Identifier: MIT
#pragma once
#include "keyboardchordprofiles.h"
#include "diagnostics.h"
#include <QImage>
#include <QJsonObject>
#include <QKeySequence>
#include <QMap>
#include <QPainter>
#include <QTimer>
#include <QWidget>
#include <algorithm>
#include <vector>

namespace Unbound {
// Paints keyboard gesture layers over measured native ANSI key boundaries. The
// native diagram remains the sole owner of selection and pointer handling.
class KeyboardLayerArtwork : public QWidget {
public:
    explicit KeyboardLayerArtwork(QWidget *keyboard):QWidget(keyboard),keyboard(keyboard) {
        setObjectName("openGateDoubleTapArtwork");setAttribute(Qt::WA_TransparentForMouseEvents);
        setAttribute(Qt::WA_NoSystemBackground);hide();
    }
    void measure() {
        if(!keyboard || !keyboard->isVisible() || keyboard->width()*qint64(keyboard->height())>4000000)return;
        const auto image=captureNative();
        auto measured=detect(image);
        if(measured.isEmpty())measured=detect(image,34);
        if(measured.isEmpty()!=keyRects.isEmpty() || !measurementReported) {
            logEvent("keyboard.layer.artwork.measured",{{"keys",measured.size()},{"width",image.width()},{"height",image.height()}});
            measurementReported=true;
        }
        keyRects=std::move(measured);updateNativeStroke(image);setGeometry(keyboard->rect());update();
    }
    void setLayer(const QJsonObject &bindings,const QKeySequence &selected) {
        if(!chordMode && assignments==bindings && selection==selected)return;
        chordMode=false;
        if(selection!=selected)selectionStroke=QImage();
        assignments=bindings;selection=selected;update();
    }
    void showGestureSpeed(const QKeySequence &key,int mods,bool regular) {
        const int code=key.count()==1 && modifiers(key[0])==mods?physical(key[0]):0;
        if(!code) {
            if(gestureKey && regular)hide();
            gestureKey=0;
            if(!regular)update();
            return;
        }
        if(gestureKey==code && !isHidden() && size()==keyboard->size())return;
        gestureKey=code;
        if(keyRects.isEmpty() || size()!=keyboard->size()) {
            setGeometry(keyboard->rect());
            QTimer::singleShot(0,this,[this]{if(gestureKey)measure();});
        }
        show();
        update();
    }
    void setChords(const QJsonObject &bindings,const KeyboardChord &active) {
        if(chordMode && chordBindings==bindings && activeChord.keys==active.keys && activeChord.modifiers==active.modifiers)return;
        chordMode=true;chordBindings=bindings;activeChord=active;update();
    }
    void refreshStroke() {
        if(!keyboard || !keyboard->isVisible() || keyboard->width()*qint64(keyboard->height())>4000000)return;
        updateNativeStroke(captureNative());update();
    }
    static QImage blueSelectionStroke(const QImage &image) {
        return selectionStrokeImage(image,true);
    }
    static QImage neutralSelectionStroke(const QImage &image) {
        return selectionStrokeImage(image,false);
    }
    static QImage selectionStrokeImage(const QImage &image,bool blue) {
        QImage stroke(image.size(),QImage::Format_ARGB32_Premultiplied);stroke.fill(Qt::transparent);
        // The native diagram paints its last key red. Double Tap recolors that
        // stroke; Chords removes it before painting the complete selection.
        const int left=qRound(image.height()*.4);
        for(int y=0;y<image.height();++y)for(int x=left;x<image.width();++x){
            const auto pixel=image.pixel(x,y);
            const int r=qRed(pixel),g=qGreen(pixel),b=qBlue(pixel);
            if(r<(blue?75:48) || r-g<(blue?24:12) || r-b<(blue?24:12))continue;
            const int intensity=std::clamp(r,95,255);
            stroke.setPixelColor(x,y,blue?QColor(qRound(intensity*.32),qRound(intensity*.68),intensity):QColor(12,12,14));
        }
        return stroke;
    }
    static QMap<int,QRect> detect(const QImage &image,int dark=28) {
        const int width=image.width(),height=image.height();
        if(width<400 || height<100 || qint64(width)*height>4000000)return {};
        std::vector<unsigned char> mask(std::size_t(width)*height);
        for(int y=0;y<height;++y)for(int x=0;x<width;++x) {
            const auto pixel=image.pixel(x,y);
            mask[std::size_t(y)*width+x]=(qRed(pixel)<dark && qGreen(pixel)<dark && qBlue(pixel)<dark) ||
                (qRed(pixel)>120 && qGreen(pixel)<75 && qBlue(pixel)<75);
        }
        QMap<int,QList<QRect>> rows;
        std::vector<int> pending;
        for(int index=0;index<width*height;++index) {
            if(!mask[index])continue;
            mask[index]=0;pending.clear();pending.push_back(index);
            int left=index%width,right=left,top=index/width,bottom=top;
            for(std::size_t i=0;i<pending.size();++i) {
                const int x=pending[i]%width,y=pending[i]/width;
                left=std::min(left,x);right=std::max(right,x);top=std::min(top,y);bottom=std::max(bottom,y);
                for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx) {
                    const int nx=x+dx,ny=y+dy;
                    if(nx<0 || nx>=width || ny<0 || ny>=height)continue;
                    const int next=ny*width+nx;if(mask[next]){mask[next]=0;pending.push_back(next);}
                }
            }
            if(left<height*0.4 || right-left<height*0.075 || bottom-top<height*0.05 || bottom-top>height*0.4)continue;
            int row=top;for(const auto existing:rows.keys())if(std::abs(existing-top)<=2){row=existing;break;}
            rows[row].append(QRect(QPoint(left,top),QPoint(right,bottom)));
        }
        const int K=Qt::KeypadModifier;
        const QList<QList<int>> keys{
            {Qt::Key_Escape,Qt::Key_F1,Qt::Key_F2,Qt::Key_F3,Qt::Key_F4,Qt::Key_F5,Qt::Key_F6,Qt::Key_F7,Qt::Key_F8,Qt::Key_F9,Qt::Key_F10,Qt::Key_F11,Qt::Key_F12,0,Qt::Key_F13,Qt::Key_F14,Qt::Key_F15,Qt::Key_F16,Qt::Key_F17,Qt::Key_F18,Qt::Key_F19},
            {Qt::Key_QuoteLeft,Qt::Key_1,Qt::Key_2,Qt::Key_3,Qt::Key_4,Qt::Key_5,Qt::Key_6,Qt::Key_7,Qt::Key_8,Qt::Key_9,Qt::Key_0,Qt::Key_Minus,Qt::Key_Equal,Qt::Key_Backspace,0,Qt::Key_Home,Qt::Key_PageUp,Qt::Key_NumLock,K|Qt::Key_Equal,K|Qt::Key_Slash,K|Qt::Key_Asterisk},
            {Qt::Key_Tab,Qt::Key_Q,Qt::Key_W,Qt::Key_E,Qt::Key_R,Qt::Key_T,Qt::Key_Y,Qt::Key_U,Qt::Key_I,Qt::Key_O,Qt::Key_P,Qt::Key_BracketLeft,Qt::Key_BracketRight,Qt::Key_Backslash,Qt::Key_Delete,Qt::Key_End,Qt::Key_PageDown,K|Qt::Key_7,K|Qt::Key_8,K|Qt::Key_9,K|Qt::Key_Minus},
            {Qt::Key_CapsLock,Qt::Key_A,Qt::Key_S,Qt::Key_D,Qt::Key_F,Qt::Key_G,Qt::Key_H,Qt::Key_J,Qt::Key_K,Qt::Key_L,Qt::Key_Semicolon,Qt::Key_Apostrophe,Qt::Key_Return,K|Qt::Key_4,K|Qt::Key_5,K|Qt::Key_6,K|Qt::Key_Plus},
            {0,Qt::Key_Z,Qt::Key_X,Qt::Key_C,Qt::Key_V,Qt::Key_B,Qt::Key_N,Qt::Key_M,Qt::Key_Comma,Qt::Key_Period,Qt::Key_Slash,0,Qt::Key_Up,K|Qt::Key_1,K|Qt::Key_2,K|Qt::Key_3,K|Qt::Key_Enter},
            {0,0,0,Qt::Key_Space,0,0,0,Qt::Key_Left,Qt::Key_Down,Qt::Key_Right,K|Qt::Key_0,K|Qt::Key_Period}};
        // Require every row and every boundary. Unrecognized keyboard layouts
        // remain usable with their native paint and the Active Key assignment.
        if(rows.size()!=keys.size())return {};
        QMap<int,QRect> result;int rowIndex=0;
        for(auto row:rows) {
            const auto &expected=keys[rowIndex++];if(row.size()!=expected.size())return {};
            std::sort(row.begin(),row.end(),[](const QRect &a,const QRect &b){return a.left()<b.left();});
            for(int i=0;i<row.size();++i)if(expected[i])result.insert(expected[i],row[i]);
        }
        return result;
    }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
        if(gestureKey) {
            const auto rect=keyRects.value(gestureKey);
            if(rect.isValid()) {
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(218,221,228));
                p.drawEllipse(rect.topRight()+QPoint(-7,7),3,3);
            }
            return;
        }
        if(chordMode){paintChords(p);return;}
        for(auto it=assignments.begin();it!=assignments.end();++it) {
            const auto key=QKeySequence::fromString(it.key(),QKeySequence::PortableText);
            if(key.count()!=1 || modifiers(key[0])!=modifiers(selection.count()==1?selection[0]:0))continue;
            const auto rect=keyRects.value(physical(key[0]));if(!rect.isValid())continue;
            p.setPen(Qt::NoPen);p.setBrush(QColor(52,132,220,57));p.drawRoundedRect(rect.adjusted(1,1,-1,-1),3,3);
        }
        if(!selectionStroke.isNull())p.drawImage(0,0,selectionStroke);
        if(selection.count()==1) {
            const auto rect=keyRects.value(physical(selection[0]));if(rect.isValid()) {
                p.setPen(QPen(QColor(94,172,255),3));p.setBrush(Qt::NoBrush);p.drawRoundedRect(rect.adjusted(0,0,0,0),3,3);
            }
        }
    }
private:
    QImage captureNative() const {
        // Match the native backing scale so Retina antialiasing cannot break
        // the thin closed key contours before measuring their logical bounds.
        const qreal scale=qBound(qreal(1),keyboard->devicePixelRatioF(),qreal(2));
        QImage image(keyboard->size()*scale,QImage::Format_RGB32);image.setDevicePixelRatio(scale);
        image.fill(keyboard->palette().color(QPalette::Window));
        keyboard->render(&image,QPoint(),QRegion(),QWidget::DrawWindowBackground);
        if(scale!=1)image=image.scaled(keyboard->size(),Qt::IgnoreAspectRatio,Qt::SmoothTransformation);
        image.setDevicePixelRatio(1);return image;
    }
    void updateNativeStroke(const QImage &image){if(chordMode)neutralStroke=neutralSelectionStroke(image);else selectionStroke=blueSelectionStroke(image);}
    void paintChords(QPainter &p) {
        if(!neutralStroke.isNull())p.drawImage(0,0,neutralStroke);
        QHash<int,int> counts;QSet<int> partners;
        for(auto it=chordBindings.begin();it!=chordBindings.end();++it){const auto chord=KeyboardChord::decode(it.key());for(int key:chord.keys)++counts[key];if(chord.modifiers==activeChord.modifiers && activeChord.keys.size()==1 && chord.keys.contains(*activeChord.keys.begin()))partners.unite(chord.keys);}
        for(auto it=counts.begin();it!=counts.end();++it){const auto rect=keyRects.value(it.key());if(!rect.isValid())continue;
            p.setPen(Qt::NoPen);p.setBrush(QColor(200,154,55,65));p.drawRoundedRect(rect.adjusted(1,1,-1,-1),3,3);
            const auto text=QString::number(it.value());const int width=p.fontMetrics().horizontalAdvance(text)+4,height=p.fontMetrics().height();
            const QRect badge(rect.right()-width-3,rect.bottom()-height-2,width,height);
            p.save();p.setClipRect(rect.adjusted(2,2,-2,-2));
            p.fillRect(badge,QColor(62,52,33));p.setPen(QColor(245,194,85));p.drawText(badge,Qt::AlignCenter,text);p.restore();
            if(partners.contains(it.key()) && !activeChord.keys.contains(it.key())){p.setPen(QPen(QColor(176,139,60),1));p.setBrush(Qt::NoBrush);p.drawRoundedRect(rect,3,3);}}
        QList<QRect> selected;
        for(int key:activeChord.keys){const auto rect=keyRects.value(key);if(rect.isValid())selected.append(rect);}
        std::sort(selected.begin(),selected.end(),[](const QRect &a,const QRect &b){return a.center().x()<b.center().x();});
        p.setPen(QPen(QColor(236,185,72),2));p.setBrush(Qt::NoBrush);
        for(const auto &rect:selected)p.drawRoundedRect(rect.adjusted(1,1,-1,-1),3,3);
        for(int i=1;i<selected.size();++i){const auto a=selected[i-1],b=selected[i];const int gap=b.left()-a.right();if(std::abs(a.center().y()-b.center().y())<=2 && gap>=1 && gap<12)p.drawLine(QPoint(a.right()-1,a.center().y()),QPoint(b.left()+1,b.center().y()));}
    }
    bool chordMode=false,measurementReported=false;QJsonObject chordBindings;KeyboardChord activeChord;
    QWidget *keyboard;
    int gestureKey=0;
    QMap<int,QRect> keyRects;
    QImage selectionStroke,neutralStroke;
    QJsonObject assignments;
    QKeySequence selection;
    static int modifiers(int key){return key&(int(Qt::KeyboardModifierMask)&~int(Qt::KeypadModifier));}
    static int physical(int key){return key&~(int(Qt::KeyboardModifierMask)&~int(Qt::KeypadModifier));}
};
}
