/**
 * @file    Benchmark.cpp
 * @brief   Implementation of the container comparison. Provided complete.
 *
 * @details
 * PROVIDED FOR YOU. Read it -- BENCHMARK_ANALYSIS asks questions about this
 * code, not just about its output.
 *
 * @author  Juan O. Lopez
 */

#include <iostream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <map>
#include <unordered_map>

#include "Benchmark.h"
#include "ChartTypes.h"
#include "ChartLoader.h"       // for Timer
#include "StringUtils.h"       // for fit()

using namespace std;


/* ==================================================================== */
/*  Iteration counts                                                    */
/* ==================================================================== */

/*
 * A single operation in either container is far too fast to measure -- the
 * clock's resolution is coarser than the work being timed. So everything
 * here runs in a loop and divides afterwards.
 *
 * An exact lookup is cheap, so it gets 100,000 repetitions. A range query
 * builds an entire result vector, so it gets fewer.
 *
 * If any measurement reports 0.000000 on your machine, raise these.
 */
static const int EXACT_LOOKUP_REPS = 100000;
static const int PREFIX_QUERY_REPS = 10000;
static const int RANGE_QUERY_REPS  = 10000;
static const int WIDE_RANGE_REPS   = 1000;


/* ==================================================================== */
/*  Local helpers                                                       */
/* ==================================================================== */

/**
 * @brief Reports whether @p text begins with @p prefix.
 *
 * @details
 * CASE-SENSITIVE, deliberately.
 *
 * Measurement 2 finds prefix matches in a std::map by calling lower_bound()
 * and then walking forward while this function keeps returning true. That
 * only works if this test agrees with the container's own ordering.
 * SongKey's operator< compares strings with <, which is case-sensitive, so
 * this must be too.
 *
 * Make this case-insensitive and the walk breaks: lower_bound() would land
 * using one notion of order while the loop stopped using another, and
 * matches would be silently missed. If you wanted case-insensitive prefix
 * search, the fix is to normalize the keys going INTO the container, not to
 * change the test here.
 */
static bool starts_with(const string& text, const string& prefix)
{
    if (prefix.size() > text.size())
        return false;

    return text.compare(0, prefix.size(), prefix) == 0;
}


/** @brief Formats a ratio, guarding against a zero denominator. */
static string ratio_text(double slower, double faster)
{
    ostringstream out;

    if (faster <= 0.0)
    {
        out << "   n/a";
        return out.str();
    }

    out << fixed << setprecision(1) << setw(6) << (slower / faster) << "x";
    return out.str();
}


/* ==================================================================== */
/*  MEASUREMENT 1 -- exact lookup                                       */
/* ==================================================================== */

/**
 * @brief Two containers, one algorithm.
 *
 * @details
 * A head-to-head comparison of exact lookup, made fair by putting THE SAME
 * KEYS in both containers. Same count, same key type, same value type, same
 * access pattern. The only variable is the container.
 *
 * That is possible because SongKey satisfies both sets of requirements at
 * once -- operator< for the tree, std::hash for the table. Look at
 * ChartTypes.h again and notice that a single type can provide both.
 *
 * THE CHECKSUM DOES TWO JOBS. It stops the compiler from deleting the loop
 * (a loop whose result is never used can legally be optimized away
 * entirely), and because both containers hold the same key-to-value
 * mapping, the two checksums MUST come out identical. A mismatch would mean
 * the containers disagree about their own contents.
 */
static void bench_exact_lookup(const map<SongKey, int>& tree,
                               const unordered_map<SongKey, int>& hash,
                               const vector<SongKey>& keys)
{
    cout << "\n";
    cout << "  MEASUREMENT 1 -- EXACT LOOKUP\n";
    cout << "  Two containers, one algorithm.\n";
    cout << "  Varies: the container.   Fixed: the keys, the operation.\n";
    cout << "  ------------------------------------------------------------\n";

    Timer timer;
    long long treeSum = 0;
    long long hashSum = 0;

    /* ---- the tree ---- */
    timer.start();
    for (int rep = 0; rep < EXACT_LOOKUP_REPS; rep++)
    {
        const SongKey& k = keys[rep % keys.size()];
        map<SongKey, int>::const_iterator it = tree.find(k);
        if (it != tree.end())
            treeSum += it->second;
    }
    double treeSeconds = timer.stop();

    /* ---- the hash table ---- */
    timer.start();
    for (int rep = 0; rep < EXACT_LOOKUP_REPS; rep++)
    {
        const SongKey& k = keys[rep % keys.size()];
        unordered_map<SongKey, int>::const_iterator it = hash.find(k);
        if (it != hash.end())
            hashSum += it->second;
    }
    double hashSeconds = timer.stop();

    double treeNanos = (treeSeconds / EXACT_LOOKUP_REPS) * 1e9;
    double hashNanos = (hashSeconds / EXACT_LOOKUP_REPS) * 1e9;

    double slowest = (treeSeconds > hashSeconds) ? treeSeconds : hashSeconds;
    double fastest = (treeSeconds < hashSeconds) ? treeSeconds : hashSeconds;

    cout << "    container                  total (s)   per lookup (ns)\n";
    cout << "    std::map  (balanced BST)  " << fixed << setprecision(6)
         << setw(10) << treeSeconds << "   "
         << setprecision(1) << setw(14) << treeNanos << "\n";
    cout << "    std::unordered_map (hash) " << setprecision(6)
         << setw(10) << hashSeconds << "   "
         << setprecision(1) << setw(14) << hashNanos << "\n";
    cout << "  ------------------------------------------------------------\n";
    cout << "    " << EXACT_LOOKUP_REPS << " lookups each, over "
         << keys.size() << " distinct keys.\n";
    cout << "    Faster container wins by " << ratio_text(slowest, fastest)
         << "\n";
    cout << "    Checksums: tree " << treeSum
         << ", hash " << hashSum;

    if (treeSum == hashSum)
        cout << "   (match, as they must)\n";
    else
        cout << "   !! MISMATCH -- the containers disagree\n";
}


/* ==================================================================== */
/*  MEASUREMENT 2 -- prefix query                                       */
/* ==================================================================== */

/**
 * @brief Two containers, one algorithm. The tree should win this one.
 *
 * @details
 * "Autocomplete": every song whose title begins with a given prefix. This is
 * what happens when you type into a search box.
 *
 * SAME TWO CONTAINERS AS MEASUREMENT 1, unchanged, same keys, same program
 * run. The only thing that differs is the question being asked -- a RANGE
 * instead of an exact match.
 *
 * THE TREE walks straight to the answer:
 *
 *     one lower_bound() call, then k steps forward.    O(log n + k)
 *
 * THE HASH TABLE has no choice but to examine every key:
 *
 *     n comparisons, then a sort.                      O(n + k log k)
 *
 * It cannot do better. Hashing scatters keys on purpose, so there is no
 * sense in which one key sits "next to" another, and nothing to walk
 * between. This is not a slow implementation of a range query; it is a full
 * scan wearing a range query's clothing.
 *
 * WHY THE HASH VERSION SORTS AND THE TREE VERSION DOES NOT. The tree
 * produces sorted output for free, because sorted order is how it stores
 * keys. The hash table produces them in whatever order its buckets happened
 * to fall. For the comparison to be fair both must deliver the same thing,
 * so the hash version pays for the ordering the tree gave away.
 *
 * NOTE THE LAST ROW OF THE TABLE. A prefix matching nothing at all is the
 * sharpest result here: the tree does essentially no work, while the hash
 * table still examines every key to discover there is nothing to find.
 */
static void bench_prefix_query(const map<SongKey, int>& tree,
                               const unordered_map<SongKey, int>& hash)
{
    cout << "\n";
    cout << "  MEASUREMENT 2 -- PREFIX QUERY (\"autocomplete\")\n";
    cout << "  Two containers, one algorithm.\n";
    cout << "  Varies: the container.   Fixed: the keys, the question.\n";
    cout << "  ----------------------------------------------------------------\n";
    cout << "    prefix   found     tree (s)     hash (s)     ratio   agree?\n";

    /* A spread of selectivities, from "matches a lot" to "matches nothing". */
    const char* prefixes[] = { "A", "Des", "Mi", "Q", "Zz" };
    const int prefixCount = 5;

    Timer timer;

    for (int p = 0; p < prefixCount; p++)
    {
        string prefix = prefixes[p];

        vector<SongKey> treeResult;
        vector<SongKey> hashResult;

        /* ---- the tree: jump to the first candidate, then walk ---- */
        timer.start();
        for (int rep = 0; rep < PREFIX_QUERY_REPS; rep++)
        {
            treeResult.clear();

            /* An empty artist is the smallest possible one, so this lands at
               or before the first key whose title starts with the prefix. */
            map<SongKey, int>::const_iterator it =
                tree.lower_bound(SongKey(prefix, ""));

            while (it != tree.end() && starts_with(it->first.title, prefix))
            {
                treeResult.push_back(it->first);
                ++it;
            }
        }
        double treeSeconds = timer.stop();

        /* ---- the hash table: examine everything, then sort ---- */
        timer.start();
        for (int rep = 0; rep < PREFIX_QUERY_REPS; rep++)
        {
            hashResult.clear();

            unordered_map<SongKey, int>::const_iterator it = hash.begin();
            for (; it != hash.end(); ++it)
            {
                if (starts_with(it->first.title, prefix))
                    hashResult.push_back(it->first);
            }

            /* The tree's output arrived sorted. This one did not. */
            sort(hashResult.begin(), hashResult.end());
        }
        double hashSeconds = timer.stop();

        bool agree = (treeResult == hashResult);

        cout << "    " << setw(6) << left << prefix << right
             << "   " << setw(5) << treeResult.size()
             << "   " << fixed << setprecision(6) << setw(10) << treeSeconds
             << "   " << setw(10) << hashSeconds
             << "   " << ratio_text(hashSeconds, treeSeconds)
             << "   " << (agree ? "yes" : "NO !!")
             << "\n";
    }

    cout << "  ----------------------------------------------------------------\n";
    cout << "    " << PREFIX_QUERY_REPS << " repetitions per row.\n";
    cout << "    The tree's cost tracks the number of matches.\n";
    cout << "    The hash table's cost does not -- it is the same every time.\n";
}


/* ==================================================================== */
/*  MEASUREMENT 3 -- range query                                        */
/* ==================================================================== */

/**
 * @brief One container, two algorithms.
 *
 * @details
 * The other two measurements vary the container. This one holds the
 * container FIXED -- both algorithms run against the very same std::map --
 * and varies only whether the code exploits the fact that its keys are
 * sorted.
 *
 * So this is not about choosing a container. It is about whether you
 * actually USE the one you chose. A program that stores its data in a
 * std::map and then answers every range query with a full scan has paid for
 * ordering and thrown it away.
 *
 * WHY all_weeks() IS FETCHED OUTSIDE THE TIMING LOOP. The scan needs a list
 * of keys to walk. Fetching it once, before the timer starts, means the
 * measurement captures the FILTERING cost alone.
 *
 * Be aware that this flatters the scan. A real unordered_map would have to
 * enumerate its keys on every single call, because they are not stored in
 * any order you could reuse. So the gap measured below is a LOWER BOUND on
 * the true advantage of the ordered container -- the honest version of this
 * comparison would be worse for the scan, not better.
 *
 * READ THE TABLE DOWN THE PAGE. The scan's time barely moves: it examines
 * all 1,357 weeks whether the answer is one week or all of them. The smart
 * query's time grows with the size of the answer. That is O(n) against
 * O(log n + k), visible as a shape rather than a single number.
 *
 * AND LOOK AT THE LAST ROW. At the entire span the advantage disappears.
 * That is not a bug -- if you ask for every week there is no shortcut, and
 * both methods must touch all 1,357 entries. lower_bound() saves you the
 * weeks you do NOT want, so when you want all of them, it saves nothing.
 */
static void bench_range_query(const ChartTimeline& timeline)
{
    cout << "\n";
    cout << "  MEASUREMENT 3 -- RANGE QUERY\n";
    cout << "  One container, two algorithms.\n";
    cout << "  Varies: the algorithm.   Fixed: the container, the data.\n";
    cout << "  --------------------------------------------------------------------\n";

    /* Fetched ONCE, outside every timer. See the note above. */
    vector<Date> allWeeks = timeline.all_weeks();

    if (allWeeks.size() < 300)
    {
        cout << "    Not enough weeks to measure (" << allWeeks.size() << ").\n";
        cout << "    Is ChartTimeline::all_weeks() implemented?\n";
        return;
    }

    /* Five ranges of increasing width, all starting from the same week. */
    size_t base = allWeeks.size() / 3;

    struct RangeCase
    {
        const char* label;
        Date from;
        Date to;
        int  reps;
    };

    RangeCase cases[5];

    cases[0].label = "one week";
    cases[0].from = allWeeks[base];
    cases[0].to   = allWeeks[base];
    cases[0].reps = RANGE_QUERY_REPS;

    cases[1].label = "one month";
    cases[1].from = allWeeks[base];
    cases[1].to   = allWeeks[base + 4];
    cases[1].reps = RANGE_QUERY_REPS;

    cases[2].label = "one year";
    cases[2].from = allWeeks[base];
    cases[2].to   = allWeeks[base + 51];
    cases[2].reps = RANGE_QUERY_REPS;

    cases[3].label = "five years";
    cases[3].from = allWeeks[base];
    cases[3].to   = allWeeks[base + 260];
    cases[3].reps = RANGE_QUERY_REPS;

    cases[4].label = "entire span";
    cases[4].from = allWeeks.front();
    cases[4].to   = allWeeks.back();
    cases[4].reps = WIDE_RANGE_REPS;

    cout << "    range          weeks   lower_bound (s)   full scan (s)"
         << "     ratio   agree?\n";

    Timer timer;

    for (int c = 0; c < 5; c++)
    {
        const Date& from = cases[c].from;
        const Date& to   = cases[c].to;
        int reps = cases[c].reps;

        vector<Date> smartResult;
        vector<Date> scanResult;

        /* ---- the ordered query ---- */
        timer.start();
        for (int rep = 0; rep < reps; rep++)
            smartResult = timeline.weeks_in_range(from, to);
        double smartSeconds = timer.stop();

        /* ---- the full scan ---- */
        timer.start();
        for (int rep = 0; rep < reps; rep++)
        {
            scanResult.clear();
            for (size_t i = 0; i < allWeeks.size(); i++)
            {
                if (allWeeks[i] >= from && allWeeks[i] <= to)
                    scanResult.push_back(allWeeks[i]);
            }
        }
        double scanSeconds = timer.stop();

        /* A free correctness check. Both algorithms answer the same
           question, so they must return identical vectors -- same dates,
           same order, same count. If this says NO, weeks_in_range() is
           wrong, and the inclusive/exclusive boundary is the first thing to
           suspect. */
        bool agree = (smartResult == scanResult);

        cout << "    " << setw(13) << left << cases[c].label << right
             << "  " << setw(5) << smartResult.size()
             << "   " << fixed << setprecision(6) << setw(15) << smartSeconds
             << "   " << setw(13) << scanSeconds
             << "   " << ratio_text(scanSeconds, smartSeconds)
             << "   " << (agree ? "yes" : "NO !!")
             << "\n";

        if (!agree)
        {
            cout << "        !! weeks_in_range returned "
                 << smartResult.size() << " weeks, the scan found "
                 << scanResult.size() << "\n";
        }
    }

    cout << "  --------------------------------------------------------------------\n";
    cout << "    " << RANGE_QUERY_REPS << " repetitions per row ("
         << WIDE_RANGE_REPS << " for the entire span).\n";
    cout << "    Note what happens to the ratio as the range widens.\n";
}


/* ==================================================================== */
/*  The closing demonstration                                           */
/* ==================================================================== */

/**
 * @brief The point of the project, in one comparison.
 *
 * @details
 * Both containers hold the same keys. One can answer this question. The
 * other cannot answer it at all -- it can only simulate an answer by
 * examining everything.
 */
static void bench_demonstration(const map<SongKey, int>& tree,
                                const unordered_map<SongKey, int>& hash)
{
    const string prefix = "G";

    /* The tree: locate, then walk. */
    int steps = 0;
    vector<SongKey> found;

    map<SongKey, int>::const_iterator it = tree.lower_bound(SongKey(prefix, ""));
    while (it != tree.end() && starts_with(it->first.title, prefix))
    {
        found.push_back(it->first);
        ++it;
        steps++;
    }

    cout << "\n";
    cout << "  ================================================================\n";
    cout << "  Both containers hold the same " << tree.size() << " keys.\n";
    cout << "  Ask each for every song whose title starts with \""
         << prefix << "\".\n";
    cout << "\n";
    cout << "    std::map            ->  1 lower_bound, then "
         << steps << " steps\n";
    cout << "    std::unordered_map  ->  " << hash.size()
         << " comparisons, then a sort\n";
    cout << "\n";
    cout << "  The tree answers the question.\n";
    cout << "  The hash table simulates an answer by examining everything.\n";
    cout << "  ================================================================\n";

    if (!found.empty())
    {
        cout << "\n  For the record, it found:\n";
        for (size_t i = 0; i < found.size() && i < 10; i++)
            cout << "    " << fit(found[i].title, 32) << "  "
                 << found[i].artist << "\n";
        if (found.size() > 10)
            cout << "    ... and " << (found.size() - 10) << " more\n";
    }
}


/* ==================================================================== */
/*  Entry point                                                         */
/* ==================================================================== */

void run_benchmark(const ChartTimeline& timeline, const SongIndex& songs)
{
    cout << "  ================================================================\n";
    cout << "   BENCHMARK  --  std::map versus std::unordered_map\n";
    cout << "  ================================================================\n";

    /* ---- build two containers holding exactly the same keys ---- */

    vector<SongKey> keys = songs.all_songs();

    if (keys.size() < 50)
    {
        cout << "\n  Only " << keys.size() << " songs available.\n";
        cout << "  Measurements 1 and 2 need the song index working.\n";
        cout << "  Is SongIndex::all_songs() implemented?\n\n";
    }
    else
    {
        /* Sorting is not required for the benchmark, but it makes the key
           order deterministic between runs, so repeated runs are
           comparable. */
        sort(keys.begin(), keys.end());

        map<SongKey, int>           tree;
        unordered_map<SongKey, int> hash;

        for (size_t i = 0; i < keys.size(); i++)
        {
            tree[keys[i]] = (int)i;
            hash[keys[i]] = (int)i;
        }

        cout << "\n  Built two containers, " << tree.size()
             << " identical keys in each.\n";
        cout << "  SongKey provides operator< for the tree AND std::hash for\n";
        cout << "  the table, so the same key type works in both.\n";

        bench_exact_lookup(tree, hash, keys);
        bench_prefix_query(tree, hash);
        bench_demonstration(tree, hash);
    }

    bench_range_query(timeline);

    cout << "\n";
    cout << "  Record these numbers. BENCHMARK_ANALYSIS asks you to explain\n";
    cout << "  them, and several of its questions are about the CODE rather\n";
    cout << "  than the output.\n";
}
