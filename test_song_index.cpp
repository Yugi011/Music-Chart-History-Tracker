/**
 * @file    test_song_index.cpp
 * @brief   Standalone test driver for SongIndex. STUDENT B.
 *
 * @details
 * PROVIDED FOR YOU. Lets you develop and test your half of the project
 * WITHOUT your partner's code existing. It links only ChartLoader.cpp and
 * your SongIndex.cpp.
 *
 * BUILD
 *   g++ -std=c++11 -Wall -Wextra ChartLoader.cpp SongIndex.cpp \
 *       test_song_index.cpp -o test_b
 *
 * RUN
 *   ./test_b
 *
 * @section what What this checks
 *
 * Mostly STRUCTURAL checks -- that your index is internally consistent with
 * the file it loaded.
 *
 * Note the limitation of that approach: an index that is consistently WRONG
 * will pass every check. If add_entry() swapped the title and artist, every
 * structural test here would still succeed. That is why sections 5 and 8
 * also print a few real records -- look at them.
 *
 * Sections 1 and 2 are different: they check split_artists() and
 * days_between() against known answers, because those functions are
 * provided and their behavior is fixed.
 *
 * @author  Juan O. Lopez
 */

#include <iostream>
#include <string>
#include <vector>
#include <algorithm>

#include "ChartLoader.h"
#include "SongIndex.h"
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


static bool contains_name(const vector<string>& list, const string& name)
{
    return find(list.begin(), list.end(), name) != list.end();
}


int main()
{
    cout << "\n############ SongIndex test driver ############\n";


    /* ---------------- 1. split_artists (provided code) ---------------- */

    section("1. split_artists()  -- provided, fixed answers");

    {
        vector<string> r = split_artists("Marc Anthony");
        check_int((long)r.size(), 1, "a solo credit yields one name");
        if (r.size() == 1)
            check(r[0] == "Marc Anthony", "and that name is correct");
    }
    {
        vector<string> r = split_artists("Bad Bunny & Jhay Cortez");
        check_int((long)r.size(), 2, "a collaboration yields two names");
        if (r.size() == 2)
        {
            check(r[0] == "Bad Bunny",   "first name is Bad Bunny");
            check(r[1] == "Jhay Cortez", "second name is Jhay Cortez");
        }
    }
    {
        vector<string> r = split_artists("Wisin & Yandel");
        check_int((long)r.size(), 1,
                  "Wisin & Yandel stays whole -- it is one act");
        if (r.size() == 1)
            check(r[0] == "Wisin & Yandel", "and keeps its ampersand");
    }
    {
        vector<string> r = split_artists("Zion & Lennox");
        check_int((long)r.size(), 1, "Zion & Lennox stays whole");
    }


    /* ---------------- 2. days_between (provided code) ---------------- */

    section("2. days_between()  -- provided, fixed answers");

    check_int(days_between(Date(2020,3,14), Date(2020,3,21)), 7,
              "one ordinary week is 7 days");
    check_int(days_between(Date(2004,2,28), Date(2004,3,6)), 7,
              "a week across a leap February is 7 days");
    check_int(days_between(Date(2019,12,28), Date(2020,1,4)), 7,
              "a week across a year boundary is 7 days");
    check_int(days_between(Date(2020,3,14), Date(2020,3,14)), 0,
              "the same date is 0 days apart");
    check_int(days_between(Date(2020,3,21), Date(2020,3,14)), -7,
              "a backwards span is negative");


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

    SongIndex index;
    for (size_t i = 0; i < entries.size(); i++)
        index.add_entry(entries[i]);


    /* ---------------- 3. counts ---------------- */

    section("3. Counts");

    check_int(index.entry_count(), report.entriesLoaded,
              "entry_count() matches the number of entries loaded");

    check(index.song_count() > 300 && index.song_count() < 600,
          "song_count() is in the expected range (about 430)");

    check(index.artist_count() > 20 && index.artist_count() < 200,
          "artist_count() is in a plausible range");

    cout << "         songs = " << index.song_count()
         << ", artists = " << index.artist_count()
         << ", entries = " << index.entry_count() << "\n";


    /* ---------------- 4. all_songs / all_artists ---------------- */

    section("4. all_songs() and all_artists()");

    vector<SongKey> songs = index.all_songs();
    vector<string> artists = index.all_artists();

    check_int((long)songs.size(), index.song_count(),
              "all_songs() returns song_count() songs");

    check_int((long)artists.size(), index.artist_count(),
              "all_artists() returns artist_count() artists");

    /* No duplicates. */
    {
        vector<SongKey> copy = songs;
        sort(copy.begin(), copy.end());
        bool dup = false;
        for (size_t i = 1; i < copy.size(); i++)
            if (copy[i - 1] == copy[i])
                dup = true;
        check(!dup, "all_songs() has no duplicates");
    }
    {
        vector<string> copy = artists;
        sort(copy.begin(), copy.end());
        bool dup = false;
        for (size_t i = 1; i < copy.size(); i++)
            if (copy[i - 1] == copy[i])
                dup = true;
        check(!dup, "all_artists() has no duplicates");
    }


    /* ---------------- 5. every song is self-consistent ---------------- */

    section("5. Per-song consistency across the whole index");

    {
        long appearanceTotal = 0;
        bool allFound = true;
        bool allSorted = true;
        bool statsAgree = true;
        bool peakValid = true;
        bool datesValid = true;
        bool runsValid = true;

        for (size_t i = 0; i < songs.size(); i++)
        {
            const SongKey& k = songs[i];

            if (!index.has_song(k))
                allFound = false;

            vector<ChartEntry> apps = index.get_appearances(k);
            appearanceTotal += (long)apps.size();

            /* Appearances must be in date order. */
            for (size_t j = 1; j < apps.size(); j++)
                if (!(apps[j - 1].date < apps[j].date))
                    allSorted = false;

            SongStats st;
            if (!index.get_stats(k, st))
            {
                statsAgree = false;
                continue;
            }

            if (st.weeksOnChart != (int)apps.size())
                statsAgree = false;

            /* The peak must be the best position actually achieved. */
            int best = 9999;
            int atBest = 0;
            int atOne = 0;
            for (size_t j = 0; j < apps.size(); j++)
            {
                if (apps[j].position < best) best = apps[j].position;
                if (apps[j].position == 1)   atOne++;
            }
            for (size_t j = 0; j < apps.size(); j++)
                if (apps[j].position == best) atBest++;

            if (st.peakPosition != best)      peakValid = false;
            if (st.weeksAtPeak != atBest)     peakValid = false;
            if (st.weeksAtNumberOne != atOne) peakValid = false;

            if (!apps.empty())
            {
                if (st.debutDate != apps.front().date) datesValid = false;
                if (st.lastDate  != apps.back().date)  datesValid = false;
                if (st.peakDate < st.debutDate)        datesValid = false;
                if (st.lastDate < st.peakDate)         datesValid = false;
            }

            if (st.runCount < 1) runsValid = false;
            if (st.runCount > st.weeksOnChart) runsValid = false;
        }

        check(allFound, "has_song() finds every song in all_songs()");
        check(allSorted, "every appearance list is in date order");
        check_int(appearanceTotal, index.entry_count(),
                  "appearance counts sum to entry_count()");
        check(statsAgree, "weeksOnChart matches the appearance count");
        check(peakValid, "peakPosition, weeksAtPeak, weeksAtNumberOne all correct");
        check(datesValid, "debut <= peak <= last, and endpoints match");
        check(runsValid, "runCount is between 1 and weeksOnChart");

        /* ---- an eyeball check ----
           Every check above compares the index against itself, so an index
           that is consistently wrong passes all of them. If add_entry() put
           the artist in the title field, nothing above would notice. Read
           this and make sure it reads like a real chart history. */
        if (!songs.empty())
        {
            SongKey sample = songs[songs.size() / 2];
            SongStats st;

            if (index.get_stats(sample, st))
            {
                cout << "\n         Sample song -- does this look right?\n";
                cout << "           title   : " << st.song.title << "\n";
                cout << "           artist  : " << st.song.artist << "\n";
                cout << "           genre   : " << st.genre
                     << ", released " << st.releaseYear << "\n";
                cout << "           peak #" << st.peakPosition
                     << ", " << st.weeksOnChart << " weeks on chart, "
                     << st.runCount << " run"
                     << (st.runCount == 1 ? "" : "s") << "\n";
                cout << "           debut " << format_date(st.debutDate)
                     << ", last seen " << format_date(st.lastDate) << "\n";
            }
        }
    }

    /* A song that is certainly absent. */
    check(!index.has_song(SongKey("No Such Song", "No Such Artist")),
          "has_song() is false for a song not in the data");

    check(index.get_appearances(SongKey("No Such Song", "Nobody")).empty(),
          "get_appearances() returns empty for a missing song");

    {
        SongStats junk;
        check(!index.get_stats(SongKey("No Such Song", "Nobody"), junk),
              "get_stats() returns false for a missing song");
    }


    /* ---------------- 6. the artist index ---------------- */

    section("6. The artist index");

    {
        bool allFound = true;
        bool allNonEmpty = true;
        bool allSorted = true;
        bool noDupes = true;

        for (size_t i = 0; i < artists.size(); i++)
        {
            if (!index.has_artist(artists[i]))
                allFound = false;

            vector<SongKey> theirs = index.songs_by_artist(artists[i]);

            if (theirs.empty())
                allNonEmpty = false;

            for (size_t j = 1; j < theirs.size(); j++)
            {
                if (theirs[j] < theirs[j - 1])
                    allSorted = false;
                if (theirs[j] == theirs[j - 1])
                    noDupes = false;
            }
        }

        check(allFound, "has_artist() finds every artist in all_artists()");
        check(allNonEmpty, "every artist has at least one song");
        check(allSorted, "songs_by_artist() comes back sorted");
        check(noDupes, "songs_by_artist() has no duplicates");
    }

    check(!index.has_artist("Nobody At All"),
          "has_artist() is false for an unknown artist");

    check(index.songs_by_artist("Nobody At All").empty(),
          "songs_by_artist() returns empty for an unknown artist");


    /* ---------------- 7. collaborations ---------------- */

    section("7. Collaborations are indexed under each artist");

    {
        /* Find any song whose credit names two artists, then confirm it is
           reachable from BOTH names. This does not assume any particular
           song exists in the data. */
        bool foundCollab = false;
        bool bothReach = true;
        int checked = 0;

        for (size_t i = 0; i < songs.size() && checked < 25; i++)
        {
            vector<string> people = split_artists(songs[i].artist);
            if (people.size() < 2)
                continue;

            foundCollab = true;
            checked++;

            for (size_t p = 0; p < people.size(); p++)
            {
                vector<SongKey> theirs = index.songs_by_artist(people[p]);
                bool here = false;
                for (size_t j = 0; j < theirs.size(); j++)
                    if (theirs[j] == songs[i])
                        here = true;

                if (!here)
                {
                    bothReach = false;
                    cout << "         missing: " << fit(songs[i].title, 30)
                         << " not found under \"" << people[p] << "\"\n";
                }
            }
        }

        check(foundCollab, "the data contains at least one collaboration");
        check(bothReach,
              "every collaboration is reachable from each of its artists");
    }


    /* ---------------- 8. collaborators_of ---------------- */

    section("8. collaborators_of()");

    {
        /* Pick an artist who definitely has a collaborator, by finding a
           multi-artist credit in the data. */
        string who;
        string partner;

        for (size_t i = 0; i < songs.size() && who.empty(); i++)
        {
            vector<string> people = split_artists(songs[i].artist);
            if (people.size() >= 2)
            {
                who = people[0];
                partner = people[1];
            }
        }

        if (!who.empty())
        {
            vector<string> mates = index.collaborators_of(who);

            cout << "         testing with \"" << who << "\"\n";

            check(contains_name(mates, partner),
                  "collaborators_of() includes a known partner");

            check(!contains_name(mates, who),
                  "collaborators_of() does not include the artist themselves");

            bool noDupes = true;
            vector<string> copy = mates;
            sort(copy.begin(), copy.end());
            for (size_t i = 1; i < copy.size(); i++)
                if (copy[i - 1] == copy[i])
                    noDupes = false;
            check(noDupes, "collaborators_of() has no duplicates");

            bool isSorted = true;
            for (size_t i = 1; i < mates.size(); i++)
                if (mates[i] < mates[i - 1])
                    isSorted = false;
            check(isSorted, "collaborators_of() comes back sorted");

            /* ---- an eyeball check ----
               These should be real artist names, not fragments of a credit
               string. If you see something like "Yandel" on its own, the
               atomic-name exception list in ChartTypes.h is not being
               consulted. */
            if (!mates.empty())
            {
                cout << "\n         Collaborators of \"" << who
                     << "\" -- do these look like real artists?\n";
                for (size_t i = 0; i < mates.size() && i < 8; i++)
                    cout << "           " << mates[i] << "\n";
                if (mates.size() > 8)
                    cout << "           ... and " << (mates.size() - 8)
                         << " more\n";
            }
        }

        check(index.collaborators_of("Nobody At All").empty(),
              "collaborators_of() returns empty for an unknown artist");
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
