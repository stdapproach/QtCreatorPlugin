#include <targetfilterplugin/selectorintegrator.h>

#include <targetfilterui/filterbar.h>
#include <targetfilterui/targetfilterdelegate.h>
#include <targetfiltermodel/targetfilter.h>

#include <coreplugin/messagemanager.h>

#include <projectexplorer/buildconfiguration.h>
#include <projectexplorer/project.h>
#include <projectexplorer/projectmanager.h>
#include <projectexplorer/runconfiguration.h>
#include <projectexplorer/target.h>

#include <utils/treemodel.h>

#include <QAbstractItemDelegate>
#include <QAbstractItemModel>
#include <QApplication>
#include <QEvent>
#include <QHash>
#include <QLineEdit>
#include <QSortFilterProxyModel>
#include <QTimer>
#include <QTreeView>

using namespace ProjectExplorer;

namespace TstTargetFilter::Internal {

namespace {

constexpr char selectorClassName[] = "ProjectExplorer::Internal::MiniProjectTargetSelector";
constexpr char listClassName[] = "ProjectExplorer::Internal::GenericListWidget";

void log(const QString &message)
{
    Core::MessageManager::writeSilently(QStringLiteral("[TargetFilter] ") + message);
}

bool hasClassName(const QObject *object, const char *name)
{
    return QLatin1StringView(object->metaObject()->className()) == QLatin1StringView(name);
}

} // namespace

SelectorIntegrator::SelectorIntegrator(QObject *parent)
    : QObject(parent)
{
}

void SelectorIntegrator::start()
{
    findSelector();
}

void SelectorIntegrator::findSelector()
{
    for (QWidget *widget : QApplication::allWidgets()) {
        if (hasClassName(widget, selectorClassName)) {
            m_selector = widget;
            break;
        }
    }
    if (!m_selector) {
        // The selector is created by ProjectExplorer; try again a few times.
        if (++m_findAttempts < 20)
            QTimer::singleShot(500, this, &SelectorIntegrator::findSelector);
        else
            log(QStringLiteral("Target selector popup not found."));
        return;
    }
    m_selector->installEventFilter(this);
    m_deferredSetup.schedule();
}

bool SelectorIntegrator::eventFilter(QObject *watched, QEvent *event)
{
    switch (event->type()) {
    case QEvent::Show:
    case QEvent::Resize:
    case QEvent::Move:
    case QEvent::LayoutRequest:
        if (watched == m_selector.data() || watched == m_builtInFilter.data())
            m_deferredSetup.schedule();
        break;
    default:
        break;
    }
    return QObject::eventFilter(watched, event);
}

QStringList SelectorIntegrator::currentRunTargetNames() const
{
    QStringList names;
    const Project *project = ProjectManager::startupProject();
    const Target *target = project ? project->activeTarget() : nullptr;
    const BuildConfiguration *bc = target ? target->activeBuildConfiguration() : nullptr;
    if (!bc)
        return names;
    for (const RunConfiguration *rc : bc->runConfigurations())
        names.append(rc->displayName());
    return names;
}

QTreeView *SelectorIntegrator::findRunList() const
{
    const QStringList runTargets = currentRunTargetNames();
    if (runTargets.isEmpty())
        return nullptr;
    const auto views = m_selector->findChildren<QTreeView *>();
    for (QTreeView *view : views) {
        if (!hasClassName(view, listClassName) || !view->model() || view->model()->rowCount() == 0)
            continue;
        if (runTargets.contains(view->model()->index(0, 0).data(Qt::DisplayRole).toString()))
            return view;
    }
    return nullptr;
}

QLineEdit *SelectorIntegrator::findBuiltInFilter() const
{
    const auto edits = m_selector->findChildren<QLineEdit *>();
    for (QLineEdit *edit : edits) {
        if (m_bar && m_bar->isAncestorOf(edit))
            continue;
        if (edit->placeholderText().contains(QLatin1String("filter"), Qt::CaseInsensitive))
            return edit;
    }
    return nullptr;
}

void SelectorIntegrator::syncGeometry()
{
    if (!m_bar || !m_builtInFilter)
        return;
    m_bar->setGeometry(m_builtInFilter->geometry());
    m_bar->raise();
    m_bar->show();
}

void SelectorIntegrator::setup()
{
    if (!m_selector)
        return;

    if (m_bar && m_runList) {
        syncGeometry();
        return;
    }

    QLineEdit *builtIn = findBuiltInFilter();
    QTreeView *runList = findRunList();
    if (!builtIn || !runList)
        return; // popup not populated yet; the next show/layout event retries

    m_builtInFilter = builtIn;
    m_runList = runList;
    m_builtInFilter->installEventFilter(this);

    // The list shows a QSortFilterProxyModel over the selector's source model.
    QAbstractItemModel *shown = runList->model();
    QAbstractItemModel *source = shown;
    if (auto *proxy = qobject_cast<QSortFilterProxyModel *>(shown))
        source = proxy->sourceModel();
    m_sourceModel = qobject_cast<Utils::BaseTreeModel *>(source);

    if (!m_sourceModel)
        log(QStringLiteral("The list model is not a Utils::TreeModel: targets cannot be reordered."));

    m_bar = new FilterBar(builtIn->parentWidget());
    connect(m_bar, &FilterBar::filterTextChanged, this, &SelectorIntegrator::scheduleApply);
    connect(m_bar, &FilterBar::filterEnabledChanged, this, &SelectorIntegrator::scheduleApply);

    // The selector rebuilds its list when run configurations change: apply the filter again.
    connect(shown, &QAbstractItemModel::rowsInserted, this, &SelectorIntegrator::scheduleApply);
    connect(shown, &QAbstractItemModel::rowsRemoved, this, &SelectorIntegrator::scheduleApply);
    connect(shown, &QAbstractItemModel::modelReset, this, &SelectorIntegrator::scheduleApply);

    // Bold matched text is painted by a wrapper of the list's delegate.
    if (QAbstractItemDelegate *original = runList->itemDelegate()) {
        runList->setItemDelegate(new TargetFilterDelegate(
            original,
            [this] { return m_bar ? m_bar->filterSpec() : FilterSpec(); },
            runList));
    }

    syncGeometry();
}

void SelectorIntegrator::scheduleApply()
{
    if (!m_applying) // sorting the model below must not trigger another round
        m_deferredApply.schedule();
}

void SelectorIntegrator::applyFilter()
{
    if (!m_runList || !m_bar || m_applying)
        return;

    const FilterSpec spec = m_bar->filterSpec();
    const QStringList projectOrder = currentRunTargetNames();

    // Every name is looked up and evaluated once, not once per comparison of the sort.
    QHash<QString, int> order;
    for (int i = 0; i < projectOrder.size(); ++i)
        order.insert(projectOrder.at(i), i);
    QHash<QString, Match> matches;
    const auto matchOfName = [&](const QString &name) {
        auto it = matches.find(name);
        if (it == matches.end())
            it = matches.insert(name, evaluate(name, spec));
        return it.value();
    };

    m_applying = true;

    // 1. Order: best match first, equal matches in project order.
    Utils::TreeItem *root = nullptr;
    // rowCount()/index() are protected in BaseTreeModel; use the public QAbstractItemModel API.
    const QAbstractItemModel *sourceModel = m_sourceModel.data();
    if (sourceModel && sourceModel->rowCount() > 0) {
        // BaseTreeModel::rootItem() is protected; the top level items of a TreeModel carry
        // their TreeItem as the internal pointer of their index, and their parent is the root.
        const auto *first
            = static_cast<const Utils::TreeItem *>(sourceModel->index(0, 0).internalPointer());
        root = first ? first->parent() : nullptr;
    }
    if (root) {
        root->sortChildren(
            [&](const Utils::TreeItem *a, const Utils::TreeItem *b) {
                const QString nameA = a->data(0, Qt::DisplayRole).toString();
                const QString nameB = b->data(0, Qt::DisplayRole).toString();
                return isListedBefore(matchOfName(nameA), order.value(nameA),
                                      matchOfName(nameB), order.value(nameB));
            });
    }

    // 2. Visibility.
    QAbstractItemModel *model = m_runList->model();
    for (int row = 0; row < model->rowCount(); ++row) {
        const QString name = model->index(row, 0).data(Qt::DisplayRole).toString();
        m_runList->setRowHidden(row, QModelIndex(), !isAccepted(matchOfName(name)));
    }

    m_runList->viewport()->update(); // the matched text depends on the filter
    m_applying = false;
}

} // namespace TstTargetFilter::Internal
