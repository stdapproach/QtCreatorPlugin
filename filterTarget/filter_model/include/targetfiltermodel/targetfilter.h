#pragma once

#include <QList>
#include <QString>
#include <QStringList>

// Pure filtering logic (QtCore only, no Qt Creator dependencies) so it can be unit-tested
// without Qt Creator.
namespace TstTargetFilter {

// Quality of a match, best first.
enum class MatchRank {
    Prefix = 0,    // the name starts with the whole filter text
    Substring = 1, // the name contains the whole filter text, but not at the beginning
    AnyChar = 2,   // the name contains at least one character of the filter text
    NoMatch = 3
};

struct Match
{
    MatchRank rank = MatchRank::NoMatch;
    // Only used by MatchRank::Substring: index of the first occurrence of the filter text in
    // the name (>= 1); the smaller, the better. 0 for all other ranks.
    int position = 0;

    bool operator==(const Match &) const = default;
};

// A part of a name, in QString positions.
struct TextRange
{
    int start = 0;
    int length = 0;

    bool operator==(const TextRange &) const = default;
};

// The state of the filter. Shared by the model, the UI and the plugin.
struct FilterSpec
{
    // Filter switched off: every name is accepted and the original order is kept.
    bool enabled = true;
    QString text;

    // An empty or switched off filter does not change the list.
    bool isActive() const { return enabled && !text.isEmpty(); }
};

// How well `name` matches `filter` (case-insensitive). An empty filter matches everything with
// MatchRank::Prefix.
Match matchOf(const QString &name, const QString &filter);

// The parts of `name` that matched `filter`, in ascending order without overlaps, for
// highlighting: the filter prefix for MatchRank::Prefix, the first occurrence of the whole filter
// text for MatchRank::Substring and every character shared with the filter (neighbours merged)
// for MatchRank::AnyChar. Empty for an empty filter and for NoMatch.
QList<TextRange> matchedRanges(const QString &name, const QString &filter);

// matchOf() with the filter state: while the filter is not active every name matches with
// MatchRank::Prefix, so nothing is hidden and nothing is reordered.
Match evaluate(const QString &name, const FilterSpec &spec);

// True if a name with this match is shown.
bool isAccepted(const Match &match);

// True if an entry with `a` (at position `orderA` of the original list) has to be listed before
// an entry with `b`: better match first, then the original order. Strict weak ordering.
bool isListedBefore(const Match &a, int orderA, const Match &b, int orderB);

// Convenience for tests and simple callers: accepted names, best match first, equal matches
// in their original order.
QStringList filterAndSort(const QStringList &names, const FilterSpec &spec);

} // namespace TstTargetFilter
