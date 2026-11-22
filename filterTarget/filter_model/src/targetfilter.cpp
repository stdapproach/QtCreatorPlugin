#include <targetfiltermodel/targetfilter.h>

#include <QSet>

#include <algorithm>
#include <tuple>
#include <utility>

namespace TstTargetFilter {

namespace {

struct Analysis
{
    Match match;
    QList<TextRange> ranges;
};

constexpr Qt::CaseSensitivity cs = Qt::CaseInsensitive;

// Ranges of the characters of `name` that also occur (not counting spaces) in `filter`;
// neighbouring characters are merged into one range.
QList<TextRange> sharedCharRanges(const QString &name, const QString &filter)
{
    QSet<QChar> chars;
    for (const QChar ch : filter) {
        if (!ch.isSpace())
            chars.insert(ch.toCaseFolded());
    }
    QList<TextRange> ranges;
    for (int i = 0; i < name.size(); ++i) {
        if (!chars.contains(name.at(i).toCaseFolded()))
            continue;
        if (!ranges.isEmpty() && ranges.last().start + ranges.last().length == i)
            ++ranges.last().length;
        else
            ranges.append({i, 1});
    }
    return ranges;
}

// The single implementation of the matching rules: the rank and the matched parts together.
Analysis analyze(const QString &name, const QString &filter)
{
    if (filter.isEmpty())
        return {{MatchRank::Prefix}, {}};
    if (name.startsWith(filter, cs))
        return {{MatchRank::Prefix}, {{0, int(filter.size())}}};

    const int position = int(name.indexOf(filter, 0, cs));
    if (position > 0)
        return {{MatchRank::Substring, position}, {{position, int(filter.size())}}};

    QList<TextRange> shared = sharedCharRanges(name, filter);
    if (!shared.isEmpty())
        return {{MatchRank::AnyChar}, std::move(shared)};
    return {{MatchRank::NoMatch}, {}};
}

} // namespace

Match matchOf(const QString &name, const QString &filter)
{
    return analyze(name, filter).match;
}

QList<TextRange> matchedRanges(const QString &name, const QString &filter)
{
    return analyze(name, filter).ranges;
}

Match evaluate(const QString &name, const FilterSpec &spec)
{
    if (!spec.isActive())
        return {MatchRank::Prefix};
    return matchOf(name, spec.text);
}

bool isAccepted(const Match &match)
{
    return match.rank != MatchRank::NoMatch;
}

bool isListedBefore(const Match &a, int orderA, const Match &b, int orderB)
{
    return std::tuple(a.rank, a.position, orderA) < std::tuple(b.rank, b.position, orderB);
}

QStringList filterAndSort(const QStringList &names, const FilterSpec &spec)
{
    struct Entry
    {
        int row;
        Match match;
    };
    QList<Entry> entries;
    for (int row = 0; row < names.size(); ++row) {
        const Match match = evaluate(names.at(row), spec);
        if (isAccepted(match))
            entries.append({row, match});
    }
    std::sort(entries.begin(), entries.end(), [](const Entry &a, const Entry &b) {
        return isListedBefore(a.match, a.row, b.match, b.row);
    });

    QStringList result;
    for (const Entry &entry : std::as_const(entries))
        result.append(names.at(entry.row));
    return result;
}

} // namespace TstTargetFilter
