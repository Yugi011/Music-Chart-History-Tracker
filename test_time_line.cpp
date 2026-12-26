/**
 * @file    test_time_line.cpp
 * @brief   Standalone test driver for ChartTimeline. STUDENT A.
 *
 * @details
 * PROVIDED FOR YOU. Lets you develop and test your half of the project
 * WITHOUT your partner's code existing. It links only ChartLoader.cpp and
 * your ChartTimeline.cpp.
 *
 * BUILD
 *   g++ -std=c++11 -Wall -Wextra ChartLoader.cpp ChartTimeline.cpp \
 *       test_time_line.cpp -o test_a
 *
 * RUN
 *   ./test_a
 *
 * @section what What this checks
 *
 * Mostly STRUCTURAL checks. They do not know what the "right" answers are
 * for this dataset -- they verify that your timeline is internally
 * consistent with the file it loaded, which is what actually catches bugs.
 *
 * Note the limitation of that approach: a timeline that is consistently
 * WRONG will pass every check. If add_entry() stored the artist in the title
 * field, every structural test here would still succeed. That is why
 * sections 4 and 7 also print a few real records -- look at them.
 *
 * Expect everything to fail before you implement anything. Work down the
 * list in order; each section depends on the ones above it.
 *
 * @author  Juan O. Lopez
 */

#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <set>

#include "ChartLoader.h"
#include "ChartTimeline.h"
#include "StringUtils.h"

using namespace std;


static int testsRun = 0;
static int testsPassed = 0;


static void check(bool condition, const string& label)
{
    testsRun++;
    if (condition)
    {
        testsPassed++;
        cout << "  [ ok ] " << label << "\n";
    }
    else
    {
        cout << "  [FAIL] " << label << "\n";
    }
}


static void check_int(long actual, long expected, const string& label)
{
    bool ok = (actual == expected);
    cout << (ok ? "  [ ok ] " : "  [FAIL] ") << label;
    if (!ok)
        cout << "   (expected " << expected << ", got " << actual << ")";
    cout << "\n";
    testsRun++;
    if (ok) testsPassed++;
}


/**
 * @brief Prints a section heading.
 *
 * @note Uses display_width() rather than size() to work out the padding.
 *       The section names here are all plain ASCII so it makes no
 *       difference today, but size() counts bytes and would miscount any
 *       heading containing an accent. Getting into the habit costs nothing.
 */
static void section(const string& name)
{
    size_t width = display_width(name);
    cout << "\n== " << name << " "
         << string(width < 56 ? 56 - width : 1, '=') << "\n";
}


int main()
{
    cout << "\n############ ChartTimeline test driver ############\n";

    /* ---------------- load the data ---------------- */

    vector<ChartEntry> entries;
    LoadReport report;

    cout << "\n";
    if (!load_chart_file("charts.txt", entries, report))
    {
        print_load_report(report);
        cout << "\nCannot continue without the data file.\n";
        return 1;
    }
    print_load_report(report);

    ChartTimeline timeline;
    for (size_t i = 0; i < entries.size(); i++)
        timeline.add_entry(entries[i]);


    /* ---------------- 1. counts ---------------- */

    section("1. Counts");

    check_int(timeline.entry_count(), report.entriesLoaded,
              "entry_count() matches the number of entries loaded");

    check(timeline.week_count() > 1000 && timeline.week_count() < 1500,
          "week_count() is in the expected range (about 1350)");

    cout << "         weeks = " << timeline.week_count()
         << ", entries = " << timeline.entry_count() << "\n";


    /* ---------------- 2. first and last ---------------- */

    section("2. First and last week");

    Date first, last;
    bool haveFirst = timeline.first_week(first);
    bool haveLast  = timeline.last_week(last);

    check(haveFirst, "first_week() reports a date");
    check(haveLast,  "last_week() reports a date");

    if (haveFirst && haveLast)
    {
        cout << "         first = " << format_date(first)
             << ", last = " << format_date(last) << "\n";
        check(first < last, "the first week falls before the last");
        check(timeline.has_week(first), "has_week() finds the first week");
        check(timeline.has_week(last),  "has_week() finds the last week");
    }


    /* ---------------- 3. ordered iteration ---------------- */

    section("3. all_weeks() is sorted and complete");

    vector<Date> weeks = timeline.all_weeks();

    check_int((long)weeks.size(), timeline.week_count(),
              "all_weeks() returns week_count() dates");

    bool sorted = true;
    for (size_t i = 1; i < weeks.size(); i++)
    {
        if (!(weeks[i - 1] < weeks[i]))
        {
            sorted = false;
            break;
        }
    }
    check(sorted, "all_weeks() comes back in strictly ascending order");

    if (!weeks.empty() && haveFirst && haveLast)
    {
        check(weeks.front() == first, "the first element is first_week()");
        check(weeks.back()  == last,  "the last element is last_week()");
    }


    /* ---------------- 4. one week's chart ---------------- */

    section("4. A single week");

    if (!weeks.empty())
    {
        Date sample = weeks[weeks.size() / 2];
        WeeklyChart chart = timeline.get_week(sample);

        cout << "         sampling " << format_date(sample) << "\n";

        check(!chart.empty(), "get_week() returns a non-empty chart");
        check_int((long)chart.size(), 20, "the week holds 20 entries");

        /* Positions must be 1..20 with no gaps and no repeats. */
        set<int> positions;
        bool allInRange = true;
        for (size_t i = 0; i < chart.size(); i++)
        {
            positions.insert(chart[i].position);
            if (chart[i].position < 1 || chart[i].position > 20)
                allInRange = false;
        }
        check(allInRange, "every position is between 1 and 20");
        check_int((long)positions.size(), (long)chart.size(),
                  "no two entries share a position");

        /* Sorted by position, as the contract promises. */
        bool inOrder = true;
        for (size_t i = 1; i < chart.size(); i++)
            if (chart[i - 1].position > chart[i].position)
                inOrder = false;
        check(inOrder, "the week comes back sorted by position");

        /* Every entry carries the date it was filed under. */
        bool datesMatch = true;
        for (size_t i = 0; i < chart.size(); i++)
            if (chart[i].date != sample)
                datesMatch = false;
        check(datesMatch, "every entry carries the week's own date");

        /* ---- an eyeball check ----
           Every check above compares the timeline against itself, so a
           timeline that is consistently wrong passes all of them. If
           add_entry() put the artist in the title field, for instance,
           nothing above would notice. Read these five lines and make sure
           they look like a music chart. */
        if (!chart.empty())
        {
            cout << "\n         Top 5 that week -- does this look right?\n";
            for (size_t i = 0; i < chart.size() && i < 5; i++)
            {
                cout << "           " << setw(2) << chart[i].position << ". "
                     << fit(chart[i].title, 32) << "  "
                     << fit(chart[i].artist, 24) << "  "
                     << chart[i].genre << "\n";
            }
        }
    }

    /* A date that is certainly not a chart week. */
    check(!timeline.has_week(Date(1850, 1, 1)),
          "has_week() is false for a date not in the data");

    check(timeline.get_week(Date(1850, 1, 1)).empty(),
          "get_week() returns empty for a missing date");


    /* ---------------- 5. entry_at ---------------- */

    section("5. entry_at()");

    if (!weeks.empty())
    {
        Date sample = weeks[weeks.size() / 2];
        ChartEntry top;

        check(timeline.entry_at(sample, 1, top),
              "entry_at(week, 1) finds the number one song");

        if (timeline.entry_at(sample, 1, top))
        {
            check_int(top.position, 1, "the returned entry is position 1");
            check(top.date == sample, "the returned entry has the right date");
        }

        ChartEntry nothing;
        check(!timeline.entry_at(sample, 99, nothing),
              "entry_at() fails for a position outside the chart");

        check(!timeline.entry_at(Date(1850, 1, 1), 1, nothing),
              "entry_at() fails for a week that does not exist");
    }


    /* ---------------- 6. nearest_week_on_or_after ---------------- */

    section("6. nearest_week_on_or_after()");

    if (haveFirst && haveLast)
    {
        Date found;

        check(timeline.nearest_week_on_or_after(first, found) && found == first,
              "an exact chart date returns itself");

        check(timeline.nearest_week_on_or_after(Date(1850, 1, 1), found)
                  && found == first,
              "a date before everything returns the first week");

        check(!timeline.nearest_week_on_or_after(Date(2200, 1, 1), found),
              "a date after everything returns false");

        /* A Sunday, one day past a known Saturday chart, should roll
           forward to the following week. */
        if (weeks.size() > 10)
        {
            Date sat = weeks[10];
            Date nextSat = weeks[11];
            Date sunday = sat;
            sunday.day += 1;      /* crude, but fine for mid-month dates */

            if (sunday.day <= 28)
            {
                bool ok = timeline.nearest_week_on_or_after(sunday, found);
                check(ok && found == nextSat,
                      "a date just after a chart week rolls to the next one");
            }
        }
    }


    /* ---------------- 7. weeks_in_range ---------------- */

    section("7. weeks_in_range()  -- the important one");

    if (!weeks.empty() && haveFirst && haveLast)
    {
        /* The full span must give back everything. */
        vector<Date> all = timeline.weeks_in_range(first, last);
        check_int((long)all.size(), (long)weeks.size(),
                  "the full span returns every week");

        /* Both endpoints must be INCLUDED. */
        if (!all.empty())
        {
            check(all.front() == first, "the range includes its start date");
            check(all.back()  == last,  "the range includes its end date");
        }

        /* A single-week range. */
        Date one = weeks[weeks.size() / 2];
        vector<Date> single = timeline.weeks_in_range(one, one);
        check_int((long)single.size(), 1,
                  "a range of one date returns exactly that week");

        /* An interior range of known size. */
        if (weeks.size() > 60)
        {
            Date from = weeks[20];
            Date to   = weeks[40];
            vector<Date> span = timeline.weeks_in_range(from, to);
            check_int((long)span.size(), 21,
                      "weeks[20] through weeks[40] is 21 weeks inclusive");

            bool ascending = true;
            for (size_t i = 1; i < span.size(); i++)
                if (!(span[i - 1] < span[i]))
                    ascending = false;
            check(ascending, "the range comes back in ascending order");

            /* ---- an eyeball check ----
               The endpoints are the easiest thing to get wrong here, and
               an off-by-one at either end does not look like an error --
               you just quietly miss a week. Compare these against the
               range you asked for. */
            if (!span.empty())
            {
                cout << "\n         Asked for " << format_date(from)
                     << " through " << format_date(to) << "\n";
                cout << "         Got      " << format_date(span.front())
                     << " through " << format_date(span.back())
                     << "   (" << span.size() << " weeks)\n";
            }
        }

        /* A reversed range is not an error, but it is empty. */
        check(timeline.weeks_in_range(last, first).empty(),
              "a reversed range returns empty");

        /* A range entirely outside the data. */
        check(timeline.weeks_in_range(Date(1800,1,1), Date(1801,1,1)).empty(),
              "a range before all data returns empty");

        check(timeline.weeks_in_range(Date(2200,1,1), Date(2201,1,1)).empty(),
              "a range after all data returns empty");
    }


    /* ---------------- summary ---------------- */

    cout << "\n##################################################\n";
    cout << "  Passed " << testsPassed << " of " << testsRun << "\n";
    if (testsPassed == testsRun)
        cout << "  ALL CHECKS PASSED\n";
    else
        cout << "  " << (testsRun - testsPassed)
             << " still failing -- see the [FAIL] lines above\n";
    cout << "##################################################\n\n";

    return (testsPassed == testsRun) ? 0 : 1;
}
