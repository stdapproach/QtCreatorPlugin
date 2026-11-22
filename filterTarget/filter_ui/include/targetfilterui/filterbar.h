#pragma once

#include <targetfiltermodel/targetfilter.h>

#include <QWidget>

QT_BEGIN_NAMESPACE
class QLineEdit;
class QToolButton;
QT_END_NAMESPACE

namespace TstTargetFilter {

// Filter bar: [on/off toggle] [filter text] [erase button].
class FilterBar final : public QWidget
{
    Q_OBJECT

public:
    explicit FilterBar(QWidget *parent = nullptr);

    QString filterText() const;
    bool isFilterEnabled() const;
    FilterSpec filterSpec() const;

    void setFilterText(const QString &text);
    void setFilterEnabled(bool enabled);

signals:
    void filterTextChanged(const QString &text);
    void filterEnabledChanged(bool enabled);

protected:
    void changeEvent(QEvent *event) final;

private:
    void updateIcons();
    void updateEraseButton();

    QToolButton *m_toggleButton = nullptr;
    QLineEdit *m_lineEdit = nullptr;
    QToolButton *m_eraseButton = nullptr;
};

} // namespace TstTargetFilter
