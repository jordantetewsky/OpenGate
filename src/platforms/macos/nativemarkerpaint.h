// SPDX-License-Identifier: MIT
#pragma once
#include "nativeeditmarkerprojection.h"
#include "nativeedittiming.h"
#include "nativefairlightmarkerprojection.h"
#include "nativemarkerdialog.h"
#include "nativemarkerproject.h"
#include "nativemarkerboxes.h"
#include "nativemarkerboxedit.h"
#include "nativemarkerhistory.h"
#include "nativerulermarkerselection.h"
#include "nativerulermarkerdrag.h"
#include "nativeruleredithistory.h"
#include "../../core/markercolorselection.h"
#include "../../core/markerhover.h"
#include "../../core/markerlinemenu.h"
#include "../../core/markermove.h"
#include "../../core/rulermarkerpersistence.h"
#include "../../core/markercolormenu.h"
#include "../../core/nativeeditmenutarget.h"
#include "../../core/nativecommandactivity.h"
#include <QContextMenuEvent>
#include <QElapsedTimer>
#include <QMenuBar>
#include <QTimer>

namespace Unbound {
// One marker paint owner follows Resolve's active sequence. The page adapters
// supply coordinates and identity. The picker and marker menu share the store.
class NativeMarkerPaint : public QObject {
public:
    std::function<bool()> heldEdit(bool moveClips,std::uintptr_t transaction,std::uintptr_t compound) {
        if(!activeView || !layer || layer->current().fairlight)return {};
        if(moveClips) {
            if(auto drag=rulerDrag.heldMove(activeView))return drag;
        }
        return trimHistory.capture(boxes.placement().timeline(),transaction,compound);
    }
    explicit NativeMarkerPaint(QObject *parent):QObject(parent) {
        MacNativeMarkerHistory::attach(this,records);
        persistence.apply=[this](const QString &timeline,const RulerMarkerChanges &change,
                                 const MarkerBoxLayoutStore::Layouts &restored) {
            boxes.rebind(change,restored);
            rulerSelection.rebind(timeline,change);
        };
        rulerDrag.applied=[this](const QString &timeline,const RulerMarkerChanges &change){
            persistence.acknowledgeMove(timeline,change);
            schedule(true);
        };
        move.relocated=[this](const MarkerAnchor &from,const MarkerAnchor &to){
            if(!from.clip.isEmpty())return;
            RulerMarkerChanges change;
            change.moves.insert(from.frame,to.frame);
            boxes.rebind(change,{});
            rulerSelection.rebind(from.timeline,change);
        };
        boxes.edit=[this](MarkerAnchor anchor){openBoxEditor(anchor);};
        boxes.beginEdit=[this](MarkerAnchor anchor){
            QTimer::singleShot(0,this,[this,anchor]{
                auto *box=boxes.placement().boxAt(anchor.frame);
                if(box && boxes.contains(anchor) && box->draft() && !box->editingFinished)openBoxEditor(anchor);
            });
        };
        boxes.commit=[this](MarkerAnchor anchor,const MarkerText &before,const MarkerText &next){
            auto *box=boxes.placement().boxAt(anchor.frame);
            if(box && box->editingFinished)return;
            const auto token=++draftToken;
            pendingEdit=InlineEdit{anchor,before,next};
            openBoxEditor(anchor);
            // Resolve can show the editor after the double click returns.
            if(pendingEdit)QTimer::singleShot(500,this,[this,token]{
                if(token==draftToken)pendingEdit.reset();
            });
        };
        previewOrder.changed=[this]{schedule(true);};
        if(auto *activity=NativeCommandActivity::shared()) {
            editToken=activity->subscribe(this,[this](const QString &sources) {
                if(!layer || !activeView)return;
                if(sources.contains("editUndo"))action=RulerMarkerPersistence::Action::Undo;
                else if(sources.contains("editRedo"))action=RulerMarkerPersistence::Action::Redo;
                else if(!sources.contains("native-shortcut:") && !sources.contains("native-operation") &&
                        !sources.contains("edit",Qt::CaseInsensitive) && !sources.contains("trim",Qt::CaseInsensitive) &&
                        !sources.contains("marker",Qt::CaseInsensitive) && !sources.contains("ripple",Qt::CaseInsensitive) &&
                        !sources.contains("delete",Qt::CaseInsensitive) && !sources.contains("paste",Qt::CaseInsensitive))return;
                reconcile=true;
                schedule(true);
            });
            historyToken=activity->subscribeActions(this,[this](QAction *action) {
                const auto id=action->objectName();
                if(!layer || (id!="editUndo" && id!="editRedo"))return;
                const auto token=move.followHistory(layer->current(),id=="editUndo");
                schedule(true);
                if(move.active())QTimer::singleShot(350,this,[this,token]{move.expire(token);});
            });
        }
        records.changed=[this](const MarkerAnchor &anchor){
            audit.request(anchor);
            schedule(true);
        };
        records.previewChanged=[this]{refreshStyle();};
        if(auto *display=ColorDisplaySettings::shared()) {
            if(auto *window=resolveMainWindow()) {
                for(auto *bar:window->findChildren<QMenuBar *>())
                    for(auto *action:bar->actions())
                        if(action->menu() && nativeEditActionLabel(action,"Timeline"))
                            MarkerSelectionMenu::install(*action->menu(),*display);
            }
            display->subscribeMarkerPreview(this,[this]{refreshStyle();});
            display->subscribe(this,[this,display](bool){
                if(!display->rulerMarkersInAllTracks())rulerSelection.clear();
                schedule(true);
            });
        }
        qApp->installEventFilter(this);
        schedule(true);
    }
    std::function<ColorPalette *()> palette;
    std::optional<ColorPreset> currentPaint(QWidget *surface) {
        const auto timeline=MacNativeMarkerIdentity::timeline();
        if(timeline.isEmpty())return {};
        if(auto *view=editView(surface)) {
            const auto marker=NativeEditMarkerProjection(view).target(timeline);
            if(!marker)return {};
            if(const auto *record=records.find(marker->anchor,marker->native))return record->paint;
            return MarkerColorCommands::reference(marker->native);
        }
        if(const auto marker=NativeFairlightMarkerProjection::target(surface,timeline))
            if(const auto *record=records.find(*marker))return record->paint;
        return {};
    }
    std::optional<int> playheadX(QWidget *surface) {
        if(!layer || layer->parentWidget()!=surface)refresh(true);
        if(layer && layer->parentWidget()==surface)return layer->playheadX();
        return {};
    }
    ~NativeMarkerPaint() override {
        if(auto *activity=NativeCommandActivity::existing()) {
            activity->unsubscribe(historyToken);
            activity->unsubscribe(editToken);
        }
        if(qApp)qApp->removeEventFilter(this);
        delete layer.data();
    }
    void preview(const MarkerColorSelection &selection,const ColorPreset *paint) {
        if(!paint) {
            if(layer)layer->preview({},nullptr);
            return;
        }
        if(layer && layer->parentWidget()==selection.surface && layer->updatePreview(*paint))return;
        const auto timeline=MacNativeMarkerIdentity::timeline();
        if(timeline.isEmpty())return;
        std::optional<MarkerAnchor> anchor;
        if(auto *view=editView(selection.surface)) {
            activeView=view;
            const auto marker=NativeEditMarkerProjection(view).target(timeline);
            if(marker)anchor=marker->anchor;
        } else if(selection.page=="fairlight") {
            anchor=NativeFairlightMarkerProjection::target(selection.surface,timeline);
            if(anchor && !records.find(*anchor))anchor.reset();
        }
        if(!anchor)return;
        if(!layer || layer->parentWidget()!=selection.surface)refresh(true);
        if(layer)layer->preview(*anchor,paint);
    }
    bool commit(const MarkerColorSelection &selection,const ClipColorArc::Swatch &swatch) {
        const auto timeline=MacNativeMarkerIdentity::timeline();
        auto *view=editView(selection.surface);
        const auto existing=view ? NativeEditMarkerProjection(view).target(timeline) : std::nullopt;
        const auto before=existing ? std::optional<MarkerAnchor>(existing->anchor)
                          : selection.page=="fairlight" ? NativeFairlightMarkerProjection::target(selection.surface,timeline)
                          : std::nullopt;
        const auto action=MarkerColorCommands::id(swatch.markerColor);
        if(existing) {
            activeView=view;
            const bool saved=records.recolor(existing->anchor,swatch.paint,existing->native,swatch.markerColor);
            if(saved && selection.editAfterCommit)openEditor(selection,existing->anchor);
            return saved;
        }
        if(!selection.commands.apply(action))return false;
        if(timeline.isEmpty())return true;
        // Resolve can add the graphics item at the end of its command turn.
        QPointer<QGraphicsView> root=view;
        const auto page=selection.page;
        QTimer::singleShot(0,this,[this,timeline,root,page,before,swatch,selection] {
            if(timeline!=MacNativeMarkerIdentity::timeline() || currentWorkspacePage(resolveMainWindow())!=page)return;
            auto target=before;
            if(page=="edit") {
                const auto marker=root?NativeEditMarkerProjection(root).target(timeline):std::nullopt;
                target.reset();
                if(marker && (marker->native.isEmpty() || marker->native==swatch.markerColor))
                    target=marker->anchor;
            }
            if(!target || (before && before->key()!=target->key())) {
                logEvent("marker-color.target-unavailable",{{"page",page}});
                return;
            }
            const bool saved=records.assign(*target,&swatch.paint,swatch.markerColor);
            if(saved && selection.editAfterCommit)openEditor(selection,*target);
            logEvent("marker-color.paint",{{"saved",saved},{"page",page},{"clip",!target->clip.isEmpty()}});
        });
        return true;
    }
protected:
    bool eventFilter(QObject *object,QEvent *event) override {
        if(rulerDrag.forwarding())return false;
        const auto type=event->type();
        if(type==QEvent::MouseMove && layer && object==layer->parentWidget())
            rulerSelection.motion(layer->parentWidget(),*static_cast<QMouseEvent *>(event),*layer);
        if(type==QEvent::MouseMove && layer && object==layer->parentWidget() && rulerDrag.active()) {
            const bool consumed=rulerDrag.motion(layer->parentWidget(),*static_cast<QMouseEvent *>(event));
            schedule(false);
            if(consumed)return true;
        }
        if(type==QEvent::MouseMove && move.active() && layer && object==layer->parentWidget()) {
            auto *mouse=static_cast<QMouseEvent *>(event);
            if(mouse->buttons()&Qt::LeftButton) {
                move.pointer(mouse->pos().x());
                schedule(false);
            }
        }
        if(type!=QEvent::Show && type!=QEvent::Hide && type!=QEvent::Paint &&
           type!=QEvent::Resize && type!=QEvent::ContextMenu && type!=QEvent::MouseButtonPress &&
           type!=QEvent::MouseButtonDblClick && type!=QEvent::MouseButtonRelease)return false;
        auto *widget=qobject_cast<QWidget *>(object);
        if(!widget || widget==layer)return false;
        // The application filter runs before the surface's box capture.
        if(layer && widget==layer->parentWidget() &&
           (type==QEvent::MouseButtonPress || type==QEvent::MouseButtonDblClick) &&
           MarkerBoxInput::hit(widget,static_cast<QMouseEvent *>(event)->pos()))return false;
        if(type==QEvent::MouseButtonPress || type==QEvent::MouseButtonDblClick || type==QEvent::ContextMenu) {
            // The managed viewport forwards a second event with native
            // coordinates. Only the presentation has the physical hit point.
            if(auto *view=editView(widget)) {
                auto *surface=NativeEditMarkerProjection(view).surface();
                if(surface!=view->viewport() && widget!=surface && !surface->isAncestorOf(widget))return false;
            }
        }
        if(type==QEvent::MouseButtonPress && static_cast<QMouseEvent *>(event)->button()==Qt::LeftButton) {
            if(auto *view=editView(widget)) {
                const auto surface=NativeEditMarkerProjection(view).surface();
                if(layer && layer->parentWidget()==surface && widget==surface) {
                    move.cancel();
                    rulerDrag.cancel();
                    auto *press=static_cast<QMouseEvent *>(event);
                    editPress=press->pos();
                    const auto marker=layer->markerAt(surface->mapToGlobal(press->pos()));
                    if(marker && rulerSelection.contains(marker->anchor) &&
                       rulerDrag.press(view,widget,*press,true))return true;
                    const bool consumed=rulerSelection.press(*press,marker,layer->current());
                    layer->selectRuler(boxes.placement().timeline(),rulerSelection.selected());
                    if(consumed){editPress.reset();return true;}
                    if(!marker && rulerDrag.press(view,widget,*press))return true;
                    if(marker)move.begin(layer->current(),*marker,press->pos().x());
                }
            }
        }
        if(type==QEvent::MouseButtonRelease && layer && widget==layer->parentWidget()) {
            const bool marquee=rulerSelection.release(widget,*static_cast<QMouseEvent *>(event),*layer);
            const auto *release=static_cast<QMouseEvent *>(event);
            if(!marquee && editPress && (release->pos()!=*editPress || move.active() || rulerDrag.active())) {
                reconcile=true;
                schedule(true);
            }
            editPress.reset();
            if(reconcile)schedule(true);
        }
        if(type==QEvent::MouseButtonRelease && static_cast<QMouseEvent *>(event)->button()==Qt::LeftButton &&
           rulerDrag.release(widget,*static_cast<QMouseEvent *>(event))) {
            schedule(true);
            return true;
        }
        if(type==QEvent::MouseButtonRelease && move.active() &&
           static_cast<QMouseEvent *>(event)->button()==Qt::LeftButton) {
            const auto token=move.release();
            schedule(true);
            QTimer::singleShot(120,this,[this,token]{move.expire(token);});
        }
        if(type==QEvent::Hide && layer && widget==layer->parentWidget())editPress.reset();
        if(type==QEvent::Hide && widget->objectName()=="UiTagNote" && layer) {
            reconcile=true;
            NativeMarkerBoxEdit::disconnectMirror(*widget);
            layer->preview({},nullptr);
            if(boxes.active())schedule(true);
        }
        if(type==QEvent::Show && widget->objectName()=="UiTagNote") {
            prepareDialog(*widget);
            return false;
        }
        if(type==QEvent::MouseButtonDblClick && static_cast<QMouseEvent *>(event)->button()==Qt::LeftButton) {
            if(auto *view=editView(widget)) {
                activeView=view;
                refresh(true);
                if(layer && layer->parentWidget()==NativeEditMarkerProjection(view).surface())
                    clicked=layer->markerAt(static_cast<QMouseEvent *>(event)->globalPos());
                clickAge.start();
            }
        }
        if(type==QEvent::ContextMenu ||
           (type==QEvent::MouseButtonPress && static_cast<QMouseEvent *>(event)->button()==Qt::RightButton)) {
            const auto at=type==QEvent::ContextMenu ? static_cast<QContextMenuEvent *>(event)->globalPos()
                                                   : static_cast<QMouseEvent *>(event)->globalPos();
            context.reset();
            if(layer && !layer->current().fairlight)boxes.indexClick(widget,at,*layer);
            if(auto *view=editView(widget)) {
                activeView=view;
                refresh(true);
                if(layer && layer->parentWidget()==NativeEditMarkerProjection(view).surface())
                    context=layer->markerAt(at);
            }
            contextAge.start();
        }
        if(type==QEvent::Show)if(auto *menu=qobject_cast<QMenu *>(widget)) {
            prepareMenu(*menu);
            return false;
        }
        if(widget->objectName()=="FL Timeline" && type==QEvent::Paint)
            NativeFairlightMarkerProjection::begin(widget);
        if((type==QEvent::Show || type==QEvent::Hide) && widget->objectName()=="m_TiTimelineView")
            projectedTimeline.clear();
        if(type==QEvent::Paint && layer && activeView && widget->parentWidget() &&
           widget->parentWidget()->objectName()=="m_TiTimelineView" && widget->parentWidget()!=activeView)
            return false;
        if(widget->objectName()=="WStackPage_Conform" || widget->objectName()=="WStackPage_Audio" ||
           widget->objectName()=="FL Timeline" || widget->objectName()=="openGateTimelineContentLayer" ||
           widget->objectName()=="m_TiTimelineView" || (layer && widget==layer->parentWidget()) ||
           (widget->parentWidget() && widget->parentWidget()->objectName()=="m_TiTimelineView"))
            schedule(type!=QEvent::Paint, type==QEvent::Paint && layer && widget==layer->parentWidget()
                     ? static_cast<QPaintEvent *>(event)->region() : QRegion{});
        return false;
    }
private:
    MarkerPaintStore records;
    NativeFairlightMarkerProjection fairlight;
    MarkerPreviewOrder previewOrder;
    bool stylePending=false;
    void refreshStyle() {
        if(stylePending || !layer)return;
        stylePending=true;
        QTimer::singleShot(0,this,[this]{
            stylePending=false;
            if(layer)layer->present(layer->current(),true);
        });
    }
    QString previewTimeline;
    MarkerMove move{records};
    NativeMarkerBoxes boxes;
    struct InlineEdit {MarkerAnchor anchor;MarkerText before,next;};
    std::optional<InlineEdit> pendingEdit;
    quint64 draftToken=0;
    NativeMarkerSwatches swatches;
    quint64 historyToken=0,editToken=0;
    RulerMarkerPersistence persistence{records,boxes.placement()};
    NativeRulerEditHistory trimHistory{persistence};
    RulerMarkerPersistence::Action action=RulerMarkerPersistence::Action::Edit;
    QSet<qint64> projectedFrames;
    std::optional<QPoint> editPress;
    bool reconcile=false;
    MarkerPaintAudit audit{this};
    QPointer<MarkerPaintLayer> layer;
    QPointer<MarkerHover> hover;
    QPointer<QGraphicsView> activeView,projectedView;
    QString projectedTimeline;
    NativeRulerMarkerSelection rulerSelection{activeView,[this]{schedule(true);}};
    NativeRulerMarkerDrag rulerDrag{rulerSelection,records,boxes};
    QElapsedTimer contextAge;
    QElapsedTimer clickAge;
    std::optional<MarkerProjection> clicked;
    MarkerColorMenu colors{this};
    std::optional<MarkerProjection> context;
    bool pending=false,dirty=false;
    QRegion paintDamage;
    static QGraphicsView *editView(QWidget *surface) {
        for(auto *parent=surface;parent;parent=parent->parentWidget()) {
            if(auto *host=dynamic_cast<TimelineContentViewport *>(parent))return host->nativeView();
            if(parent->objectName()=="m_TiTimelineView")return qobject_cast<QGraphicsView *>(parent);
        }
        if(!surface)return nullptr;
        const auto views=surface->findChildren<QGraphicsView *>("m_TiTimelineView");
        return views.size()==1?views.first():nullptr;
    }
    void openBoxEditor(const MarkerAnchor &anchor) {
        if(!layer || !activeView || !boxes.contains(anchor) || MacNativeMarkerIdentity::timeline()!=anchor.timeline)return;
        auto *surface=NativeEditMarkerProjection(activeView).surface();
        if(surface!=layer->parentWidget() || !surface->isVisible())return;
        for(const auto &marker:layer->current().markers) {
            if(marker.anchor.key()!=anchor.key())continue;
            const auto local=(marker.head.isEmpty()?marker.visibleDuration:marker.head).center().toPoint();
            const auto global=surface->mapToGlobal(local);
            const auto target=layer->markerAt(global);
            if(!target || target->anchor.key()!=anchor.key())return;
            QPointer<QWidget> receiver=surface;
            for(auto type:{QEvent::MouseButtonPress,QEvent::MouseButtonRelease,
                           QEvent::MouseButtonDblClick,QEvent::MouseButtonRelease}) {
                if(!receiver)return;
                QMouseEvent event(type,local,receiver->mapTo(receiver->window(),local),global,Qt::LeftButton,
                                  type==QEvent::MouseButtonRelease?Qt::NoButton:Qt::LeftButton,
                                  Qt::NoModifier,Qt::MouseEventSynthesizedByApplication);
                QApplication::sendEvent(receiver,&event);
            }
            return;
        }
    }
    void openEditor(const MarkerColorSelection &selection,const MarkerAnchor &anchor) {
        QTimer::singleShot(0,this,[this,selection,anchor]{
            if(!selection.valid() || MacNativeMarkerIdentity::timeline()!=anchor.timeline)return;
            if(auto *view=editView(selection.surface)) {
                const auto target=NativeEditMarkerProjection(view).target(anchor.timeline);
                if(!target || target->anchor.key()!=anchor.key())return;
                activeView=view;
                clicked=*target;
                clickAge.start();
            } else {
                const auto target=NativeFairlightMarkerProjection::target(selection.surface,anchor.timeline);
                if(!target || target->key()!=anchor.key())return;
            }
            const bool invoked=selection.commands.apply("markAddMarkerCurrentSelected");
            logEvent("marker-color.dialog-after-selection",{{"invoked",invoked}});
        });
    }
    void prepareDialog(QWidget &dialog) {
        auto *source=palette?palette():nullptr;
        if(!activeView || !activeView->scene() || currentWorkspacePage(resolveMainWindow())!="edit")return;
        const auto timeline=MacNativeMarkerIdentity::timeline();
        if(timeline.isEmpty())return;
        const auto target=clickAge.isValid() && clickAge.elapsed()<500 && clicked ? clicked :
                          NativeEditMarkerProjection(activeView).target(timeline);
        clicked.reset();
        if(!target || target->anchor.timeline!=timeline) {
            logEvent("marker-color.dialog-target-unavailable",{});
            return;
        }
        if(boxes.contains(target->anchor))boxes.timing(target->anchor,NativeMarkerBoxEdit::timing(dialog));
        if(auto *box=boxes.placement().boxAt(target->anchor.frame);box && boxes.contains(target->anchor)) {
            if(box->draft()) {
                const auto anchor=target->anchor;
                QTimer::singleShot(0,this,[window=QPointer<QWidget>(&dialog),target=QPointer<MarkerBox>(box),anchor]{
                    if(!window || !window->isVisible() || !target || !target->draft() ||
                       MacNativeMarkerIdentity::timeline()!=anchor.timeline)return;
                    const bool linked=NativeMarkerBoxEdit::mirror(*window,*target);
                    logEvent("marker-box.native-sync",{{"applied",linked}});
                });
            } else NativeMarkerBoxEdit::mirror(dialog,*box);
        }
        if(pendingEdit && pendingEdit->anchor.timeline==timeline && pendingEdit->anchor.key()==target->anchor.key()) {
            const auto draft=*pendingEdit;
            pendingEdit.reset();
            QTimer::singleShot(0,this,[this,window=QPointer<QWidget>(&dialog),draft]{
                if(!window || !window->isVisible() ||
                   MacNativeMarkerIdentity::timeline()!=draft.anchor.timeline)return;
                const bool hasDone=NativeMarkerBoxEdit::doneButton(*window);
                const bool hasNotes=NativeMarkerBoxEdit::notesField(*window);
                const bool applied=NativeMarkerBoxEdit::apply(*window,draft.before,draft.next);
                logEvent("marker-box.inline-edit",{{"applied",applied},
                    {"done",hasDone},{"notes",hasNotes}});
                schedule(true);
            });
        }
        if(!source)return;
        const auto *record=records.find(target->anchor,target->native);
        NativeMarkerDialog::attach(dialog,*source,record?record->paint.id:QString{},
            [owner=QPointer<NativeMarkerPaint>(this),view=activeView,anchor=target->anchor](const ColorPreset &paint){
                if(!owner)return;
                QTimer::singleShot(0,owner,[owner,view,anchor,paint]{
                    if(!view || !view->scene() || MacNativeMarkerIdentity::timeline()!=anchor.timeline)return;
                    const auto items=NativeEditMarkerProjection(view).collect(anchor.timeline).markers;
                    for(const auto &item:items) {
                        if(item.anchor.key()!=anchor.key())continue;
                        const bool saved=owner->records.recolor(anchor,paint,item.native,
                            ClipColorFallback::nearest(paint,MarkerColorCommands::stock()));
                        logEvent("marker-color.dialog-paint",{{"saved",saved}});
                        return;
                    }
                    logEvent("marker-color.dialog-target-unavailable",{});
                });
            },[owner=QPointer<NativeMarkerPaint>(this),anchor=target->anchor](const ColorPreset &paint){
                if(owner && owner->layer)owner->layer->preview(anchor,&paint);
            });
    }
    void prepareMenu(QMenu &menu) {
        if(menu.property("unboundOwnMenu").toBool() || currentWorkspacePage(resolveMainWindow())!="edit")return;
        if(auto *display=ColorDisplaySettings::shared())MarkerSelectionMenu::install(menu,*display);
        if(nativeTimelineOptionsMenu(&menu)) {
            boxes.manager(menu);
            if(auto *display=ColorDisplaySettings::shared()) {
                previewOrder.select(MacNativeMarkerProject::current());
                MarkerLineMenu::global(menu,*display,previewOrder);
            }
        } else if(layer && boxes.indexMenu(menu,*layer)) {
            return;
        } else if(context && contextAge.isValid() && contextAge.elapsed()<500 && layer &&
                  context->anchor.timeline==MacNativeMarkerIdentity::timeline()) {
            const auto marker=*context;
            boxes.rulerMenu(menu,*layer,marker);
            if(auto *source=palette?palette():nullptr) {
                colors.prepare(menu,*source,records,marker,[owner=QPointer<NativeMarkerPaint>(this),marker]{
                    if(!owner || !owner->activeView || MacNativeMarkerIdentity::timeline()!=marker.anchor.timeline)return false;
                    const auto items=NativeEditMarkerProjection(owner->activeView).collect(marker.anchor.timeline).markers;
                    for(const auto &item:items)
                        if(item.anchor.key()==marker.anchor.key() && item.native==marker.native)return true;
                    return false;
                });
            }
            MarkerLineMenu::individual(menu,records,marker.anchor,marker.native,!marker.duration.isEmpty());
            context.reset();
        } else if(activeView && activeView->isVisible() && activeView->scene()) {
            if(auto *source=palette?palette():nullptr) {
                colors.prepareAdd(menu,*source,[owner=QPointer<NativeMarkerPaint>(this),view=activeView]
                    (QAction &action,const ColorPreset &paint,const QString &color) {
                        if(owner && view)owner->placeFromMenu(view,action,paint,color);
                    });
            }
        }
    }
    void placeFromMenu(QGraphicsView *view,QAction &action,ColorPreset paint,QString color) {
        const auto timeline=MacNativeMarkerIdentity::timeline();
        if(timeline.isEmpty() || !view->scene() || currentWorkspacePage(resolveMainWindow())!="edit")return;
        const auto before=NativeEditMarkerProjection(view).collect(timeline).markerKeys();
        QPointer<QGraphicsView> root=view;
        QPointer<NativeMarkerPaint> owner=this;
        action.trigger();
        if(!owner)return;
        QTimer::singleShot(0,this,[this,root,timeline,before,paint,color] {
            if(!root || !root->scene() || timeline!=MacNativeMarkerIdentity::timeline() ||
               currentWorkspacePage(resolveMainWindow())!="edit")return;
            const auto target=NativeEditMarkerProjection(root).collect(timeline).addedMarker(before,color);
            const bool saved=target && records.assign(*target,&paint,color);
            logEvent("marker-color.menu-paint",{{"saved",saved},{"clip",target && !target->clip.isEmpty()}});
        });
    }
    void schedule(bool force, const QRegion &damage={}) {
        dirty|=force;
        paintDamage+=damage;
        if(pending)return;
        pending=true;
        QTimer::singleShot(0,this,[this] {
            pending=false;
            const auto region=std::exchange(paintDamage,QRegion{});
            if(!dirty && layer && activeView && activeView->isVisible() && !move.active() && !rulerDrag.active() &&
               NativeEditMarkerProjection(activeView).updatePlayhead(*layer,region)) {
                if(boxes.active())boxes.occlusion(layer->current());
                return;
            }
            refresh(std::exchange(dirty,false));
        });
    }
    void refresh(bool force) {
        const auto timeline=MacNativeMarkerIdentity::timeline();
        auto *main=timeline.isEmpty()?nullptr:resolveMainWindow();
        const auto page=currentWorkspacePage(main);
        QWidget *surface=nullptr;
        MarkerPresentation projection;
        MarkerFrameAxis axis;
        int dragOffset=0;
        if(main) {
            if(page=="edit") {
                if(projectedTimeline!=timeline || activeView!=projectedView ||
                   (activeView && (!activeView->isVisible() || !activeView->scene()))) {
                    activeView=NativeEditTiming::viewForSequence(QUuid(timeline));
                    projectedView=activeView;
                    projectedTimeline=timeline;
                }
                if(activeView) {
                    NativeEditMarkerProjection edit(activeView);
                    surface=edit.surface();
                    swatches.select(timeline);
                    if(boxes.placement().timeline()!=timeline) {
                        boxes.suspend(timeline);
                        reconcile=true;
                    }
                    QSet<qint64> frames;
                    projection=edit.collect(timeline,boxes.active()?&axis:nullptr,&swatches,&frames);
                    if(frames!=projectedFrames) {
                        projectedFrames=std::move(frames);
                        reconcile=true;
                    }
                    if(!editPress && !rulerDrag.active() && !trimHistory.active() && reconcile) {
                        persistence.reconcile(timeline,NativeEditMarkerText{}.snapshot(),action);
                        reconcile=false;
                        action=RulerMarkerPersistence::Action::Edit;
                    }
                    move.project(projection,persistence.tracking(timeline));
                    rulerSelection.project(projection,timeline);
                    dragOffset=rulerDrag.project(projection,timeline);
                }
            } else if(page=="fairlight") {
                surface=main->findChild<QWidget *>("FL Timeline");
                if(surface && surface->isVisible()) {
                    swatches.select(timeline);
                    projection=fairlight.collect(surface,timeline,records,force);
                    for(auto &marker:projection.markers)
                        if(marker.native.isEmpty())marker.swatch=swatches.cached(marker.anchor.frame);
                }
            }
        }
        if(page!="edit" || !surface) {
            rulerSelection.clear();
            editPress.reset();
            projectedFrames.clear();
        }
        if(page!="edit" || !surface || (layer && layer->parentWidget()!=surface))boxes.suspend(timeline);
        if(layer && layer->parentWidget()!=surface)delete layer.data();
        if(!surface)return;
        if(!layer) {
            layer=new MarkerPaintLayer(surface,records,&audit);
            if(page=="edit") {
                hover=new MarkerHover(*layer,boxes.placement());
                hover->content=[](const MarkerProjection &marker){
                    return NativeMarkerBoxes::fields(marker,NativeEditMarkerText{}.nominalRate());
                };
                hover->timestamp=[this](const MarkerAnchor &anchor,const QString &time){boxes.timestamp(anchor,time);};
                hover->alreadyOpen=[this](const MarkerAnchor &anchor){return boxes.contains(anchor);};
                hover->grabbed=[this](const MarkerProjection &marker,MarkerBox *box){
                    if(layer)boxes.promote(*layer,marker,box);
                };
            }
        }
        if(previewTimeline!=timeline || (force && previewOrder.project().isNull())) {
            previewTimeline=timeline;
            previewOrder.select(MacNativeMarkerProject::current());
            force=true;
        }
        layer->setPreviewOrder(previewOrder.notesFirst());
        layer->present(std::move(projection),force);
        if(page=="edit")boxes.present(*layer,timeline,axis,move.active() || rulerDrag.active(),dragOffset);
        if(hover)hover->refresh();
    }
};
}
