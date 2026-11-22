#pragma once

#include "deferredcall.h"

#include <QObject>
#include <QPointer>

QT_BEGIN_NAMESPACE
class QAbstractItemModel;
class QLineEdit;
class QTreeView;
class QWidget;
QT_END_NAMESPACE

namespace Utils { class BaseTreeModel; }

namespace TstTargetFilter {
class FilterBar;
} // namespace TstTargetFilter

namespace TstTargetFilter::Internal {

// Puts a FilterBar over the built-in "Filter run targets" field of Qt Creator's target selector
// popup and applies the filter (see targetfilter.h) to its Run list.
//
// The popup (ProjectExplorer::Internal::MiniProjectTargetSelector) is not exported API, so it
// is found at runtime by its class name. The selector's own code is bound to its models, so
// they are not replaced. Instead:
//  * the order of the rows is changed by sorting the children of the source model (a
//    Utils::TreeModel, exported API), best match first, equal matches in project order;
//  * rows that do not match are hidden with QTreeView::setRowHidden().
class SelectorIntegrator final : public QObject
{
    Q_OBJECT

public:
    explicit SelectorIntegrator(QObject *parent = nullptr);

    void start();

protected:
    bool eventFilter(QObject *watched, QEvent *event) final;

private:
    void findSelector();
    void setup();
    void scheduleApply();
    void applyFilter();
    void syncGeometry();
    QTreeView *findRunList() const;
    QLineEdit *findBuiltInFilter() const;
    QStringList currentRunTargetNames() const;

    QPointer<QWidget> m_selector;
    QPointer<QLineEdit> m_builtInFilter;
    QPointer<QTreeView> m_runList;
    QPointer<Utils::BaseTreeModel> m_sourceModel; // null if the list model is not a TreeModel
    QPointer<FilterBar> m_bar;
    bool m_applying = false;
    int m_findAttempts = 0;
    DeferredCall m_deferredSetup{this, [this] { setup(); }};
    DeferredCall m_deferredApply{this, [this] { applyFilter(); }};
};

} // namespace TstTargetFilter::Internal
