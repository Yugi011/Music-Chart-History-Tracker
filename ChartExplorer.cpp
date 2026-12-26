/**
 * @file    ChartExplorer.cpp
 * @brief   Main program for the Cartelera Musical chart explorer.
 *
 * @details
 * Loads charts.txt into BOTH indexes, then answers queries about it.
 *
 * @section provided What is already done for you
 *
 *   - the data load at startup, feeding both indexes
 *   - the integration check that compares the two entry counts
 *   - the menu loop and all input handling
 *   - the display helpers below
 *   - option 1  (chart for one week)   -- worked example for STUDENT A
 *   - option 4  (song chart history)   -- worked example for STUDENT B
 *   - option 11 (the benchmark)        -- entirely in Benchmark.cpp
 *
 * @section todo What you need to do
 *
 *   - ChartTimeline.cpp         (Student A)
 *   - SongIndex.cpp             (Student B)
 *   - options 2, 3              (Student A's queries)
 *   - options 5, 6, 7           (Student B's queries)
 *   - options 8, 9              (Student A -- these call Student B's code)
 *   - option 10                 (both of you)
 *
 * Everything you write in THIS file is one of the show_*() functions marked
 * TODO below. Nothing above the first TODO needs changing.
 *
 * @section which Which index answers which question
 *
 * Every query belongs to one index or the other, and the reason is always
 * the same: is the question an EXACT LOOKUP, or does it need ORDER?
 *
 *   Options 1-3   ChartTimeline    questions about WHEN
 *   Options 4-7   SongIndex        questions about WHICH SONG or ARTIST
 *   Options 8-9   SongIndex        need every song, then ranking
 *   Option 10     BOTH             a date range from one, statistics from the other
 *   Option 11     BOTH             measures the difference
 *
 * Before writing any query, say out loud which index it needs and why. If
 * you find yourself scanning all 27,000 entries to answer something, you
 * have almost certainly reached for the wrong half.
 *
 * @section build How to compile
 * @code
 * g++ -std=c++11 -Wall -Wextra ChartLoader.cpp ChartTimeline.cpp \
 *     SongIndex.cpp Benchmark.cpp ChartExplorer.cpp -o explorer
 * @endcode
 *
 * @warning The ARTISTS and SONG TITLES are real. The CHART POSITIONS and
 *          DATES are simulated. Do not cite any of this as fact.
 *
 * @author  Adrian G. Irizarry Delgado
 * @author  Janiel A. Guzman Garcia
 */

#include <iostream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <map>
#include <set>

#include "ChartTypes.h"
#include "ChartLoader.h"
#include "ChartTimeline.h"
#include "SongIndex.h"
#include "StringUtils.h"
#include "Benchmark.h"

using namespace std;


/** The data file, expected in the same folder as the program. */
static const char* DATA_FILE = "charts.txt";

/** How many results to show in a ranking by default. */
static const int DEFAULT_TOP_N = 15;


/* ==================================================================== */
/*  Display helpers -- provided                                         */
/* ==================================================================== */

/**
 * @brief Prints one chart entry as a single aligned line.
 *
 * @note Uses fit() from StringUtils.h rather than setw() for the text
 *       columns. setw() counts bytes, and an accented character takes two
 *       bytes in UTF-8, so setw() would misalign every row containing one.
 */
static void print_entry_line(const ChartEntry& entry)
{
    cout << "   " << setw(3) << entry.position << ". "
         << fit(entry.title, 34) << "  "
         << fit(entry.artist, 28) << "  "
         << entry.genre << "\n";
}


/** @brief Prints one chart entry with its date, for cross-week listings. */
static void print_dated_line(const ChartEntry& entry)
{
    cout << "   " << format_date(entry.date)
         << "   #" << setw(2) << entry.position << "  "
         << fit(entry.title, 32) << "  "
         << fit(entry.artist, 26) << "\n";
}


/** @brief Prints a full statistics block for one song. */
static void print_stats(const SongStats& s)
{
    cout << "   " << s.song.title << "\n";
    cout << "   " << s.song.artist << "\n";
    cout << "   " << s.genre << ", released " << s.releaseYear << "\n";
    cout << "   ------------------------------------------------\n";
    cout << "   Peak position    : #" << s.peakPosition
         << "   (" << s.weeksAtPeak << " week"
         << (s.weeksAtPeak == 1 ? "" : "s") << " there)\n";
    cout << "   Weeks on chart   : " << s.weeksOnChart << "\n";
    cout << "   Weeks at #1      : " << s.weeksAtNumberOne << "\n";
    cout << "   Debut            : " << format_date(s.debutDate) << "\n";
    cout << "   Reached peak     : " << format_date(s.peakDate) << "\n";
    cout << "   Last seen        : " << format_date(s.lastDate) << "\n";
    cout << "   Separate runs    : " << s.runCount;
    if (s.runCount > 1)
        cout << "   (it re-entered the chart)";
    cout << "\n";
}


/* ==================================================================== */
/*  Input helpers -- provided                                           */
/* ==================================================================== */

/** @brief Prompts, then reads and trims one line. */
static string ask_line(const string& prompt)
{
    cout << prompt;
    string line;
    getline(cin, line);
    return trim(line);
}


/**
 * @brief  Prompts for a date, re-asking until it parses or the user cancels.
 *
 * @param prompt        What to print.
 * @param[out] outDate  The parsed date.
 * @return true if a date was entered, false if the user pressed Enter to
 *         cancel.
 */
static bool ask_date(const string& prompt, Date& outDate)
{
    while (true)
    {
        string text = ask_line(prompt);

        if (text.empty())
            return false;               // blank line cancels

        if (parse_date(text, outDate))
            return true;

        cout << "  !! Use the form YYYY-MM-DD, for example 2020-03-14.\n";
        cout << "     Press Enter alone to cancel.\n";
    }
}


/**
 * @brief  Prompts for a positive integer, with a default.
 *
 * @param prompt       What to print.
 * @param defaultValue Used when the user presses Enter alone.
 * @return The number entered, or @p defaultValue.
 */
static int ask_count(const string& prompt, int defaultValue)
{
    string text = ask_line(prompt);

    if (text.empty())
        return defaultValue;

    istringstream in(text);
    int value = 0;

    if (!(in >> value) || value < 1)
    {
        cout << "  !! Not a positive number. Using " << defaultValue << ".\n";
        return defaultValue;
    }

    return value;
}


/**
 * @brief  Reads the user's menu choice, re-asking until it is valid.
 *
 * @details
 * Same pattern as the earlier projects, and the same two details make it
 * safe. On success, cin.ignore() discards the rest of the line so the next
 * getline() does not read a stray newline. On failure, cin.clear() resets
 * the error flag before the bad input is discarded -- skip either one and
 * this loop spins forever.
 *
 * @return A valid menu number between 0 and 11.
 */
static int read_menu_choice()
{
    int choice = 0;

    while (true)
    {
        cout << "Choose an option: ";

        if (cin >> choice)
        {
            cin.ignore(10000, '\n');

            if (choice >= 0 && choice <= 11)
                return choice;

            cout << "  !! Please enter a number from 0 to 11.\n";
        }
        else if (cin.eof())
        {
            cin.clear();
            cout << "\n";
            return 0;                   // end of input: treat as Exit
        }
        else
        {
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "  !! Please enter a number from 0 to 11.\n";
        }
    }
}


/* ==================================================================== */
/*  Song lookup helper -- provided                                      */
/* ==================================================================== */

/**
 * @brief  Asks the user for a song, helping them find the exact key.
 *
 * @details
 * PROVIDED, and worth reading for what it reveals about the hash index.
 *
 * A SongKey is a title AND an artist, so an exact lookup needs both -- and
 * the user will rarely know that a song is credited to exactly
 * "Bad Bunny & Jhay Cortez". So this asks for the title, then finds every
 * song with that title.
 *
 * NOTE WHAT THAT COSTS. Finding songs by title alone means examining EVERY
 * song in the index, because the hash is computed from the title and artist
 * together. There is no shortcut: a hash table cannot answer a partial-key
 * question. That scan is O(n) and it is the one slow operation in this
 * program.
 *
 * If title-only lookup were a common need, the fix would be a THIRD index --
 * an unordered_map from title to the songs with that title. That is exactly
 * the reasoning behind SongIndex's byArtist index, applied again.
 *
 * @param index The song index to search.
 * @param[out] outKey The chosen song.
 * @return true if a song was chosen, false if cancelled or not found.
 */
static bool ask_song(const SongIndex& index, SongKey& outKey)
{
    string title = ask_line("  Song title: ");

    if (title.empty())
        return false;

    /* The O(n) scan described above. */
    vector<SongKey> matches;
    vector<SongKey> all = index.all_songs();

    for (size_t i = 0; i < all.size(); i++)
        if (equals_ignore_case(all[i].title, title))
            matches.push_back(all[i]);

    if (matches.empty())
    {
        cout << "  No song with that title charted.\n";
        return false;
    }

    if (matches.size() == 1)
    {
        outKey = matches[0];
        return true;
    }

    /* Several songs share this title -- "Mi Gente" is in the data twice,
       by Héctor Lavoe and by J Balvin. Let the user pick. */
    sort(matches.begin(), matches.end());

    cout << "\n  " << matches.size() << " songs share that title:\n";
    for (size_t i = 0; i < matches.size(); i++)
        cout << "   " << (i + 1) << ". " << matches[i].artist << "\n";

    int pick = ask_count("  Which one? ", 1);

    if (pick < 1 || pick > (int)matches.size())
    {
        cout << "  !! Out of range. Cancelled.\n";
        return false;
    }

    outKey = matches[pick - 1];
    return true;
}


/* ==================================================================== */
/*  Menu -- provided                                                    */
/* ==================================================================== */

static void print_menu(const ChartTimeline& timeline, const SongIndex& songs)
{
    Date first, last;
    bool haveSpan = timeline.first_week(first) && timeline.last_week(last);

    cout << "\n--------------------------------------------------------\n";
    cout << "  CARTELERA MUSICAL DE PUERTO RICO  (simulated data)\n";
    cout << "  " << timeline.week_count() << " weeks";
    if (haveSpan)
        cout << ", " << format_date(first) << " to " << format_date(last);
    cout << "\n";
    cout << "  " << songs.song_count() << " songs, "
         << songs.artist_count() << " artists, "
         << timeline.entry_count() << " chart entries\n";
    cout << "--------------------------------------------------------\n";
    cout << "  BY DATE  (std::map)\n";
    cout << "   1. Chart for one week\n";
    cout << "   2. Weeks in a date range\n";
    cout << "   3. Number ones over a date range\n";
    cout << "\n  BY SONG OR ARTIST  (std::unordered_map)\n";
    cout << "   4. Chart history of a song\n";
    cout << "   5. Statistics for a song\n";
    cout << "   6. Songs by an artist\n";
    cout << "   7. An artist's collaborators\n";
    cout << "\n  RANKINGS\n";
    cout << "   8. Longest-running songs\n";
    cout << "   9. Most weeks at number one\n";
    cout << "  10. Genre breakdown over a date range\n";
    cout << "\n  PERFORMANCE\n";
    cout << "  11. Benchmark: map vs. unordered_map\n";
    cout << "\n   0. Exit\n";
    cout << "--------------------------------------------------------\n";
}


/* ==================================================================== */
/*  OPTION 1 -- PROVIDED, worked example for STUDENT A                  */
/* ==================================================================== */

/**
 * @brief Shows one week's chart.
 *
 * @details
 * COMPLETE. Your worked example for three things:
 *
 *   1. ASKING FOR A DATE. ask_date() handles the parsing and the retry loop,
 *      and returns false when the user cancels.
 *
 *   2. FALLING BACK GRACEFULLY. Chart weeks are Saturdays. A user who types
 *      a Wednesday gets no exact match, so this rolls forward to the next
 *      chart using nearest_week_on_or_after() and says so. That method only
 *      exists because std::map keeps its keys ordered -- an unordered_map
 *      could tell you the date was absent and nothing more.
 *
 *   3. DISPLAYING A WEEK. get_week() returns the entries already sorted by
 *      position, so printing them is a plain loop.
 */
static void show_one_week(const ChartTimeline& timeline)
{
    Date wanted;

    if (!ask_date("  Date (YYYY-MM-DD): ", wanted))
    {
        cout << "  Cancelled.\n";
        return;
    }

    Date actual = wanted;

    if (!timeline.has_week(wanted))
    {
        /* No chart that day. Roll forward to the next one. */
        if (!timeline.nearest_week_on_or_after(wanted, actual))
        {
            cout << "  No chart on or after " << format_date(wanted) << ".\n";

            Date last;
            if (timeline.last_week(last))
                cout << "  The data ends at " << format_date(last) << ".\n";
            return;
        }

        cout << "  No chart published on " << format_date(wanted)
             << ". Showing the next one.\n";
    }

    WeeklyChart chart = timeline.get_week(actual);

    if (chart.empty())
    {
        cout << "  No entries for that week.\n";
        return;
    }

    cout << "\n  CHART FOR " << format_date(actual)
         << "   (" << chart.size() << " entries)\n";
    cout << "  ------------------------------------------------------\n";

    for (size_t i = 0; i < chart.size(); i++)
        print_entry_line(chart[i]);
}


/* ==================================================================== */
/*  Helpers -- STUDENT A                                                */
/* ==================================================================== */

/**
 * @brief Prompts for a valid, ordered date range.
 *
 * @return true if both dates were entered and the end is not before the
 *         start; false if the user cancels or the range is reversed.
 */
static bool ask_date_range(Date& from, Date& to)
{
    if (!ask_date("  Start date (YYYY-MM-DD): ", from))
    {
        cout << "  Cancelled.\n";
        return false;
    }

    if (!ask_date("  End date (YYYY-MM-DD): ", to))
    {
        cout << "  Cancelled.\n";
        return false;
    }

    if (to < from)
    {
        cout << "  !! The end date must not be before the start date.\n";
        return false;
    }

    return true;
}


/** @brief Prints one run of consecutive weeks at number one. */
static void print_number_one_run(const ChartEntry& first, int weeks)
{
    print_dated_line(first);
    if (weeks > 1)
    {
        cout << "                     held #1 for " << weeks << " weeks\n";
    }
}


/* ==================================================================== */
/*  OPTION 2 -- STUDENT A                                               */
/* ==================================================================== */

/**
 * @brief Lists the chart weeks falling inside a date range.
 *
 * @details
 * Ask for two dates with ask_date(), then list the matching chart weeks.
 * For more than 20 matches, show the first and last 10 with a count of the
 * omitted weeks between them.
 *
 * Handle these cases:
 *   - the user cancels either prompt
 *   - the range is reversed (from after to)
 *   - the range contains no chart weeks at all
 *
 * @note This is the query that justifies std::map. Mention in your
 *       COMPARISON document what an unordered_map would have to do instead
 *       -- and what that would cost on every single call.
 */
static void show_weeks_in_range(const ChartTimeline& timeline)
{
    Date from, to;
    if (!ask_date_range(from, to)) return;

    vector<Date> weeks = timeline.weeks_in_range(from, to);
    if (weeks.empty())
    {
        cout << "  No chart weeks between " << format_date(from)
             << " and " << format_date(to) << ".\n";
        return;
    }

    cout << "\n  " << weeks.size() << " chart weeks from "
         << format_date(from) << " to " << format_date(to) << "\n";

    if (weeks.size() > 20)
    {
        for (size_t i = 0; i < 10; i++)
        {
            cout << "   " << format_date(weeks[i]) << "\n";
        }

        cout << "   ... " << weeks.size() - 20 << " more ...\n";

        for (size_t i = weeks.size() - 10; i < weeks.size(); i++)
        {
            cout << "   " << format_date(weeks[i]) << "\n";
        }
    }
    else
    {
        for (const Date& week : weeks)
        {
            cout << "   " << format_date(week) << "\n";
        }
    }
}


/* ==================================================================== */
/*  OPTION 3 -- STUDENT A                                               */
/* ==================================================================== */

/**
 * @brief Shows the number one song for every week in a date range.
 *
 * @details
 * Ask for two dates, get the matching weeks with weeks_in_range(), then use
 * entry_at(week, 1, entry) to pull and display each chart topper.
 *
 * Consecutive weeks with the same song at number one are collapsed into a
 * single run, using the chronological order returned by weeks_in_range().
 */
static void show_number_ones(const ChartTimeline& timeline)
{
    Date from, to;
    if (!ask_date_range(from, to)) return;

    vector<Date> weeks = timeline.weeks_in_range(from, to);
    if (weeks.empty())
    {
        cout << "  No chart weeks between " << format_date(from)
             << " and " << format_date(to) << ".\n";
        return;
    }

    cout << "\n  NUMBER ONES (" << weeks.size() << " chart weeks) from "
         << format_date(from) << " to " << format_date(to) << "\n";
    cout << "  ------------------------------------------------------\n";

    ChartEntry current;
    int runLength = 0;

    for (const Date& week : weeks)
    {
        ChartEntry entry;
        if (timeline.entry_at(week, 1, entry))
        {
            if (runLength > 0 && entry.key() == current.key())
            {
                runLength++;
            }
            else
            {
                if (runLength > 0)
                {
                    print_number_one_run(current, runLength);
                }

                current = entry;
                runLength = 1;
            }
        }
    }

    if (runLength > 0)
    {
        print_number_one_run(current, runLength);
    }
}


/* ==================================================================== */
/*  OPTION 4 -- PROVIDED, worked example for STUDENT B                  */
/* ==================================================================== */

/**
 * @brief Shows every chart appearance of one song.
 *
 * @details
 * COMPLETE. Your worked example for three things:
 *
 *   1. IDENTIFYING A SONG. ask_song() handles the title prompt and the
 *      disambiguation when several songs share a title. Read its comment --
 *      it explains why finding a song by title alone costs a full scan, and
 *      what you would do about it if that mattered.
 *
 *   2. THE LOOKUP ITSELF. Once you have a SongKey, get_appearances() is
 *      O(1). That is the whole reason this half uses a hash table.
 *
 *   3. READING THE TRAJECTORY. The appearances come back in date order, so
 *      the output reads as the song's rise and fall. Note that the index
 *      guarantees that ordering because add_entry() maintains it -- the
 *      unordered_map itself does not order anything.
 */
static void show_song_history(const SongIndex& songs)
{
    SongKey key;

    if (!ask_song(songs, key))
    {
        cout << "  Cancelled.\n";
        return;
    }

    vector<ChartEntry> appearances = songs.get_appearances(key);

    if (appearances.empty())
    {
        cout << "  That song has no chart appearances.\n";
        return;
    }

    cout << "\n  " << key.title << "\n";
    cout << "  " << key.artist << "\n";
    cout << "  " << appearances.size() << " week"
         << (appearances.size() == 1 ? "" : "s") << " on the chart\n";
    cout << "  ------------------------------------------------------\n";

    for (size_t i = 0; i < appearances.size(); i++)
    {
        cout << "   " << format_date(appearances[i].date)
             << "   #" << setw(2) << appearances[i].position;

        /* Mark a gap, which means the song left the chart and came back. */
        if (i > 0)
        {
            long gap = days_between(appearances[i - 1].date,
                                    appearances[i].date);
            if (gap > 7)
                cout << "   <-- re-entry after " << (gap / 7) << " weeks away";
        }

        cout << "\n";
    }
}


/* ==================================================================== */
/*  OPTION 5 -- STUDENT B                                               */
/* ==================================================================== */

/**
 * @brief Shows the full statistics for one song.
 *
 * @details
 * Use ask_song() to get a SongKey, call songs.get_stats(), and pass the
 * result to print_stats(), which is provided.
 *
 * Short -- most of the work is inside get_stats() itself.
 *
 * Handle the user cancelling, and handle get_stats() returning false.
 */
static void show_song_stats(const SongIndex& songs)
{
    SongKey key;
    SongStats stats; 
    if(ask_song(songs,key))
        if(songs.get_stats(key,stats))
            print_stats(stats);
        else
            cout<<"  Unable to get stats, could not find song...\n";
    else{
        cout<<"  Cancelling operation...\n";
        return;
    }   

}


/* ==================================================================== */
/*  OPTION 6 -- STUDENT B                                               */
/* ==================================================================== */

/**
 * @brief Lists every song an artist appears on.
 *
 * @details
 * Ask for an artist name with ask_line(), then call
 * songs.songs_by_artist(name).
 *
 * For each song, get_stats() gives you the peak and the week count, which
 * makes the listing far more informative than titles alone.
 *
 * Two things to handle:
 *
 *   - The name must match exactly, so a typo returns nothing. When
 *     has_artist() is false, consider scanning all_artists() for a
 *     case-insensitive match and suggesting it. That scan is O(n), which is
 *     acceptable for an error path but would not be for a normal lookup --
 *     and that distinction is worth understanding.
 *
 *   - Collaborations. Because add_entry() indexes each artist separately,
 *     asking for "Bad Bunny" also returns songs credited to
 *     "Bad Bunny & Jhay Cortez". Display the full credit so the user can see
 *     which songs were collaborations.
 */
static void show_songs_by_artist(const SongIndex& songs)
{
    string artist;
    artist = ask_line("  Enter the artist's name: ");
    if(artist.empty())
    {
        cout<<"  Operation cancelled...\n";
        return;
    }
    if(songs.has_artist(artist))
    {
        vector<SongKey> artistSongs = songs.songs_by_artist(artist);
        cout<<artist<<" has "<<(int)artistSongs.size()<< (artistSongs.size() == 1 ? " song" : " songs") <<"\n";
        for(const auto& song  : artistSongs)
        {
            cout<<"  "<<fit(song.title,34)<< "  " << song.artist << '\n'; 
        }
    }   
    
    else
    {
        cout<<"  Artist was not found...\n";
        return;
    }
}



/* ==================================================================== */
/*  OPTION 7 -- STUDENT B                                               */
/* ==================================================================== */

/**
 * @brief Lists the artists who share a credit with a given artist.
 *
 * @details
 * Ask for a name, then call songs.collaborators_of(name).
 *
 * Showing how many songs each pairing produced makes this much more
 * interesting than a bare list. You can get that by walking the artist's
 * songs and counting which credits contain each collaborator.
 *
 * Report plainly when an artist has no collaborations -- that is a real
 * answer, not an error.
 */
static void show_collaborators(const SongIndex& songs)
{
    string artist = ask_line("  Enter the artist whose collaborator you want to see: ");
    if(artist.empty())
    {
        cout<<"  Cancelling operation...\n";
        return;
    }
    else if(!songs.has_artist(artist))
    {
        cout<<"  "<<artist<<" does not exist.\n";
        return; 
    }

    vector<string> collab = songs.collaborators_of(artist);
    if(collab.empty())
    {
        cout<<"  "<<artist<<" has no collaborations.\n";
        return;
    }
    cout<<"  "<< artist << " has "<<collab.size()<<(collab.size() > 1 ? " collaborators" : " collaborator")<<"\n";
    for(const auto &i : collab )
        cout<<"  " << i << '\n';
}


/* ==================================================================== */
/*  Helpers -- STUDENT A                                                */
/* ==================================================================== */

/** @brief Orders songs by chart weeks, best peak, then song key. */
static bool compare_by_weeks_on_chart(const SongStats& a, const SongStats& b)
{
    if (a.weeksOnChart != b.weeksOnChart)
    {
        return a.weeksOnChart > b.weeksOnChart;
    }

    if (a.peakPosition != b.peakPosition)
    {
        return a.peakPosition < b.peakPosition;
    }

    return a.song < b.song;
}


/** @brief Orders songs by weeks at #1, chart weeks, then song key. */
static bool compare_by_weeks_at_number_one(const SongStats& a, const SongStats& b)
{
    if (a.weeksAtNumberOne != b.weeksAtNumberOne)
    {
        return a.weeksAtNumberOne > b.weeksAtNumberOne;
    }

    if (a.weeksOnChart != b.weeksOnChart)
    {
        return a.weeksOnChart > b.weeksOnChart;
    }

    return a.song < b.song;
}


/** @brief Sorts songs by the selected measure and prints the requested top results. */
static void show_ranking(const SongIndex& songs, bool byNumberOnes)
{
    int topN = ask_count("  How many songs to show? ", DEFAULT_TOP_N);
    vector<SongKey> keys = songs.all_songs();
    vector<SongStats> ranking;

    for (const SongKey& key : keys)
    {
        SongStats stats;
        if (songs.get_stats(key, stats))
        {
            if (byNumberOnes && stats.weeksAtNumberOne == 0)
            {
                continue;
            }

            ranking.push_back(stats);
        }
    }

    if (ranking.empty())
    {
        if (byNumberOnes)
        {
            cout << "  No songs have reached #1.\n";
        }
        else
        {
            cout << "  No songs to rank.\n";
        }
        return;
    }

    if (byNumberOnes)
    {
        sort(ranking.begin(), ranking.end(), compare_by_weeks_at_number_one);
    }
    else
    {
        sort(ranking.begin(), ranking.end(), compare_by_weeks_on_chart);
    }

    if (byNumberOnes)
    {
        cout << "\n  MOST WEEKS AT #1\n";
    }
    else
    {
        cout << "\n  LONGEST RUNNING SONGS\n";
    }
    cout << "  ------------------------------------------------------\n";

    int numberToShow = topN;
    if (numberToShow > (int)ranking.size())
    {
        numberToShow = (int)ranking.size();
    }

    for (int i = 0; i < numberToShow; i++)
    {
        cout << "  " << setw(3) << (i + 1) << ". " << fit(ranking[i].song.title, 32) << "  " << fit(ranking[i].song.artist, 26) << "  ";

        if (byNumberOnes)
        {
            cout << ranking[i].weeksAtNumberOne << " weeks at #1";
        }
        else
        {
            cout << ranking[i].weeksOnChart << " weeks";
        }

        cout << "  (peak #" << ranking[i].peakPosition << ")\n";
    }
}


/* ==================================================================== */
/*  OPTION 8 -- STUDENT A                                               */
/* ==================================================================== */

/**
 * @brief Ranks songs by total weeks on the chart.
 */
static void show_longest_running(const SongIndex& songs)
{
    show_ranking(songs, false);
}


/* ==================================================================== */
/*  OPTION 9 -- STUDENT A                                               */
/* ==================================================================== */

/**
 * @brief Ranks songs by weeks spent at number one.
 */
static void show_most_weeks_at_one(const SongIndex& songs)
{
    show_ranking(songs, true);
}


/** @brief Orders genres by entry count descending, then name alphabetically. */
static bool compare_genre_count(const pair<string, int>& a, const pair<string, int>& b)
{
    if (a.second != b.second)
        return a.second > b.second;
    return a.first < b.first;
}


/**
 * Compare two songStats to check wich one spent more time at the top
 */
static bool isBiggerHit( const SongStats& a, const SongStats&b)
{
    if(a.peakPosition != b.peakPosition)
        return a.peakPosition < b.peakPosition;
    else if(a.weeksAtPeak != b.weeksAtPeak)
        return a.weeksAtPeak > b.weeksAtPeak;
    
    return a.weeksOnChart > b.weeksOnChart;
}
static void print_biggest_hits(const map<string, set<SongKey> >& genreSongs,
                               const SongIndex& songs)
{
    cout << "\n  BIGGEST HIT IN EACH GENRE\n";
    cout << "  (statistics are LIFETIME, not limited to this range)\n";
    cout << "  --------------------------------------------------------\n";

    for (const auto& genre : genreSongs)
    {
        SongStats best;          
        bool found = false;      

        //goes throughout each song of a specific genre
        for (const auto& song : genre.second)
        {
            SongStats current;
            if (!songs.get_stats(song, current))
                continue;

            if (!found || isBiggerHit(current, best))
            {
                best = current;
                found = true;
            }
        }
        //Print the top song
        if (found)
        {
            cout << "\n  " << genre.first << "\n";
            cout << "    " << fit(best.song.title, 30) << "  " << best.song.artist << "\n";
            cout << "    peak #" << best.peakPosition << ", "
                 << best.weeksAtPeak << " weeks there, "
                 << best.weeksOnChart << " weeks on chart\n";
        }
    }
}


/* ==================================================================== */
/*  OPTION 10 -- BOTH OF YOU                                            */
/* ==================================================================== */

/**
 * @brief Reports how chart presence divides by genre over a date range,
 *        and names the biggest hit in each genre.
 *
 * @details
 * THE ONLY QUERY THAT NEEDS BOTH HALVES OF THE PROJECT, and it is worth
 * understanding exactly why.
 *
 *   The DATE RANGE can only come from the timeline. An unordered_map has no
 *   concept of "between", so there is no way to ask it for a span of weeks.
 *
 *   The GENRE TALLY also comes from the timeline, because every ChartEntry
 *   carries its own genre. This half needs nothing else.
 *
 *   The PEAK AND WEEK COUNTS can only come from the song index. A single
 *   ChartEntry knows the position a song held on ONE week. It has no idea
 *   whether that was the song's best week or its worst. Only get_stats(),
 *   which sees all of a song's appearances at once, can answer that.
 *
 * So the two halves answer genuinely different questions here. Say this in
 * your own words in your COMPARISON document -- it is the clearest single
 * illustration of why the project has two indexes.
 *
 * @section shape The shape of the implementation
 *
 *   1. Ask for two dates with ask_date(). Handle cancellation.
 *
 *   2. timeline.weeks_in_range(from, to) gives you the matching weeks.
 *      Report plainly if the range holds no charts.
 *
 *   3. Walk those weeks with timeline.get_week(). For each entry, do two
 *      things:
 *        - add one to that genre's running count
 *        - remember that the song appeared, grouped by genre
 *
 *      The songs need DEDUPLICATING. A song with twenty chart weeks inside
 *      the range turns up twenty times, and you want it once. A
 *      std::set<SongKey> per genre handles that for free -- operator< for
 *      SongKey is provided in ChartTypes.h precisely so that this works.
 *
 *      For the containers themselves, a std::map<string,int> for the counts
 *      and a std::map<string, set<SongKey> > for the songs will do. Note
 *      that with about nine distinct genres, map versus unordered_map makes
 *      no measurable difference -- the map just happens to hand you the
 *      genres alphabetically. Pick one, and say in your writeup why the
 *      choice does not matter at this scale. Knowing when NOT to care about
 *      a data structure is as much a part of the skill as knowing when to.
 *
 *   4. FIRST SECTION: print the genre counts, sorted by count descending,
 *      with percentages of the total entries in the range. A bar of '#'
 *      characters scaled to the percentage makes the shift between eras
 *      obvious at a glance; roughly one '#' per two percent works well.
 *
 *   5. SECOND SECTION: for each genre, call songs.get_stats() on every song
 *      you collected and pick the best one. Print the winner's title,
 *      artist, peak, weeks at peak, and total weeks.
 *
 * @section best What counts as "the biggest hit"
 *
 * This is YOUR decision to make and to defend. A reasonable rule:
 *
 *      lowest peak position wins
 *      ties broken by more weeks spent at that peak
 *      still tied, broken by more total weeks on chart
 *
 * @warning Remember that peakPosition is INVERTED -- a LOWER number is
 *          better. #1 beats #12. Initialize your running best to something
 *          worse than any real position, never to zero, or nothing will ever
 *          beat it.
 *
 * Whatever rule you choose, state it in your README. There is no single
 * right answer, and "most weeks on chart" would be just as defensible a
 * definition of "biggest" as "highest peak".
 *
 * @section caveat An honest limitation you must label
 *
 * get_stats() reports a song's statistics over its ENTIRE chart history,
 * not just the span the user asked about.
 *
 * For almost every song that makes no difference, because its single chart
 * run falls entirely inside one range. But the dataset deliberately contains
 * catalog songs that re-enter years later -- the Héctor Lavoe and Frankie
 * Ruiz material, "Suavemente", "El Wanabí". For those, a query about
 * 2000-2004 will report a peak and a week count that include appearances
 * from 2015.
 *
 * You are NOT required to fix this. You ARE required to label it, so that
 * the output does not quietly mislead. Print a line such as
 *
 *      (statistics are LIFETIME, not limited to this range)
 *
 * under the second section's heading.
 *
 * Noticing that a statistic does not quite answer the question being asked
 * is a genuinely valuable habit, and labelling it honestly is what separates
 * a trustworthy report from a misleading one.
 *
 * If you want the harder version as an extension: filter each song's
 * appearances to the requested range before computing the peak, and compute
 * the statistics yourself rather than calling get_stats(). Mention it in
 * your README if you do.
 *
 * @section ranges Ranges worth trying
 *
 * The dataset was built so that this query tells a story. Compare
 * 2000-01-01 to 2004-12-31 against 2020-01-01 to 2025-12-27 and watch salsa
 * and merengue give way to trap and reggaetón. Put both outputs in your
 * COMPARISON document -- it is the most interesting thing the data has to
 * say.
 *
 * @section output Roughly what it should look like
 *
 * @verbatim
 *   GENRE BREAKDOWN, 2000-01-01 to 2004-12-25
 *   261 weeks, 5220 chart entries
 *   ========================================================
 *
 *   SHARE OF THE CHART
 *   --------------------------------------------------------
 *     Salsa              1559   29.9%  ##############
 *     Pop Latino         1104   21.1%  ##########
 *     Merengue            714   13.7%  ######
 *     ...
 *
 *   BIGGEST HIT IN EACH GENRE
 *   (statistics are LIFETIME, not limited to this range)
 *   --------------------------------------------------------
 *     Salsa
 *       Que Alguien Me Diga           Gilberto Santa Rosa
 *       peak #1, 7 weeks there, 24 weeks on chart
 *
 *     Pop Latino
 *       Torero                        Chayanne
 *       peak #1, 5 weeks there, 21 weeks on chart
 *     ...
 * @endverbatim
 *
 * Use fit() from StringUtils.h for any text column rather than setw(), so
 * that accented names stay aligned.
 *
 * @param timeline The date index, for the range and the genre tally.
 * @param songs    The song index, for the per-song statistics.
 */
static void show_genre_breakdown(const ChartTimeline& timeline, const SongIndex& songs)
{
    Date from, to;
    if (!ask_date_range(from, to)) return;

    vector<Date> weeks = timeline.weeks_in_range(from, to);
    if (weeks.empty())
    {
        cout << "  No chart weeks between " << format_date(from)
             << " and " << format_date(to) << ".\n";
        return;
    }

    map<string, int> genreCount;
    map<string, set<SongKey> > genreSongs;
    int totalEntries = 0;

    for (const Date& week : weeks)
    {
        WeeklyChart chart = timeline.get_week(week);
        for (const ChartEntry& entry : chart)
        {
            genreCount[entry.genre]++;
            genreSongs[entry.genre].insert(entry.key());
            totalEntries++;
        }
    }

    vector<pair<string, int> > ranked(genreCount.begin(), genreCount.end());
    sort(ranked.begin(), ranked.end(), compare_genre_count);

    cout << "\n  GENRE BREAKDOWN, " << format_date(from)
         << " to " << format_date(to) << "\n";
    cout << "  " << weeks.size() << " weeks, " << totalEntries
         << " chart entries\n";
    cout << "  ========================================================\n";
    cout << "\n  SHARE OF THE CHART\n";
    cout << "  --------------------------------------------------------\n";

    for (const auto& genre : ranked)
    {
        double percentage = 100.0 * genre.second / totalEntries;
        int barLength = static_cast<int>(percentage / 2);
        string bar(barLength, '#');

        cout << "    " << fit(genre.first, 18)
             << setw(6) << genre.second
             << " " << fixed << setprecision(1) << setw(6) << percentage
             << "%  " << bar << "\n";
    }

    print_biggest_hits(genreSongs, songs);
}


/* ==================================================================== */
/*  Startup -- provided                                                 */
/* ==================================================================== */

/**
 * @brief  Loads the data file into both indexes.
 *
 * @details
 * PROVIDED. Note that the entries are parsed ONCE into a plain vector and
 * then handed to each index in turn. Neither index knows the other exists.
 *
 * The timing is reported separately for each, which is itself a small
 * measurement worth looking at: building a balanced tree and building a hash
 * table from the same 27,000 records do not cost the same.
 *
 * @return true if the data loaded.
 */
static bool load_everything(ChartTimeline& timeline, SongIndex& songs)
{
    vector<ChartEntry> entries;
    LoadReport report;

    cout << "\n";

    if (!load_chart_file(DATA_FILE, entries, report))
    {
        print_load_report(report);
        return false;
    }

    print_load_report(report);

    Timer timer;

    timer.start();
    for (size_t i = 0; i < entries.size(); i++)
        timeline.add_entry(entries[i]);
    double timelineSeconds = timer.stop();

    timer.start();
    for (size_t i = 0; i < entries.size(); i++)
        songs.add_entry(entries[i]);
    double songSeconds = timer.stop();

    cout << "\n  Index build times\n";
    cout << "    ChartTimeline (std::map)       : "
         << timelineSeconds << " s\n";
    cout << "    SongIndex     (unordered_map)  : "
         << songSeconds << " s\n";

    /* ---- the integration check ----
       Both halves stored the same records, so these two numbers must
       agree. If they do not, one of the add_entry() methods is dropping or
       duplicating entries. This is the cheapest test in the project and it
       has caught more bugs than any other.

       A screenshot of this block, with all three numbers agreeing, is your
       day-6 milestone submission. */
    cout << "\n  Integration check\n";
    cout << "    entries parsed                 : "
         << report.entriesLoaded << "\n";
    cout << "    ChartTimeline::entry_count()   : "
         << timeline.entry_count() << "\n";
    cout << "    SongIndex::entry_count()       : "
         << songs.entry_count() << "\n";

    if (timeline.entry_count() == report.entriesLoaded
        && songs.entry_count() == report.entriesLoaded)
    {
        cout << "    -> all three agree.\n";
    }
    else
    {
        cout << "    -> MISMATCH. At least one index is losing or\n";
        cout << "       duplicating entries. Fix this before going further;\n";
        cout << "       every query below will be wrong until you do.\n";
    }

    return true;
}


/* ==================================================================== */
/*  main -- provided                                                    */
/* ==================================================================== */

int main()
{
    cout << "\n";
    cout << "========================================================\n";
    cout << "        CARTELERA MUSICAL DE PUERTO RICO\n";
    cout << "             chart explorer\n";
    cout << "\n";
    cout << "  Artists and song titles are real.\n";
    cout << "  Chart positions and dates are SIMULATED.\n";
    cout << "========================================================\n";

    ChartTimeline timeline;
    SongIndex songs;

    if (!load_everything(timeline, songs))
    {
        cout << "\nCannot continue without " << DATA_FILE << ".\n\n";
        return 1;
    }

    bool running = true;

    while (running)
    {
        print_menu(timeline, songs);

        int choice = read_menu_choice();
        cout << "\n";

        switch (choice)
        {
            case 1:  show_one_week(timeline);               break;
            case 2:  show_weeks_in_range(timeline);         break;
            case 3:  show_number_ones(timeline);            break;

            case 4:  show_song_history(songs);              break;
            case 5:  show_song_stats(songs);                break;
            case 6:  show_songs_by_artist(songs);           break;
            case 7:  show_collaborators(songs);             break;

            case 8:  show_longest_running(songs);           break;
            case 9:  show_most_weeks_at_one(songs);         break;
            case 10: show_genre_breakdown(timeline, songs); break;

            case 11: run_benchmark(timeline, songs);        break;

            case 0:
                cout << "  Hasta luego.\n";
                running = false;
                break;

            default:
                cout << "  !! Unknown option.\n";
                break;
        }

        cout << "\n";
    }

    return 0;
}
