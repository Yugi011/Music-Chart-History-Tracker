/**
 * @file    ChartTimeline.cpp
 * @brief   Implementation of the date-keyed chart index. STUDENT A.
 *
 * @details
 * ChartTimeline stores weekly charts in a std::map ordered by date.
 * add_entry() keeps each week's entries sorted by chart position.
 * Range queries use lower_bound() and upper_bound() to find weeks in the
 * requested date range.
 *
 * @author  Adrian G. Irizarry Delgado
 * @author  Janiel A. Guzman Garcia
 */


#include "ChartTimeline.h"
#include <algorithm>

using namespace std;


/**
 * @brief Compares two entries by chart position.
 */
static bool comparator(const ChartEntry& A, const ChartEntry& B)
{
    return A.position < B.position;
}


/**
 * @details
 * File the entry under its own date.
 *
 * Remember that twenty entries share each date, and that they may arrive in
 * any order. The subscript operator is your friend here:
 *
 *     weeks[entry.date].push_back(entry);
 *
 * That single line creates an empty WeeklyChart for a date not yet seen, or
 * finds the existing one, and appends either way. Think about why that works
 * -- operator[] on a std::map default-constructs a value when the key is
 * absent, and a default-constructed std::vector is empty.
 *
 * Then keep the week sorted by position, so get_week() comes back in chart
 * order. Two reasonable approaches:
 *
 *   - sort the week after each insertion (simple, wasteful)
 *   - insert at the correct spot, or sort once after all loading is done
 *
 * The provided file happens to be in position order already, so doing
 * nothing appears to work. Do not rely on that -- nothing in the contract
 * promises it, and a shuffled file would break every display in the program.
 */
void ChartTimeline::add_entry(const ChartEntry& entry)
{
    WeeklyChart& week = weeks[entry.date];
    week.push_back(entry);
    std::sort(week.begin(), week.end(), comparator);
}


/**
 * @details
 * One line. Either count() or find() will do; think about which reads more
 * clearly for a yes/no question.
 */
bool ChartTimeline::has_week(const Date& when) const
{
    return weeks.count(when);
}


/**
 * @details
 * Return the week's entries, or an empty WeeklyChart if that date has no
 * chart.
 *
 * @warning Do NOT use operator[] here. This method is const, and operator[]
 *          is not available on a const map for exactly the right reason: it
 *          INSERTS a default value when the key is missing. Asking whether a
 *          week exists would silently create it. Use find() and compare
 *          against end().
 */
WeeklyChart ChartTimeline::get_week(const Date& when) const
{
    auto found = weeks.find(when);
    if(found != weeks.end())
    {
        return found->second;
    }
    return WeeklyChart();
}


/**
 * @details
 * THE METHOD THAT JUSTIFIES THE WHOLE CONTAINER CHOICE.
 *
 * Do NOT walk the entire map testing each date against the range. That
 * works, and it is O(n) every time, and it throws away the only advantage
 * std::map has over the alternative.
 *
 * The shape of the correct solution:
 *
 *     auto start = weeks.lower_bound(from);
 *     auto stop  = weeks.upper_bound(to);
 *     for (auto it = start; it != stop; ++it)
 *         result.push_back(it->first);
 *
 * Two O(log n) lookups plus one pass over only the matching weeks.
 *
 * Be careful about WHICH bound you need at each end:
 *
 *     lower_bound(k)   first key NOT LESS than k   (so, >= k)
 *     upper_bound(k)   first key GREATER than k    (so, > k)
 *
 * The contract says the range is INCLUSIVE at both ends. Work out why
 * lower_bound is right for 'from' and upper_bound is right for 'to', and
 * what would go wrong if you swapped them. Getting this wrong by one week is
 * the single easiest mistake to make in this class, and it will not look
 * like an error -- you will just quietly miss the last week of every range.
 *
 * Also handle a reversed range: if 'from' is after 'to', return empty rather
 * than something strange.
 */
vector<Date> ChartTimeline::weeks_in_range(const Date& from,
                                            const Date& to) const
{
    vector<Date> result;
    if(to < from)
    {
        return result;
    }

    auto start = weeks.lower_bound(from);
    auto stop = weeks.upper_bound(to);
    for(auto it = start; it != stop; it++)
    {
        result.push_back(it->first);
    }
    return result;
}


/**
 * @details
 * This is what lets a user type any date at all and still get a sensible
 * answer. They ask for 2020-03-15, a Sunday, and get the chart for the
 * following Saturday.
 *
 * One call to lower_bound() does it. Remember to check the returned iterator
 * against end() -- a date after the last chart in the data has no answer, and
 * dereferencing end() is undefined behavior.
 *
 * @note An unordered_map cannot implement this method at all without
 *       scanning every key. Worth noting in your writeup.
 */
bool ChartTimeline::nearest_week_on_or_after(const Date& when,
                                              Date& outDate) const
{
    auto found = weeks.lower_bound(when);
    if(found == weeks.end())
    {
        return false;
    }
    outDate = found->first;
    return true;
}


/**
 * @details
 * begin() is already the smallest key in a std::map, so this is O(1) and
 * needs no searching at all. Check for an empty map first.
 */
bool ChartTimeline::first_week(Date& outDate) const
{
    if(weeks.empty())
    {
        return false;
    }
    outDate = weeks.begin()->first;
    return true;
}


/**
 * @details
 * rbegin() is the largest key. Also O(1).
 *
 * Note that you cannot write weeks.end() - 1 -- a map's iterators are
 * bidirectional, not random access, so they do not support arithmetic. Use
 * rbegin(), or --end() on a copy of the iterator.
 */
bool ChartTimeline::last_week(Date& outDate) const
{
    if(weeks.empty())
    {
        return false;
    }
    outDate = weeks.rbegin()->first;
    return true;
}


/**
 * @details
 * Ordinary iteration over the map, collecting the keys.
 *
 * The ordering is FREE -- no sorting required. That is the point, and it is
 * worth comparing against what SongIndex::all_songs() has to do.
 */
vector<Date> ChartTimeline::all_weeks() const
{
    vector<Date> result;
    result.reserve(weeks.size());
    for (const auto& week : weeks)
    {
        result.push_back(week.first);
    }
    return result;
}


/**
 * @details
 * One line. std::map::size() is O(1).
 */
int ChartTimeline::week_count() const
{
    return static_cast<int>(weeks.size());
    
}


/**
 * @details
 * The map's size() is the number of WEEKS, not the number of entries. Sum
 * the sizes of all the weekly charts.
 *
 * This is O(n) in the number of weeks. If that bothers you, you could keep a
 * running total as a member updated by add_entry() -- a reasonable
 * optimization, and worth mentioning in your writeup either way.
 */
int ChartTimeline::entry_count() const
{
    int count = 0;

    for (const auto& week : weeks)
    {
        count += static_cast<int>(week.second.size());
    }

    return count;
}


/**
 * @details
 * Find the week, then find the entry with the requested position.
 *
 * If add_entry() keeps each week sorted by position, you could index
 * directly -- position 1 lives at index 0. That is faster but it assumes the
 * week is complete and correctly sorted. Searching the week for a matching
 * position field is slower by a negligible amount and cannot be wrong.
 * Choose, and be able to defend the choice.
 */
bool ChartTimeline::entry_at(const Date& when, int position,
                             ChartEntry& outEntry) const
{
    auto week = weeks.find(when);
    if(week == weeks.end())
    {
       return false; 
    }
    for(const auto& entry : week->second)
    {
        if(entry.position == position)
        {
            outEntry = entry;
            return true;
        }
    }

    return false;

}
