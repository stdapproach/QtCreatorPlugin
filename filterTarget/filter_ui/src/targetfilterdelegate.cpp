#include <targetfilterui/targetfilterdelegate.h>

#include <targetfiltermodel/targetfilter.h>

#include <QColor>
#include <QFont>
#include <QFontMetrics>
#include <QPainter>
#include <QPalette>
#include <QStandardItemModel>
#include <QStyleOptionViewItem>

#include <utility>

namespace TstTargetFilter {

namespace {

constexpr int textLeftPadding = 7;  // same distance from the cell edge as the original text
constexpr int textRightPadding = 4;

struct Segment
{
    QString text;
    bool bold = false;
};

QList<Segment> makeSegments(const QString &text, const QList<TextRange> &ranges)
{
    QList<Segment> segments;
    int pos = 0;
    for (const TextRange &range : ranges) {
        if (range.start > pos)
            segments.append({text.mid(pos, range.start - pos), false});
        segments.append({text.mid(range.start, range.length), true});
        pos = range.start + range.length;
    }
    if (pos < text.size())
        segments.append({text.mid(pos), false});
    return segments;
}

} // namespace

TargetFilterDelegate::TargetFilterDelegate(QAbstractItemDelegate *inner, StateProvider state,
                                           QObject *parent)
    : QAbstractItemDelegate(parent)
    , m_inner(inner)
    , m_state(std::move(state))
{
}

void TargetFilterDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option,
                                 const QModelIndex &index) const
{
    if (!m_inner)
        return;

    const FilterSpec spec = m_state ? m_state() : FilterSpec();
    if (!spec.isActive()) {
        m_inner->paint(painter, option, index);
        return;
    }

    // 1. The original delegate paints the row background (selection, hover, ...) by painting an
    //    empty item with the same state.
    static QStandardItemModel emptyModel(1, 1);
    m_inner->paint(painter, option, emptyModel.index(0, 0));

    // 2. The name with the matched parts in bold.
    const QString text = index.data(Qt::DisplayRole).toString();
    const QList<TextRange> ranges = matchedRanges(text, spec.text);
    const QList<Segment> segments = makeSegments(text, ranges);

    const bool selected = option.state & QStyle::State_Selected;
    const QColor color = option.palette.color(selected ? QPalette::HighlightedText
                                                       : QPalette::Text);

    painter->save();
    painter->setClipRect(option.rect);
    painter->setPen(color);
    const QRect textRect = option.rect.adjusted(textLeftPadding, 0, -textRightPadding, 0);
    int x = textRect.left();
    for (const Segment &segment : segments) {
        QFont font = option.font;
        font.setBold(segment.bold);
        painter->setFont(font);
        const QFontMetrics metrics(font);
        const int remaining = textRect.right() + 1 - x;
        if (remaining <= 0)
            break;
        const int width = metrics.horizontalAdvance(segment.text);
        const bool fits = width <= remaining;
        const QString shown = fits ? segment.text
                                   : metrics.elidedText(segment.text, Qt::ElideRight, remaining);
        painter->drawText(QRect(x, textRect.top(), remaining, textRect.height()),
                          Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine, shown);
        if (!fits)
            break;
        x += width;
    }

    painter->restore();
}

QSize TargetFilterDelegate::sizeHint(const QStyleOptionViewItem &option,
                                     const QModelIndex &index) const
{
    return m_inner ? m_inner->sizeHint(option, index) : QSize();
}

} // namespace TstTargetFilter
