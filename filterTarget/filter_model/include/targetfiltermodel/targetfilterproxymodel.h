#pragma once

#include <targetfiltermodel/targetfilter.h>

#include <QSortFilterProxyModel>

namespace TstTargetFilter {

// Shows only the rows accepted by the filter (see targetfilter.h) and orders them by match
// quality. Rows of equal quality (and all rows while the filter is off or empty) keep the order
// of the source model.
class TargetFilterProxyModel : public QSortFilterProxyModel
{
public:
    explicit TargetFilterProxyModel(QObject *parent = nullptr);

    QString filterText() const { return m_spec.text; }
    bool isFilterEnabled() const { return m_spec.enabled; }

    void setFilterText(const QString &text);
    void setFilterEnabled(bool enabled);

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;
    bool lessThan(const QModelIndex &left, const QModelIndex &right) const override;

private:
    Match matchOfIndex(const QModelIndex &sourceIndex) const;
    void refresh();

    FilterSpec m_spec;
};

} // namespace TstTargetFilter
