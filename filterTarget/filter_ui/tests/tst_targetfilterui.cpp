#include <targetfilterui/filterbar.h>
#include <targetfilterui/targetfilterdelegate.h>

#include <QImage>
#include <QLineEdit>
#include <QPainter>
#include <QSignalSpy>
#include <QStandardItemModel>
#include <QStyledItemDelegate>
#include <QToolButton>
#include <QtTest>

using namespace TstTargetFilter;

namespace {

// Records how the wrapped (original) delegate is used.
class RecordingDelegate : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void paint(QPainter *, const QStyleOptionViewItem &, const QModelIndex &index) const override
    {
        ++paintCount;
        lastText = index.data(Qt::DisplayRole).toString();
    }

    QSize sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const override
    {
        return QSize(123, 45);
    }

    mutable int paintCount = 0;
    mutable QString lastText;
};

// Draws one row with the delegate into an image and returns the width of the drawn text.
int drawnTextWidth(QAbstractItemDelegate &delegate, const QModelIndex &index, int width = 400)
{
    QImage image(width, 24, QImage::Format_ARGB32);
    image.fill(Qt::white);
    QPainter painter(&image);
    QStyleOptionViewItem option;
    option.rect = QRect(0, 0, width, 24);
    option.palette.setColor(QPalette::Text, Qt::black);
    option.font = QFont();
    delegate.paint(&painter, option, index);
    painter.end();

    int right = -1;
    for (int x = 0; x < width; ++x) {
        for (int y = 0; y < image.height(); ++y) {
            if (image.pixelColor(x, y).lightness() < 128) {
                right = x;
                break;
            }
        }
    }
    return right;
}

} // namespace

class TargetFilterUiTest : public QObject
{
    Q_OBJECT

private slots:
    // --- FilterBar ---------------------------------------------------------------------------
    void filterBar_defaults()
    {
        FilterBar bar;
        QVERIFY(bar.isFilterEnabled());
        QVERIFY(bar.filterText().isEmpty());
    }

    void filterBar_textChangeIsReported()
    {
        FilterBar bar;
        QSignalSpy spy(&bar, &FilterBar::filterTextChanged);
        bar.setFilterText("alp");
        QCOMPARE(bar.filterText(), QString("alp"));
        QCOMPARE(spy.count(), 1);
        QCOMPARE(spy.at(0).at(0).toString(), QString("alp"));
    }

    void filterBar_filterSpecReflectsTheState()
    {
        FilterBar bar;
        bar.setFilterText("alp");
        QVERIFY(bar.filterSpec().enabled);
        QCOMPARE(bar.filterSpec().text, QString("alp"));
        QVERIFY(bar.filterSpec().isActive());

        bar.setFilterEnabled(false);
        QVERIFY(!bar.filterSpec().enabled);
        QVERIFY(!bar.filterSpec().isActive());
    }

    void filterBar_toggleDisablesFilterAndEditor()
    {
        FilterBar bar;
        auto *edit = bar.findChild<QLineEdit *>("filterEdit");
        QVERIFY(edit);
        QSignalSpy spy(&bar, &FilterBar::filterEnabledChanged);
        bar.setFilterEnabled(false);
        QVERIFY(!bar.isFilterEnabled());
        QVERIFY(!edit->isEnabled());
        QCOMPARE(spy.count(), 1);
        QCOMPARE(spy.at(0).at(0).toBool(), false);
        bar.setFilterEnabled(true);
        QVERIFY(edit->isEnabled());
    }

    void filterBar_eraseButtonClearsTheText()
    {
        FilterBar bar;
        auto *erase = bar.findChild<QToolButton *>("eraseButton");
        QVERIFY(erase);
        QVERIFY(!erase->isEnabled()); // nothing to erase

        bar.setFilterText("alp");
        QVERIFY(erase->isEnabled());
        erase->click();
        QVERIFY(bar.filterText().isEmpty());
        QVERIFY(!erase->isEnabled());
    }

    // --- TargetFilterDelegate ----------------------------------------------------------------
    void delegate_inactiveFilterForwardsToInner()
    {
        QStandardItemModel model(1, 1);
        model.setData(model.index(0, 0), "app_alpha");
        RecordingDelegate inner;
        FilterSpec state; // empty text: inactive
        TargetFilterDelegate delegate(&inner, [&] { return state; }, nullptr);

        QImage image(100, 20, QImage::Format_ARGB32);
        QPainter painter(&image);
        delegate.paint(&painter, QStyleOptionViewItem(), model.index(0, 0));
        QCOMPARE(inner.paintCount, 1);
        QCOMPARE(inner.lastText, QString("app_alpha"));

        state.text = "alp";
        state.enabled = false; // switched off: inactive as well
        delegate.paint(&painter, QStyleOptionViewItem(), model.index(0, 0));
        QCOMPARE(inner.paintCount, 2);
        QCOMPARE(inner.lastText, QString("app_alpha"));
    }

    void delegate_activeFilterLetsInnerPaintOnlyTheBackground()
    {
        QStandardItemModel model(1, 1);
        model.setData(model.index(0, 0), "app_alpha");
        RecordingDelegate inner;
        FilterSpec state{true, "alp"};
        TargetFilterDelegate delegate(&inner, [&] { return state; }, nullptr);

        QImage image(100, 20, QImage::Format_ARGB32);
        QPainter painter(&image);
        delegate.paint(&painter, QStyleOptionViewItem(), model.index(0, 0));
        QCOMPARE(inner.paintCount, 1);
        // the original text must not be painted by the inner delegate (it would not be bold)
        QVERIFY(inner.lastText.isEmpty());
    }

    void delegate_sizeHintIsForwarded()
    {
        QStandardItemModel model(1, 1);
        RecordingDelegate inner;
        TargetFilterDelegate delegate(&inner, [] { return FilterSpec{true, "a"}; }, nullptr);
        QCOMPARE(delegate.sizeHint(QStyleOptionViewItem(), model.index(0, 0)), QSize(123, 45));
    }

    void delegate_matchedTextIsBold()
    {
        QStandardItemModel model(1, 1);
        model.setData(model.index(0, 0), "mmmmmmmmmm");
        RecordingDelegate inner;
        FilterSpec state{true, "mmmmmmmmmm"}; // the whole name matches: bold
        TargetFilterDelegate delegate(&inner, [&] { return state; }, nullptr);

        const int boldWidth = drawnTextWidth(delegate, model.index(0, 0));
        if (boldWidth < 0)
            QSKIP("no text could be drawn (no fonts available)");

        state.text = "zzz"; // nothing matches: regular text
        const int regularWidth = drawnTextWidth(delegate, model.index(0, 0));
        QVERIFY2(boldWidth > regularWidth,
                 qPrintable(QString("bold %1, regular %2").arg(boldWidth).arg(regularWidth)));
    }
};

QTEST_MAIN(TargetFilterUiTest)

#include "tst_targetfilterui.moc"
