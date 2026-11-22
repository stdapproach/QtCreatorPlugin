#include <targetfilterui/filterbar.h>

#include <QEvent>
#include <QHBoxLayout>
#include <QIcon>
#include <QLineEdit>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QToolButton>

namespace TstTargetFilter {

namespace {

constexpr int iconSize = 16;

QPixmap newPixmap()
{
    const qreal dpr = 2.0;
    QPixmap pixmap(int(iconSize * dpr), int(iconSize * dpr));
    pixmap.setDevicePixelRatio(dpr);
    pixmap.fill(Qt::transparent);
    return pixmap;
}

// Funnel: the usual symbol of a filter.
QIcon funnelIcon(const QColor &color)
{
    QPixmap pixmap = newPixmap();
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(color);
    QPainterPath path;
    path.moveTo(2, 3);
    path.lineTo(14, 3);
    path.lineTo(9.5, 8.5);
    path.lineTo(9.5, 13);
    path.lineTo(6.5, 11.5);
    path.lineTo(6.5, 8.5);
    path.closeSubpath();
    painter.drawPath(path);
    painter.end();
    return QIcon(pixmap);
}

// Cross: erases the filter text.
QIcon crossIcon(const QColor &color)
{
    QPixmap pixmap = newPixmap();
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(color, 1.8, Qt::SolidLine, Qt::RoundCap));
    painter.drawLine(QPointF(4, 4), QPointF(12, 12));
    painter.drawLine(QPointF(12, 4), QPointF(4, 12));
    painter.end();
    return QIcon(pixmap);
}

} // namespace

FilterBar::FilterBar(QWidget *parent)
    : QWidget(parent)
{
    m_toggleButton = new QToolButton(this);
    m_toggleButton->setObjectName("toggleButton");
    m_toggleButton->setCheckable(true);
    m_toggleButton->setChecked(true);
    m_toggleButton->setAutoRaise(true);
    m_toggleButton->setToolTip(tr("Enable or disable the target filter"));

    m_lineEdit = new QLineEdit(this);
    m_lineEdit->setObjectName("filterEdit");
    m_lineEdit->setPlaceholderText(tr("Filter targets (matching names first)"));

    m_eraseButton = new QToolButton(this);
    m_eraseButton->setObjectName("eraseButton");
    m_eraseButton->setAutoRaise(true);
    m_eraseButton->setToolTip(tr("Clear the filter text"));

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(2, 2, 2, 2);
    layout->setSpacing(2);
    layout->addWidget(m_toggleButton);
    layout->addWidget(m_lineEdit, 1);
    layout->addWidget(m_eraseButton);

    setAutoFillBackground(true);
    updateIcons();
    updateEraseButton();

    connect(m_lineEdit, &QLineEdit::textChanged, this, [this](const QString &text) {
        updateEraseButton();
        emit filterTextChanged(text);
    });
    connect(m_toggleButton, &QToolButton::toggled, this, [this](bool checked) {
        m_lineEdit->setEnabled(checked);
        emit filterEnabledChanged(checked);
    });
    connect(m_eraseButton, &QToolButton::clicked, this, [this] {
        m_lineEdit->clear();
        m_lineEdit->setFocus();
    });
}

QString FilterBar::filterText() const
{
    return m_lineEdit->text();
}

bool FilterBar::isFilterEnabled() const
{
    return m_toggleButton->isChecked();
}

FilterSpec FilterBar::filterSpec() const
{
    return {isFilterEnabled(), filterText()};
}

void FilterBar::setFilterText(const QString &text)
{
    m_lineEdit->setText(text);
}

void FilterBar::setFilterEnabled(bool enabled)
{
    m_toggleButton->setChecked(enabled);
}

void FilterBar::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange)
        updateIcons();
}

void FilterBar::updateIcons()
{
    const QColor color = palette().color(QPalette::ButtonText);
    m_toggleButton->setIcon(funnelIcon(color));
    m_eraseButton->setIcon(crossIcon(color));
}

void FilterBar::updateEraseButton()
{
    m_eraseButton->setEnabled(!m_lineEdit->text().isEmpty());
}

} // namespace TstTargetFilter
