// SPDX-License-Identifier: MIT
#pragma once
#include <QComboBox>
#include <QPointer>
#include <QRegularExpression>
#include <QTreeWidget>
namespace Unbound {
// Resolve the observed single-Mono native channel editor. Identification is
// read-only and does not prove Timeline identity, selection scope or native Undo.
struct NativeAudioChannelEditor {
    QPointer<QComboBox> combo;
    int current=0,count=0;
    QString reason;
    static NativeAudioChannelEditor inspect(QWidget *dialog) {
        auto reject=[](const QString &why){return NativeAudioChannelEditor{nullptr,0,0,why};};
        if(!dialog || dialog->objectName()!="UiClipAttributesDialog")return reject("native-attributes-required");
        const auto trees=dialog->findChildren<QTreeWidget *>("m_TracksConfigWidget");
        if(trees.size()!=1)return reject("ambiguous-track-table");
        auto tree=trees.front();
        if(tree->columnCount()!=6 || tree->topLevelItemCount()!=1)return reject("multiple-or-unsupported-output-mapping");
        auto row=tree->topLevelItem(0);
        if(row->childCount()!=0 || row->text(4)!="Mono")return reject("non-mono-mapping");
        // Use the actual source-channel cell, never the first combo found in the
        // dialog (which is the track format selector in the captured native UI).
        auto cell=tree->itemWidget(row,1);
        if(!cell)return reject("source-channel-cell-unavailable");
        QList<QComboBox *> combos=cell->findChildren<QComboBox *>();
        if(auto own=qobject_cast<QComboBox *>(cell))combos.prepend(own);
        if(combos.size()!=1)return reject("ambiguous-source-channel-editor");
        auto combo=combos.front();
        if(!combo->isEnabled() || combo->isEditable())return reject("source-channel-editor-unavailable");
        if(combo->count()<2 || combo->count()>65 || combo->itemText(0)!="<none>")return reject("unsupported-source-channel-list");
        const QRegularExpression label("^([1-9][0-9]*)\\s+-\\s+.+$");
        for(int index=1;index<combo->count();++index) {
            auto match=label.match(combo->itemText(index));
            if(!match.hasMatch() || match.captured(1).toInt()!=index)return reject("unsupported-source-channel-list");
        }
        if(combo->currentIndex()<1)return reject("unconnected-source-channel");
        return {combo,combo->currentIndex(),combo->count()-1,{}};
    }
};
}
