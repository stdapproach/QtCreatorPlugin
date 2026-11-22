#pragma once

#include <QAbstractItemDelegate>
#include <QPointer>
#include <QString>

#include <targetfiltermodel/targetfilter.h>

#include <functional>

namespace TstTargetFilter {

// Wraps the item delegate of the selector's Run list. While the filter is active it
//  * shows the part of every name that matched the filter in bold.
// Without an active filter everything is forwarded to the original delegate.
class TargetFilterDelegate final : public QAbstractItemDelegate
{
public:
    using StateProvider = std::function<FilterSpec()>;

    TargetFilterDelegate(QAbstractItemDelegate *inner, StateProvider state, QObject *parent);

    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const final;
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const final;

private:
    QPointer<QAbstractItemDelegate> m_inner;
    StateProvider m_state;
};

} // namespace TstTargetFilter
