#include <targetfiltermodel/targetfilterproxymodel.h>

namespace TstTargetFilter {

TargetFilterProxyModel::TargetFilterProxyModel(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    setDynamicSortFilter(true);
    sort(0, Qt::AscendingOrder); // activates lessThan(); equal matches keep the source order
}

void TargetFilterProxyModel::setFilterText(const QString &text)
{
    if (m_spec.text == text)
        return;
    m_spec.text = text;
    refresh();
}

void TargetFilterProxyModel::setFilterEnabled(bool enabled)
{
    if (m_spec.enabled == enabled)
        return;
    m_spec.enabled = enabled;
    refresh();
}

void TargetFilterProxyModel::refresh()
{
    invalidate();
}

Match TargetFilterProxyModel::matchOfIndex(const QModelIndex &sourceIndex) const
{
    return evaluate(sourceIndex.data(Qt::DisplayRole).toString(), m_spec);
}

bool TargetFilterProxyModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    return isAccepted(matchOfIndex(sourceModel()->index(sourceRow, 0, sourceParent)));
}

bool TargetFilterProxyModel::lessThan(const QModelIndex &left, const QModelIndex &right) const
{
    return isListedBefore(matchOfIndex(left), left.row(), matchOfIndex(right), right.row());
}

} // namespace TstTargetFilter
