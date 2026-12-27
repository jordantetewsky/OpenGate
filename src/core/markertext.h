// SPDX-License-Identifier: MIT
#pragma once
#include <QPainter>
#include <QRegularExpression>
#include <QTextDocument>
#include <QTextCursor>

namespace Unbound {
// Resolve's marker tooltip starts with the timecode, then the name and notes.
// Treat the contents as literal text, including any newlines in the notes.
struct MarkerText {
    QString time,name,notes;
    static MarkerText fromTooltip(QString value) {
        if(value.isEmpty())return {};
        if(Qt::mightBeRichText(value)) {
            QTextDocument doc;
            doc.setHtml(value);
            value=doc.toPlainText();
        }
        value.replace("\r\n","\n").replace('\r','\n');
        value.replace(QChar::LineSeparator,'\n').replace(QChar::ParagraphSeparator,'\n');
        value=value.trimmed();
        const auto first=value.section('\n',0,0).trimmed();
        static const QRegularExpression timecode(QStringLiteral("^\\d{1,3}:\\d{2}:\\d{2}[:;]\\d{2}"));
        if(!timecode.match(first).hasMatch())return {};
        return {first,value.section('\n',1,1).trimmed(),value.section('\n',2).trimmed()};
    }
    bool operator==(const MarkerText &other) const {
        return time==other.time && name==other.name && notes==other.notes;
    }
    QString combined() const {
        if(name.isEmpty())return notes;
        if(notes.isEmpty())return name;
        return name+" /// "+notes;
    }
    void write(QTextDocument &doc,const QFont &font) const {
        doc.setDefaultFont(font);
        doc.setDocumentMargin(0);
        auto option=doc.defaultTextOption();
        option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
        doc.setDefaultTextOption(option);
        QTextCursor cursor(&doc);
        QTextCharFormat style;
        if(!time.isEmpty()) {
            style.setForeground(QColor(175,179,189));
            cursor.insertText(time+"\n",style);
        }
        style.setForeground(Qt::white);
        style.setFontWeight(QFont::DemiBold);
        cursor.insertText(name,style);
        style.setFontWeight(QFont::Normal);
        if(!name.isEmpty() && !notes.isEmpty())cursor.insertText(" /// ",style);
        cursor.insertText(notes,style);
    }
    void drawBand(QPainter &p,const QRectF &bounds,bool notesFirst=false) const {
        if(bounds.height()<10 || bounds.width()<12 || (name.isEmpty() && notes.isEmpty()))return;
        QFont font=p.font();
        font.setPixelSize(qBound(9,int(bounds.height())-3,13));
        QFont bold=font;
        bold.setWeight(QFont::DemiBold);
        const bool startWithNotes=!notes.isEmpty() && (notesFirst || name.isEmpty());
        const auto firstFont=startWithNotes?font:bold;
        const auto secondFont=startWithNotes?bold:font;
        const QFontMetricsF firstMetrics(firstFont),secondMetrics(secondFont);
        const auto width=bounds.width()-6;
        const auto first=startWithNotes?notes:name;
        const auto second=startWithNotes?name:notes;
        auto label=QString(first).replace('\n',' ');
        const auto remaining=width-firstMetrics.horizontalAdvance(label);
        const auto divider=QStringLiteral(" /// ");
        QString tail;
        if(second.isEmpty()) {
            label=firstMetrics.elidedText(label,Qt::ElideRight,width);
        } else if(remaining>=secondMetrics.horizontalAdvance(divider+"A…")) {
            tail=divider+secondMetrics.elidedText(QString(second).replace('\n',' '),Qt::ElideRight,
                                                   remaining-secondMetrics.horizontalAdvance(divider));
        } else {
            const auto ellipsis=QStringLiteral("…");
            if(width<firstMetrics.horizontalAdvance(ellipsis))return;
            if(remaining>=firstMetrics.horizontalAdvance(ellipsis))label+=ellipsis;
            else label=firstMetrics.elidedText(label,Qt::ElideRight,width);
        }
        if(label.isEmpty() && tail.isEmpty())return;
        p.save();
        p.setClipRect(bounds,Qt::IntersectClip);
        p.fillRect(bounds,QColor(20,21,26,180));
        p.setPen(Qt::white);
        const auto x=bounds.left()+3;
        const auto y=bounds.center().y()+(firstMetrics.ascent()-firstMetrics.descent())/2;
        p.setFont(firstFont);
        p.drawText(QPointF(x,y),label);
        p.setFont(secondFont);
        p.drawText(QPointF(x+firstMetrics.horizontalAdvance(label),y),tail);
        p.restore();
    }
};
}
