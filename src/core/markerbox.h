// SPDX-License-Identifier: MIT
#pragma once
#include "markerboxfields.h"
#include "markerboxfieldmenu.h"
#include "markerboxcontrol.h"
#include "markerboxeditor.h"
#include "markerboxscale.h"
#include "colorpresetpaint.h"
#include <QFrame>
#include <QApplication>
#include <QCloseEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QTextEdit>
#include <QToolButton>
#include <functional>
#include <utility>
#include <QtMath>

namespace Unbound {
// A standard QSizeGrip resizes the enclosing window. A pinned box must
// resize only itself, even when nested in a managed timeline.
class MarkerBoxGrip : public QWidget {
public:
    std::function<void()> resizeStarted;
    explicit MarkerBoxGrip(QWidget *parent):QWidget(parent) {
        setCursor(Qt::SizeFDiagCursor);
        setFixedSize(14,14);
    }
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        painter.setPen(QColor(230,232,236,130));
        for(int inset:{4,8,12})painter.drawLine(13-inset,13,13,13-inset);
    }
    void mousePressEvent(QMouseEvent *event) override {
        if(event->button()!=Qt::LeftButton)return;
        if(resizeStarted)resizeStarted();
        origin=event->globalPos();
        size=parentWidget()->size();
    }
    void mouseMoveEvent(QMouseEvent *event) override {
        if(!(event->buttons()&Qt::LeftButton))return;
        const auto change=event->globalPos()-origin;
        parentWidget()->resize(size+QSize(change.x(),change.y()));
    }
private:
    QPoint origin;
    QSize size;
};
class MarkerBox : public QFrame {
public:
    enum class Placement {Pinned,Unpinned,Floating,Docked};
    std::function<void(Placement)> place;
    std::function<void(QPoint)> dropped;
    std::function<void()> dismissed;
    std::function<void()> engaged;
    std::function<void()> edit;
    std::function<void(const MarkerText &,const MarkerText &)> commit;
    std::function<void(const MarkerText &)> draftChanged;
    std::function<void()> previewChanged;
    std::function<void(bool)> editingFinished;
    std::function<void()> resized;
    std::function<void()> scaleChanged;
    bool behindClips=false;
    std::function<void(QString,bool)> selectField;
    explicit MarkerBox(QWidget *parent,MarkerBoxFields &fields):QFrame(parent),fields(fields) {
        setObjectName("openGateMarkerBox");
        setMinimumSize(230,112);
        resize(330,156);
        setFrameShape(QFrame::NoFrame);
        // Qt accelerates opaque child moves by copying backing-store pixels.
        // A changing playhead mask can leave fragments of the old box in that copy.
        setAttribute(Qt::WA_OpaquePaintEvent,false);
        setAttribute(Qt::WA_NoMousePropagation);
        installEventFilter(this);
        setFocusPolicy(Qt::NoFocus);
        auto *layout=new QVBoxLayout(this);
        normalFont=font();
        layout->setContentsMargins(8,5,8,4);
        layout->setSpacing(3);
        bar=new QHBoxLayout;
        bar->setSpacing(1);
        layout->addLayout(bar);
        title=new QLabel(this);
        title->setObjectName("openGateMarkerBoxHandle");
        title->setTextFormat(Qt::PlainText);
        title->setStyleSheet("color:#e4e5e8; background:transparent; padding-left:5px;");
        title->setMinimumWidth(12);
        title->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
        title->setFixedHeight(24);
        title->setCursor(Qt::OpenHandCursor);
        title->installEventFilter(this);
        auto *close=new MarkerBoxControl(this,MarkerBoxControl::Close,"Close Marker Box");
        pin=new MarkerBoxControl(this,MarkerBoxControl::Timecode,"Pin to Timecode");
        above=new MarkerBoxControl(this,MarkerBoxControl::KeepAbove,"Float Above Panels");
        bar->addWidget(close);
        bar->addWidget(pin);
        bar->addWidget(above);
        bar->addWidget(title,1);
        auto *options=new MarkerBoxControl(this,MarkerBoxControl::Fields,tr("Marker Box Fields"));
        options->setObjectName("openGateMarkerBoxFieldButton");
        bar->addWidget(options);
        auto *fieldMenu=new MarkerBoxFieldMenu(this);
        connect(options,&QToolButton::clicked,this,[this,options,fieldMenu]{
            engage();
            fieldMenu->populate(content,this->fields);
            const auto offset=options->width()-fieldMenu->sizeHint().width();
            fieldMenu->popup(options->mapToGlobal({offset,options->height()}));
        });
        connect(close,&QToolButton::clicked,this,[this]{if(dismissed)dismissed();});
        connect(pin,&QToolButton::clicked,this,[this](bool checked){
            engage();
            if(place)place(checked?Placement::Pinned:Placement::Unpinned);
        });
        connect(above,&QToolButton::clicked,this,[this](bool checked){
            engage();
            if(place)place(checked?Placement::Floating:mode);
        });
        auto *menu=new QMenu(this);
        menu->setProperty("unboundOwnMenu",true);
        setContextMenuPolicy(Qt::CustomContextMenu);
        connect(this,&QWidget::customContextMenuRequested,this,[this,menu](QPoint at){menu->popup(mapToGlobal(at));});
        connect(menu,&QMenu::aboutToShow,this,[this,menu,options]{
            engage();
            menu->clear();
            if(!place)return;
            connect(menu->addAction("Edit Marker"),&QAction::triggered,this,[this]{if(edit)edit();});
            connect(menu->addAction("Dock at Timeline Edge"),&QAction::triggered,this,[this]{place(Placement::Docked);});
            connect(menu->addAction("Float"),&QAction::triggered,this,[this]{place(Placement::Floating);});
            auto *follow=menu->addAction("Scale with Timeline Zoom");
            follow->setCheckable(true);
            follow->setChecked(scale.follows);
            connect(follow,&QAction::triggered,this,[this](bool on){
                scale.follows=on;
                scale.expanded=false;
                if(scaleChanged)scaleChanged();
            });
            auto *behind=menu->addAction("Behind Clips");
            behind->setCheckable(true);
            behind->setChecked(behindClips);
            connect(behind,&QAction::triggered,this,[this](bool enabled){
                behindClips=enabled;
                if(resized)resized();
            });
            menu->addSeparator();
            auto *fieldAction=menu->addAction(tr("Marker Box Fields"));
            connect(fieldAction,&QAction::triggered,options,&QToolButton::click);
        });
        editor=new MarkerBoxEditor(this);
        fields.observe(this,[this]{refreshFields();});
        editor->changed=[this](const MarkerText &text){
            content.text=text;
            refreshFields();
            if(editor->draft() && draftChanged)draftChanged(text);
            if(editor->draft() && previewChanged)previewChanged();
        };
        editor->finished=[this](bool save){
            if(previewChanged)previewChanged();
            const auto finish=editingFinished;
            if(finish)finish(save);
        };
        editor->commit=[this](const MarkerText &before,const MarkerText &next){commit(before,next);};
        layout->addWidget(editor,1);
        auto *grip=new MarkerBoxGrip(this);
        grip->setObjectName("openGateMarkerBoxSize");
        grip->resizeStarted=[this]{
            engage();
            if(compact || size()!=scale.full) {
                scale.expanded=true;
                applyZoom(step);
            }
        };
        layout->addWidget(grip,0,Qt::AlignRight);
    }
    void restoreSize(QSize full,qreal reference,bool follows) {
        scale.full=full;
        scale.reference=reference;
        scale.follows=follows;
        applyZoom(step);
    }
    QSize fullSize() const {return scale.full;}
    qreal referenceZoom() const {return scale.reference;}
    bool followsZoom() const {return scale.follows;}
    bool isCompact() const {return compact;}
    void applyZoom(qreal next,int width=-1) {
        step=next;
        if(width>=0)markerWidth=width;
        if(dragging || editor->draft())return;
        const auto display=scale.display(step,markerWidth);
        if(compact==display.compact && size()==display.size)return;
        applyingZoom=true;
        projectedSize=display.size;
        if(compact!=display.compact || factor!=display.factor) {
            compact=display.compact;
            factor=display.factor;
            editor->setVisible(!compact);
            auto scaled=normalFont;
            if(normalFont.pixelSize()>0)scaled.setPixelSize(qMax(11,qRound(normalFont.pixelSize()*factor)));
            else if(normalFont.pointSizeF()>0)scaled.setPointSizeF(qMax(9.,normalFont.pointSizeF()*factor));
            setFont(scaled);
            layout()->setContentsMargins(qRound(8*factor),compact?0:qRound(5*factor),
                                         qRound(8*factor),compact?0:qRound(4*factor));
            layout()->setSpacing(qRound(3*factor));
            bar->setSpacing(qRound(factor));
            title->setFixedHeight(qRound(24*factor));
            for(auto *control:findChildren<MarkerBoxControl *>()) {
                control->setVisible(!compact);
                control->setFixedSize(QSize(22,22)*factor);
            }
            auto *grip=findChild<QWidget *>("openGateMarkerBoxSize");
            grip->setVisible(!compact);
            grip->setFixedSize(QSize(14,14)*factor);
            editor->setScale(factor);
            setMinimumSize(compact?QSize(MarkerBoxScale::minimumWidth,26):QSize(230,112)*factor);
        }
        resize(display.size);
        refreshFields();
        applyingZoom=false;
    }
    void showContent(const MarkerBoxContent &next,const QColor &accent) {
        if(mirroring || editor->draft())return;
        if(color==accent && content.text==next.text && content.columns==next.columns)return;
        content=next;
        refreshFields();
        if(color!=accent) {
            color=accent;
            update();
        }
        const auto label=content.text.name.isEmpty()?QString("Marker"):content.text.name;
        setWindowTitle(label);
    }
    const MarkerText &text() const {return content.text;}
    void setPreviewOrder(bool first) {
        if(notesFirst==first)return;
        notesFirst=first;
        if(compact)refreshFields();
    }
    void beginMirror(QWidget *companion=nullptr) {
        mirroring=true;
        editor->companion=companion;
    }
    void endMirror() {
        mirroring=false;
        editor->companion.clear();
        draftChanged={};
        editingFinished={};
    }
    void mirrorText(const QString &name,const std::optional<QString> &notes) {
        if(!mirroring)return;
        content.text.name=name;
        if(notes)content.text.notes=*notes;
        refreshFields();
    }
    void refreshFields(){
        editor->display(content,fields);
        const auto end=fields.includes("End TC")?content.columns.value("End TC"):QString{};
        QString header=end.isEmpty()?QString("Marker"):QString("End  ")+end;
        QString preview;
        if(compact) {
            auto visible=content.text;
            if(!fields.includes("Name"))visible.name.clear();
            if(!fields.includes("Notes"))visible.notes.clear();
            preview=visible.combined(notesFirst);
            if(preview.isEmpty() && fields.includes("Start TC"))preview=visible.time;
            if(preview.isEmpty() && fields.includes("Duration"))preview=content.columns.value("Duration");
            auto label=preview.simplified();
            if(label.isEmpty())label=tr("Marker");
            header=width()<48?QString():title->fontMetrics().elidedText(label,Qt::ElideRight,width()-22);
        }
        if(title->text()!=header)title->setText(header);
        title->setToolTip(compact?QString("<qt>%1</qt>").arg(preview.toHtmlEscaped().replace('\n',"<br>")):header);
    }
    void setPaint(const ColorPreset &paint) {
        if(swatch && *swatch==paint)return;
        swatch=paint;
        update();
    }
    void fitToText(int width,int maximumHeight) {
        // Measure with the actual body font, margins and available width.
        // This is done once, before the box is first shown.
        resize(width,maximumHeight);
        layout()->activate();
        editor->layout()->setGeometry(editor->rect());
        const int chrome=height()-editor->noteFieldHeight();
        resize(width,qMin(maximumHeight,chrome+editor->noteHeight()));
    }
    void readOnlyPreview() {
        for(auto *control:findChildren<MarkerBoxControl *>())control->hide();
        setCursor(Qt::ArrowCursor);
        title->unsetCursor();
        editor->readOnlyPreview();
        findChild<QWidget *>("openGateMarkerBoxSize")->hide();
    }
    void attach(QWidget *surface,Placement next,bool floating) {
        const auto size=this->size();
        const auto global=mapToGlobal({});
        auto flags=floating?Qt::WindowFlags(Qt::Tool|Qt::FramelessWindowHint|Qt::WindowStaysOnTopHint):Qt::WindowFlags(Qt::Widget);
        auto *parent=floating?surface->window():surface;
        if(parentWidget()!=parent || isWindow()!=floating) {
            setParent(parent,flags);
            resize(size);
            move(floating?global:parent->mapFromGlobal(global));
        }
        mode=next;
        above->setChecked(floating);
        above->setToolTip(floating?"Return to Timeline":"Float Above Panels");
        pin->setChecked(next==Placement::Pinned);
        pin->setToolTip(next==Placement::Pinned?"Unpin from timecode":"Pin to timecode");
    }
    bool keepAbove() const {return above->isChecked();}
    auto draft() const {return editor->draft();}
    void finishEdit(bool save) {editor->finish(save);}
    bool moving() const {return dragging;}
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        painter.fillRect(rect(),QColor("#1f2025"));
        const auto brush=swatch?ColorPresetPaint{}.brush(*swatch,rect()):QBrush(color);
        painter.setOpacity(.16);
        painter.fillRect(rect(),brush);
        painter.setOpacity(1.);
        painter.fillRect(QRect(0,0,3,height()),brush);
    }
    void resizeEvent(QResizeEvent *event) override {
        QFrame::resizeEvent(event);
        if(applyingZoom || size()==projectedSize || compact)return;
        projectedSize={};
        scale.resize(size(),step);
        if(resized)resized();
    }
    void closeEvent(QCloseEvent *event) override {
        event->accept();
        if(dismissed)dismissed();
    }
    bool eventFilter(QObject *object,QEvent *event) override {
        if(object!=this && object!=title && (!editor || !editor->draggable(object)))return false;
        if(!place && !engaged)return false;
        const auto type=event->type();
        if(type==QEvent::MouseButtonDblClick && static_cast<QMouseEvent *>(event)->button()==Qt::LeftButton) {
            engage();
            press.reset();
            dragging=false;
            static_cast<QWidget *>(object)->setCursor(Qt::OpenHandCursor);
            if(commit && editor->start(object,static_cast<QMouseEvent *>(event)->pos(),content.text))return true;
            if(edit)edit();
            return true;
        }
        if(type!=QEvent::MouseButtonPress && type!=QEvent::MouseMove && type!=QEvent::MouseButtonRelease)return false;
        auto *mouse=static_cast<QMouseEvent *>(event);
        if(type==QEvent::MouseButtonPress && mouse->button()==Qt::LeftButton) {
            engage();
            press=mouse->globalPos();
            static_cast<QWidget *>(object)->setCursor(Qt::ClosedHandCursor);
            offset=*press-mapToGlobal({});
            raise();
            return true;
        }
        if(!press)return false;
        if(!dragging && (mouse->globalPos()-*press).manhattanLength()>=QApplication::startDragDistance()) {
            dragging=true;
            clearMask();
        }
        const auto global=mouse->globalPos()-offset;
        if(dragging)moveTo(isWindow()?global:parentWidget()->mapFromGlobal(global));
        if(type==QEvent::MouseButtonRelease && mouse->button()==Qt::LeftButton) {
            press.reset();
            const bool moved=dragging;
            dragging=false;
            static_cast<QWidget *>(object)->setCursor(Qt::OpenHandCursor);
            if(moved && dropped)dropped(global);
            else if(!moved && commit && editor->start(object,mouse->pos(),content.text))return true;
            else if(!moved && (compact || (scale.expanded && object==title))) {
                scale.manualStep=0;
                scale.expanded=!scale.expanded;
                if(scaleChanged)scaleChanged();
            }
        }
        return true;
    }
private:
    void engage() {
        if(auto first=std::exchange(engaged,{}))first();
    }
    MarkerBoxFields &fields;
    MarkerBoxContent content;
    QColor color;
    std::optional<ColorPreset> swatch;
    QLabel *title=nullptr;
    MarkerBoxEditor *editor=nullptr;
    QToolButton *pin=nullptr;
    QToolButton *above=nullptr;
    Placement mode=Placement::Pinned;
    QPoint offset;
    std::optional<QPoint> press;
    bool dragging=false;
    bool mirroring=false;
    MarkerBoxScale scale;
    QFont normalFont;
    QHBoxLayout *bar=nullptr;
    qreal factor=1;
    qreal step=0;
    int markerWidth=0;
    bool compact=false;
    bool notesFirst=false;
    bool applyingZoom=false;
    QSize projectedSize;
public:
    void moveTo(QPoint next) {
        if(pos()==next)return;
        const auto old=geometry();
        move(next);
        if(!isWindow() && parentWidget())parentWidget()->update(QRegion(old).subtracted(geometry()));
        update();
    }
};
}
