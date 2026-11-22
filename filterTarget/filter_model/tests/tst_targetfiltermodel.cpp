#include <targetfiltermodel/targetfilter.h>
#include <targetfiltermodel/targetfilterproxymodel.h>

#include <QSet>
#include <QStandardItemModel>
#include <QtTest>

using namespace TstTargetFilter;

namespace {

QStringList rows(const QAbstractItemModel &model)
{
    QStringList result;
    for (int row = 0; row < model.rowCount(); ++row)
        result.append(model.index(row, 0).data().toString());
    return result;
}

FilterSpec S(const QString &text)
{
    return {true, text};
}

QStandardItemModel *makeModel(const QStringList &names, QObject *parent)
{
    auto *model = new QStandardItemModel(parent);
    for (const QString &name : names)
        model->appendRow(new QStandardItem(name));
    return model;
}

} // namespace

class TargetFilterTest : public QObject
{
    Q_OBJECT

private slots:
    // --- matchOf -----------------------------------------------------------------------------
    void matchOf_emptyFilterMatchesEverything()
    {
        QCOMPARE(matchOf("app_alpha", "").rank, MatchRank::Prefix);
        QCOMPARE(matchOf("", "").rank, MatchRank::Prefix);
    }

    void matchOf_prefix()
    {
        QCOMPARE(matchOf("app_alpha", "app").rank, MatchRank::Prefix);
        QCOMPARE(matchOf("app_alpha", "app_alpha").rank, MatchRank::Prefix);
        QCOMPARE(matchOf("app_alpha", "app").position, 0);
    }

    void matchOf_substringRemembersPosition()
    {
        const Match m = matchOf("my_app_alpha", "app");
        QCOMPARE(m.rank, MatchRank::Substring);
        QCOMPARE(m.position, 3);
        QCOMPARE(matchOf("xapp", "app").position, 1); // "from the second character"
    }

    void matchOf_anyChar()
    {
        // No "alp" in "app_beta", but it shares 'a' and 'p' with the filter.
        QCOMPARE(matchOf("app_beta", "alp").rank, MatchRank::AnyChar);
        QCOMPARE(matchOf("b", "ab").rank, MatchRank::AnyChar);
        QCOMPARE(matchOf("target", "ab").rank, MatchRank::AnyChar);
    }

    void matchOf_noMatch()
    {
        QCOMPARE(matchOf("xyz", "alp").rank, MatchRank::NoMatch);
        QCOMPARE(matchOf("", "a").rank, MatchRank::NoMatch);
    }

    void matchOf_isCaseInsensitive()
    {
        QCOMPARE(matchOf("App_Alpha", "app").rank, MatchRank::Prefix);
        QCOMPARE(matchOf("App_Alpha", "ALPHA").rank, MatchRank::Substring);
        QCOMPARE(matchOf("App_Alpha", "xyz").rank, MatchRank::NoMatch);
    }

    void matchOf_spacesInFilterAreNotCharMatches()
    {
        QCOMPARE(matchOf("a b", "x ").rank, MatchRank::NoMatch);
    }

    // --- matchedRanges -----------------------------------------------------------------------
    void matchedRanges_prefix()
    {
        QVERIFY(matchedRanges("app_alpha", "app") == (QList<TextRange>{{0, 3}}));
        QVERIFY(matchedRanges("ALPHA_CAPS", "alp") == (QList<TextRange>{{0, 3}}));
    }

    void matchedRanges_substring()
    {
        QVERIFY(matchedRanges("my_alpha_tool", "alp") == (QList<TextRange>{{3, 3}}));
        QVERIFY(matchedRanges("mixedCase_Alpha", "ALP") == (QList<TextRange>{{10, 3}}));
        QVERIFY(matchedRanges("my_ALPHA", "alp") == (QList<TextRange>{{3, 3}})); // any case
        // only the first occurrence
        QVERIFY(matchedRanges("x_ab_ab", "ab") == (QList<TextRange>{{2, 2}}));
    }

    void matchedRanges_anyCharMergesNeighbours()
    {
        // a(0) p(1) p(2) _(3) b(4) e(5) t(6) a(7): shared with "alp" are a, p, p and a
        QVERIFY(matchedRanges("app_beta", "alp") == (QList<TextRange>{{0, 3}, {7, 1}}));
    }

    void matchedRanges_anyCharIgnoresSpacesOfFilter()
    {
        QVERIFY(matchedRanges("a b", "b ") == (QList<TextRange>{{2, 1}}));
    }

    void matchedRanges_empty()
    {
        QVERIFY(matchedRanges("alpha", "").isEmpty());
        QVERIFY(matchedRanges("xyz", "alp").isEmpty());
    }

    // --- evaluate / isAccepted / isListedBefore ----------------------------------------------
    void evaluate_inactiveFilterMatchesEverything()
    {
        FilterSpec off{false, "zzz"};
        FilterSpec empty{true, ""};
        QCOMPARE(evaluate("alpha", off).rank, MatchRank::Prefix);
        QCOMPARE(evaluate("alpha", empty).rank, MatchRank::Prefix);
        QVERIFY(!off.isActive());
        QVERIFY(!empty.isActive());
        QVERIFY(FilterSpec({true, "a"}).isActive());
    }

    void evaluate_activeFilterUsesMatchOf()
    {
        QCOMPARE(evaluate("my_alpha", {true, "alp"}), matchOf("my_alpha", "alp"));
    }

    void isAccepted_rejectsOnlyNoMatch()
    {
        QVERIFY(isAccepted({MatchRank::Prefix}));
        QVERIFY(isAccepted({MatchRank::Substring, 2}));
        QVERIFY(isAccepted({MatchRank::AnyChar}));
        QVERIFY(!isAccepted({MatchRank::NoMatch}));
    }

    void isListedBefore_ordersByRankThenPositionThenOrder()
    {
        const Match prefix{MatchRank::Prefix};
        const Match sub1{MatchRank::Substring, 1};
        const Match sub3{MatchRank::Substring, 3};
        const Match anyChar{MatchRank::AnyChar};

        QVERIFY(isListedBefore(prefix, 9, sub1, 0));
        QVERIFY(isListedBefore(sub1, 9, sub3, 0));
        QVERIFY(isListedBefore(sub3, 9, anyChar, 0));
        QVERIFY(!isListedBefore(sub3, 0, sub1, 9));
        // equal matches: the original order decides
        QVERIFY(isListedBefore(anyChar, 1, anyChar, 2));
        QVERIFY(!isListedBefore(anyChar, 2, anyChar, 1));
        QVERIFY(!isListedBefore(prefix, 1, prefix, 1)); // strict ordering
    }

    // --- filterAndSort -----------------------------------------------------------------------
    void filterAndSort_specExample()
    {
        const QStringList names{"b", "a", "abc", "ab_qwe", "qwe_ab", "target"};
        QCOMPARE(filterAndSort(names, S("ab")),
                 (QStringList{"abc", "ab_qwe", "qwe_ab", "b", "a", "target"}));
    }

    void filterAndSort_substringsOrderedByPosition()
    {
        const QStringList names{"xxxab", "xab", "abz", "xxab"};
        QCOMPARE(filterAndSort(names, S("ab")), (QStringList{"abz", "xab", "xxab", "xxxab"}));
    }

    void filterAndSort_everyTargetOnlyOnce()
    {
        // "abab" matches as prefix, as substring and by characters - but is listed once
        const QStringList names{"abab", "zabab", "ba"};
        const QStringList result = filterAndSort(names, S("ab"));
        QCOMPARE(result, (QStringList{"abab", "zabab", "ba"}));
        QCOMPARE(QSet<QString>(result.begin(), result.end()).size(), result.size());
    }

    void filterAndSort_threeStageOrdering()
    {
        const QStringList names{"tool_gamma", "app_beta", "my_alpha", "alpha_app", "xyz"};
        // alpha_app: prefix; my_alpha: substring; tool_gamma/app_beta: shared characters
        QCOMPARE(filterAndSort(names, S("alp")),
                 (QStringList{"alpha_app", "my_alpha", "tool_gamma", "app_beta"}));
    }

    void filterAndSort_equalMatchesKeepOriginalOrder()
    {
        const QStringList names{"b_app", "c_app", "a_app", "app_z", "app_a", "zapp"};
        // prefixes first, then substrings by position (zapp at 1, the others at 2)
        QCOMPARE(filterAndSort(names, S("app")),
                 (QStringList{"app_z", "app_a", "zapp", "b_app", "c_app", "a_app"}));
    }

    void filterAndSort_emptyFilterKeepsEverythingInOrder()
    {
        const QStringList names{"c", "a", "b"};
        QCOMPARE(filterAndSort(names, S("")), names);
    }

    void filterAndSort_disabledFilterKeepsEverythingInOrder()
    {
        const QStringList names{"c", "a", "b"};
        QCOMPARE(filterAndSort(names, {false, "zzz"}), names);
    }

    void filterAndSort_noMatchAtAll()
    {
        QVERIFY(filterAndSort({"abc", "def"}, S("xyz")).isEmpty());
    }

    // --- proxy model -------------------------------------------------------------------------
    void proxy_matchesFilterAndSortFunction()
    {
        const QStringList names{"tool_gamma", "app_beta", "my_alpha", "alpha_app", "xyz"};
        auto *source = makeModel(names, this);
        TargetFilterProxyModel proxy;
        proxy.setSourceModel(source);

        QCOMPARE(rows(proxy), names); // empty filter: everything, source order

        proxy.setFilterText("alp");
        QCOMPARE(rows(proxy), filterAndSort(names, S("alp")));
        QCOMPARE(rows(proxy),
                 (QStringList{"alpha_app", "my_alpha", "tool_gamma", "app_beta"}));

        proxy.setFilterEnabled(false);
        QCOMPARE(rows(proxy), names);

        proxy.setFilterEnabled(true);
        proxy.setFilterText(QString());
        QCOMPARE(rows(proxy), names);
    }

    void proxy_followsSourceChanges()
    {
        auto *source = makeModel({"xyz"}, this);
        TargetFilterProxyModel proxy;
        proxy.setSourceModel(source);
        proxy.setFilterText("alp");
        QCOMPARE(proxy.rowCount(), 0);

        source->appendRow(new QStandardItem("alpha_app"));
        source->appendRow(new QStandardItem("tool_gamma"));
        QCOMPARE(rows(proxy), (QStringList{"alpha_app", "tool_gamma"}));

        source->item(0)->setText("my_alpha"); // item changed: now matches
        QCOMPARE(rows(proxy), (QStringList{"alpha_app", "my_alpha", "tool_gamma"}));
    }

    void proxy_mapsToSource()
    {
        auto *source = makeModel({"tool_gamma", "alpha_app"}, this);
        TargetFilterProxyModel proxy;
        proxy.setSourceModel(source);
        proxy.setFilterText("alp");
        QCOMPARE(proxy.rowCount(), 2);
        QCOMPARE(proxy.index(0, 0).data().toString(), QString("alpha_app"));
        QCOMPARE(proxy.mapToSource(proxy.index(0, 0)).row(), 1);
    }
};

QTEST_APPLESS_MAIN(TargetFilterTest)

#include "tst_targetfiltermodel.moc"
