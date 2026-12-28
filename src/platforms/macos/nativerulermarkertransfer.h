// SPDX-License-Identifier: MIT
#pragma once
#include "nativemarkerpanes.h"
#include "nativemarkerboxedit.h"
#include "nativerulermarkermove.h"
#include "nativerulermarkerselection.h"
#include "../../core/rulermarkerclipboard.h"
#include <QShortcutEvent>
#include <QScopedValueRollback>
#include <QClipboard>

namespace Unbound {
// Capture the ruler half of a native clip copy. A shortcut reaches the
// original QAction once, inside the same compound as the marker actions.
class NativeRulerMarkerTransfer : public QObject {
    using Pane=NativeMarkerPanes::Pane;
    using Snapshot=RulerMarkerChanges::Snapshot;
    using Marker=RulerMarkerChanges::Marker;
public:
    NativeRulerMarkerTransfer(MarkerPaintStore &records,NativeRulerMarkerSelection &selection)
        :records(records),selection(selection) {
        connect(QApplication::clipboard(),&QClipboard::dataChanged,this,[this]{if(!running)clipboard.clear();});
    }
    void copied(Pane *pane) {
        clipboard.clear();
        if(!valid(pane) || selection.selected().isEmpty())return;
        const auto origin=firstClip(pane->view);
        const auto source=NativeEditMarkerText{}.snapshot();
        if(origin && source)clipboard.copy(pane->timeline,*origin,selection.selected(),*source,
                                          records,pane->boxes.placement());
    }
    bool active() const {return running;}
    bool shortcut(Pane *pane,QObject *receiver,QEvent *event) {
        if(running || event->type()!=QEvent::Shortcut)return false;
        QPointer<QAction> action=qobject_cast<QAction *>(receiver);
        if(!action || !action->isEnabled() || static_cast<QShortcutEvent *>(event)->isAmbiguous())return false;
        const auto id=action->objectName();
        const bool paste=id=="editPaste";
        const bool erase=id=="editDelete" || id=="editBackspace" || id=="editCut" || id=="editRippleCut";
        if((!paste && !erase) || (paste?clipboard.empty():selection.selected().isEmpty()) || !valid(pane))return false;
        auto *focus=QApplication::focusWidget();
        if(focus && (qobject_cast<QLineEdit *>(focus) || qobject_cast<QTextEdit *>(focus) ||
                     qobject_cast<QPlainTextEdit *>(focus)))return false;
        const auto binding=NativeRulerMarkerMove::binding();
        const auto before=NativeEditMarkerText{}.snapshot();
        if(!binding || !before || !pane->persistence.reconcile(pane->timeline,before))return false;
        const auto frames=selection.selected();
        if(erase && TimelineClipSelection::selected(pane->view).isEmpty())return false;
        if(erase && !canRemove(*pane,frames,*before))return false;
        if(paste && !canPaste(*pane,*before))return false;
        if(id=="editCut" || id=="editRippleCut")copied(pane);
        QScopedValueRollback<bool> guard(running,true);
        MacNativeHistory::HistoryCompound compound(*binding);
        if(!compound.begin("OpenGateRulerTransfer",paste?"Paste Clips and Markers":"Remove Clips and Markers"))return false;
        auto edit=std::make_shared<RulerMarkerPersistence::Transaction>();
        edit->timeline=pane->timeline;
        edit->before=*before;
        const bool applied=paste?insert(*pane,action,*edit):remove(*pane,action,frames,*edit);
        const bool committed=applied && submit(*pane,*binding,compound.nativeStack(),edit) && compound.commit();
        compound.finish();
        if(!committed && edit->applied)pane->persistence.swap(*edit);
        logEvent("marker-selection.transfer",{{"action",id},{"committed",committed && !compound.failed}});
        event->accept();
        return true;
    }
    // A native dialog is used only as the host's synchronous edit surface.
    // Do not feed the generated marker clicks back into user selection.
    void dialogEvent(QObject *object,QEvent::Type type) {
        if(!running || object->objectName()!="UiTagNote")return;
        auto *widget=qobject_cast<QWidget *>(object);
        if(!widget)return;
        if(type==QEvent::Hide)NativeMarkerBoxEdit::release(*widget);
        if(type==QEvent::Polish || type==QEvent::Show)NativeMarkerBoxEdit::conceal(*widget);
        if(type==QEvent::Show)dialog=widget;
    }
private:
    MarkerPaintStore &records;
    NativeRulerMarkerSelection &selection;
    RulerMarkerClipboard clipboard;
    QPointer<QWidget> dialog;
    bool running=false;
    static bool valid(Pane *pane) {
        return pane && pane->view && pane->layer && pane->view->isVisible() &&
               pane->timeline==MacNativeMarkerIdentity::timeline() &&
               currentWorkspacePage(resolveMainWindow())=="edit" && !QApplication::activeModalWidget() &&
               !pane->trim.active() && NativeEditTiming::playhead(pane->view).has_value();
    }
    static std::optional<qint64> firstClip(QGraphicsView *view) {
        std::optional<qint64> first;
        for(const auto &clip:TimelineClipSelection::selected(view)) {
            const auto target=MacClipColor::Target::capture(clip.object);
            const auto span=target?NativeEditTiming::clip(*target):std::nullopt;
            if(!span)return {};
            if(!first || span->start.frame<*first)first=span->start.frame;
        }
        return first;
    }
    static bool canRemove(const Pane &pane,const QSet<qint64> &frames,const Snapshot &before) {
        for(auto frame:frames) {
            if(!before.contains(frame))return false;
            bool found=false;
            for(const auto &item:pane.layer->current().markers) {
                if(!item.anchor.clip.isEmpty() || item.anchor.frame!=frame || item.head.isEmpty())continue;
                found=true;
                break;
            }
            if(!found)return false;
        }
        return !frames.isEmpty();
    }
    bool canPaste(const Pane &pane,const Snapshot &before) const {
        const auto cursor=NativeEditTiming::playhead(pane.view);
        if(!cursor || before.contains(*cursor))return false;
        const auto plan=clipboard.paste(*cursor,before);
        if(!plan)return false;
        const MarkerColorCommands commands;
        for(const auto &item:plan->markers)
            if(!commands.available(MarkerColorCommands::id(item.color)))return false;
        return true;
    }
    static bool matches(QWidget &dialog,const Marker &item) {
        const auto *name=dialog.findChild<QLineEdit *>("m_MarkerNameValueEdit");
        auto *notes=NativeMarkerBoxEdit::notesField(dialog);
        return name && name->text()==item.name && (notes || item.notes.isEmpty()) &&
               NativeMarkerBoxEdit::notesValue(notes)==item.notes;
    }
    bool open(Pane &pane,qint64 frame,const Marker &marker) {
        dialog=nullptr;
        if(!pane.layer || !pane.view || pane.timeline!=MacNativeMarkerIdentity::timeline())return false;
        if(!NativeMarkerBoxEdit::request(*pane.layer,{pane.timeline,{},frame}) || !dialog)return false;
        if(matches(*dialog,marker))return true;
        dialog->close();
        return false;
    }
    bool remove(Pane &pane,QPointer<QAction> action,const QSet<qint64> &frames,RulerMarkerPersistence::Transaction &edit) {
        auto expected=edit.before;
        for(auto frame:frames) {
            if(!open(pane,frame,expected[frame]))return false;
            auto *button=dialog->findChild<QAbstractButton *>("m_DeleteButton");
            if(!button || !button->isEnabled()){dialog->close();return false;}
            button->click();
            expected.remove(frame);
            if(NativeEditMarkerText{}.snapshot()!=expected)return false;
        }
        if(!action || !action->isEnabled())return false;
        action->trigger();
        const auto after=NativeEditMarkerText{}.snapshot();
        if(!after)return false;
        edit.after=*after;
        return true;
    }
    static bool setDuration(QWidget &dialog,int frames,int rate) {
        if(frames<=1)return true;
        if(!rate)return false;
        const auto timing=NativeMarkerBoxEdit::timing(dialog);
        if(timing.size()!=2)return false;
        for(auto *field:dialog.findChildren<QLineEdit *>()) {
            if(field->text()!=timing.last() || field->isReadOnly() || !field->isEnabled())continue;
            const auto value=MarkerTimecode{rate,false}.format(frames);
            field->selectAll();
            field->insert(value);
            return field->text()==value;
        }
        return false;
    }
    bool add(Pane &pane,qint64 cursor,qint64 destination,const Marker &item) {
        const MarkerColorCommands commands;
        if(!commands.apply(MarkerColorCommands::id(item.color)))return false;
        const NativeEditMarkerText source;
        const auto current=source.atFrame(cursor);
        if(!current || current->color!=item.color)return false;
        if(current->text.name!=item.name || current->text.notes!=item.notes || current->duration!=item.duration) {
            pane.layer->present(NativeEditMarkerProjection(pane.view).collect(pane.timeline));
            const Marker original{current->text.name,current->text.notes,current->color,current->duration};
            if(!open(pane,cursor,original))return false;
            const MarkerText next{current->text.time,item.name,item.notes};
            if(!setDuration(*dialog,item.duration,source.nominalRate()) || !dialog ||
               !NativeMarkerBoxEdit::apply(*dialog,current->text,next)) {
                if(dialog)dialog->close();
                return false;
            }
        }
        if(destination!=cursor && !NativeRulerMarkerMove::move(pane.timeline,{cursor},destination-cursor))return false;
        const auto pasted=NativeEditMarkerText{}.atFrame(destination);
        return pasted && pasted->text.name==item.name && pasted->text.notes==item.notes &&
               pasted->duration==item.duration && pasted->color==item.color;
    }
    bool insert(Pane &pane,QAction *action,RulerMarkerPersistence::Transaction &edit) {
        action->trigger();
        const auto origin=firstClip(pane.view);
        const auto cursor=NativeEditTiming::playhead(pane.view);
        const auto before=NativeEditMarkerText{}.snapshot();
        if(!origin || !cursor || !before || before->contains(*cursor))return false;
        const auto plan=clipboard.paste(*origin,*before);
        if(!plan)return false;
        const auto clips=TimelineClipSelection::selected(pane.view);
        for(const auto &clip:clips)if(!clip.selectedItem || !clip.selectedItem->isSelected())return false;
        for(const auto &clip:clips)if(clip.selectedItem)clip.selectedItem->setSelected(false);
        bool ok=TimelineClipSelection::selected(pane.view).isEmpty();
        // A marker pasted directly at the playhead must be created last.
        for(auto it=plan->markers.cbegin();ok && it!=plan->markers.cend();++it)
            if(it.key()!=*cursor)ok=add(pane,*cursor,it.key(),it.value());
        if(ok && plan->markers.contains(*cursor))ok=add(pane,*cursor,*cursor,plan->markers[*cursor]);
        for(const auto &clip:clips)if(clip.selectedItem)clip.selectedItem->setSelected(true);
        const auto after=NativeEditMarkerText{}.snapshot();
        if(!ok || !after || after->size()!=before->size()+plan->markers.size())return false;
        edit.after=*after;
        edit.reverse=plan->decoration;
        return true;
    }
    bool submit(Pane &pane,const MacNativeHistory::Binding &binding,void *stack,
                const std::shared_ptr<RulerMarkerPersistence::Transaction> &edit) {
        MacNativeHistory::HistoryAction action(binding);
        auto swap=[owner=QPointer<NativeRulerMarkerTransfer>(this),boxes=QPointer<NativeMarkerBoxes>(&pane.boxes),
                   persistence=&pane.persistence,edit]
                  (MacNativeHistory::UiActUpdates &) noexcept {
            try {
                if(owner && boxes && MacNativeMarkerIdentity::timeline()==edit->timeline)persistence->swap(*edit);
            } catch(...) {}
        };
        return action.create("OpenGateTransferMarkerMetadata","Marker Colors and Boxes",swap) &&
               action.submit(stack) && edit->applied;
    }
};
}
