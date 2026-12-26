/**
 * @file    ChartTimeline.h
 * @brief   The chart history, indexed by date. Built on std::map.
 *
 * @details
 * This is half of the project. The other half is SongIndex, which stores the
 * same records keyed by song instead.
 *
 * @section purpose What this half is for
 *
 * Every question about WHEN belongs here:
 *
 *   - what was on the chart the week of 2020-03-14?
 *   - show me every chart between January and June of 2019
 *   - what is the earliest week in the data? the latest?
 *   - there is no chart for 2020-03-15; what is the nearest one after it?
 *   - walk through every week in order
 *
 * @section why_map Why std::map and not std::unordered_map
 *
 * This is the part worth being able to explain, because it is the reason the
 * project uses two different containers.
 *
 * std::map keeps its keys in sorted order, which makes all of the following
 * cheap and easy:
 *
 *   ORDERED ITERATION. Walking a std::map from begin() to end() visits the
 *   weeks in chronological order, automatically. Walking an unordered_map
 *   visits them in whatever order the hash function scattered them, which is
 *   effectively arbitrary.
 *
 *   RANGE QUERIES. lower_bound() and upper_bound() find the boundaries of a
 *   date range in O(log n), and everything between those two iterators is
 *   the answer. An unordered_map cannot do this at all -- it has no concept
 *   of "between". You would have to examine all 1,350 weeks and test each
 *   one, every time.
 *
 *   NEAREST-KEY LOOKUP. lower_bound() also answers "the first week on or
 *   after this date", which works even when that exact date is not in the
 *   data. An unordered_map can only answer "is this exact key present" --
 *   ask it for a key that is not there and all it can tell you is no.
 *
 *   FIRST AND LAST. begin() and rbegin() give the earliest and latest weeks
 *   immediately. In an unordered_map, finding them means scanning everything.
 *
 * The price is that every lookup is O(log n) rather than O(1), because the
 * map walks down a tree comparing keys. With 1,350 weeks that is about 11
 * comparisons per lookup.
 *
 * @section yours What you implement
 *
 * Every method below. The declarations and the contracts are given; the
 * bodies are in ChartTimeline.cpp, each marked TODO.
 *
 * @author  Adrian G. Irizarry Delgado
 * @author  Janiel Guzman Garcia
 */

#ifndef CHARTTIMELINE_H
#define CHARTTIMELINE_H

#include <map>
#include <vector>
#include <string>

#include "ChartTypes.h"


/**
 * @class ChartTimeline
 * @brief Chart history organized by week, supporting ordered and range
 *        queries.
 */
class ChartTimeline
{
    public:

       

        /**
         * @brief Adds one chart entry to the timeline.
         *
         * @param entry The entry to add.
         *
         * @details
         * Called once per line of charts.txt, about 27,000 times. The entry
         * is filed under its own date.
         *
         * Entries may arrive in any order, and more than one entry shares
         * each date -- twenty per week. Make sure a second entry for a date
         * already present is added to that week rather than replacing it.
         *
         * @note Keeping each week's entries sorted by position is worth
         *       doing, since callers will expect get_week() to come back in
         *       chart order. The input file happens to be ordered already,
         *       but relying on that is fragile.
         */
        void add_entry(const ChartEntry& entry);

        /**
         * @brief Reports whether a chart exists for the given date.
         *
         * @param when The date to check.
         * @return true if that exact week is present.
         *
         * @note Chart dates are Saturdays. Asking about a Wednesday will
         *       correctly return false, which is why
         *       nearest_week_on_or_after() exists.
         */
        bool has_week(const Date& when) const;

        /**
         * @brief Returns one week's chart.
         *
         * @param when The week to retrieve.
         * @return That week's entries in position order, or an empty vector
         *         if there is no chart for that date.
         */
        WeeklyChart get_week(const Date& when) const;

        /**
         * @brief Lists every chart date within a range, inclusive.
         *
         * @param from The earliest date to include.
         * @param to   The latest date to include.
         * @return The matching dates in chronological order. Empty if the
         *         range contains no charts, or if @p from falls after
         *         @p to.
         *
         * @details
         * THE METHOD THAT JUSTIFIES THE WHOLE CONTAINER CHOICE.
         *
         * Do NOT walk the entire map testing each date against the range.
         * That works, and it is O(n) every time, and it throws away the only
         * advantage std::map has over the alternative.
         *
         * Use lower_bound() to find where the range starts and upper_bound()
         * to find where it ends, then iterate between them. Two O(log n)
         * lookups plus one pass over only the matching weeks.
         *
         * Be careful about which bound you need at the far end. lower_bound
         * returns the first key NOT LESS than its argument; upper_bound
         * returns the first key GREATER than its argument. One of those
         * includes a date that exactly matches @p to and the other excludes
         * it. Work out which you want -- the contract above says inclusive.
         */
        std::vector<Date> weeks_in_range(const Date& from,
                                         const Date& to) const;

        /**
         * @brief Returns the first chart date on or after the given date.
         *
         * @param when The date to search from.
         * @param[out] outDate Set to the found date if one exists, and left
         *                     unchanged otherwise.
         * @return true if such a week exists.
         *
         * @details
         * This is what lets a user type any date at all and still get a
         * sensible answer. They ask for 2020-03-15, a Sunday, and get the
         * chart for the following Saturday.
         *
         * One call to lower_bound() does it. Remember to check the returned
         * iterator against end() -- a date after the last chart in the data
         * has no answer.
         *
         * @note An unordered_map cannot implement this method at all without
         *       scanning every key. Worth noting in your writeup.
         */
        bool nearest_week_on_or_after(const Date& when, Date& outDate) const;

        /**
         * @brief Returns the earliest chart date in the data.
         *
         * @param[out] outDate Set to the earliest date if any exist.
         * @return true if the timeline holds at least one week.
         *
         * @note O(1) with a std::map -- begin() is already the smallest key.
         */
        bool first_week(Date& outDate) const;

        /**
         * @brief Returns the latest chart date in the data.
         *
         * @param[out] outDate Set to the latest date if any exist.
         * @return true if the timeline holds at least one week.
         *
         * @note rbegin() is the largest key. Also O(1).
         */
        bool last_week(Date& outDate) const;

        /**
         * @brief Returns every chart date, in chronological order.
         *
         * @return All dates, earliest first. Empty if the timeline is empty.
         *
         * @details Ordinary iteration over the map. The ordering is free --
         *          no sorting required, which is the point.
         */
        std::vector<Date> all_weeks() const;

        /**
         * @brief Returns the number of weeks in the timeline.
         * @return The count of distinct chart dates.
         */
        int week_count() const;

        /**
         * @brief Returns the total number of chart entries stored.
         * @return The sum across all weeks. Roughly 20 times week_count().
         */
        int entry_count() const;

        /**
         * @brief Returns the song at a given position in a given week.
         *
         * @param when     The week to look in.
         * @param position The chart position, 1 through 20.
         * @param[out] outEntry Set to the matching entry if found.
         * @return true if that week exists and holds that position.
         *
         * @details Useful for "who was number one that week?" -- pass 1.
         */
        bool entry_at(const Date& when, int position,
                      ChartEntry& outEntry) const;

    private:
        /**
         * The index. One key per chart week, each holding that week's
         * twenty entries.
         *
         * std::map keeps these keys sorted by Date, using the operator< in
         * ChartTypes.h. That sorted order is what every range and ordered
         * query in this class depends on.
         */
        std::map<Date, WeeklyChart> weeks;
};

#endif  // CHARTTIMELINE_H
