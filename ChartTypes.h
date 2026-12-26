/**
 * @file    ChartTypes.h
 * @brief   Shared data types for the Cartelera Musical chart explorer.
 *
 * @details
 * This file is the contract between the two halves of the project. Both
 * ChartTimeline and SongIndex store the same ChartEntry records; they differ
 * entirely in HOW those records are organized, and therefore in what
 * questions they can answer quickly.
 *
 * @section containers Why two containers, and what each one demands
 *
 * The project uses std::map for one index and std::unordered_map for the
 * other. Those two containers have different requirements of their key
 * types, and that difference is not an implementation detail -- it is the
 * whole reason they behave differently.
 *
 *   std::map is an ORDERED container (a balanced binary search tree). To
 *   place a key it must be able to ask "does this key come before that
 *   one?", so the key type must provide operator<.
 *
 *   std::unordered_map is a HASH TABLE. It does not care about order at all.
 *   It needs to turn a key into a bucket number, so the key type must
 *   provide a hash function, and it needs to tell two keys in the same
 *   bucket apart, so the key type must also provide operator==.
 *
 * Notice what each one CANNOT do as a result. A hash table has no notion of
 * "before", so it cannot give you a range, cannot give you sorted output,
 * and cannot find the nearest key to one you did not store. An ordered tree
 * can do all three, but pays O(log n) per lookup instead of O(1).
 *
 * Date below provides operator< because it is used as a std::map key.
 * SongKey below provides operator== and a std::hash specialization because
 * it is used as a std::unordered_map key. Both are written out for you --
 * read them, because the requirements are the point.
 *
 * @section data The dataset
 *
 * charts.txt holds one line per song per week it appeared on the chart:
 *
 * @verbatim
 *     2004-08-21|1|Gasolina|Daddy Yankee|Reggaeton|2004
 *     date | position | title | artist | genre | releaseYear
 * @endverbatim
 *
 * Roughly 27,000 lines, about 1,350 weeks from 2000 to 2025, 20 positions
 * per week, around 430 distinct songs.
 *
 * @warning The ARTISTS and SONG TITLES are real. The CHART POSITIONS and
 *          DATES are simulated. "Cartelera Musical de Puerto Rico" is a
 *          fictional chart. Do not cite any of this as historical fact.
 *
 * @author Juan O. Lopez
 */

#ifndef CHARTTYPES_H
#define CHARTTYPES_H

#include <string>
#include <vector>
#include <functional>
#include <cstddef>


/* ==================================================================== */
/*  Date                                                                */
/* ==================================================================== */

/**
 * @struct Date
 * @brief  A calendar date, used as the key of the ordered index.
 *
 * @details
 * Chart dates are always Saturdays, one week apart, but nothing here
 * depends on that.
 *
 * This struct exists mainly so that it can be a std::map key. It could have
 * been a plain std::string holding "2004-08-21" -- ISO-format date strings
 * happen to sort correctly as text, so that would have worked. A struct is
 * used instead because it makes the map's requirement visible: the operator<
 * below is not decoration, it is what std::map calls every single time it
 * places or finds a key.
 */
struct Date
{
    int year;   ///< Four-digit year, e.g. 2004.
    int month;  ///< 1 through 12.
    int day;    ///< 1 through 31.

    /** @brief Creates the date 1900-01-01, a placeholder. */
    Date() : year(1900), month(1), day(1) { }

    /**
     * @brief Creates a date from its three parts.
     * @param y Four-digit year.
     * @param m Month, 1 through 12.
     * @param d Day of month.
     */
    Date(int y, int m, int d) : year(y), month(m), day(d) { }
};


/**
 * @brief  Orders two dates chronologically.
 *
 * @details
 * REQUIRED BY std::map. Every insertion and every lookup in a
 * std::map<Date, ...> calls this function, repeatedly, as it walks down the
 * tree deciding whether to go left or right.
 *
 * The comparison is lexicographic on (year, month, day): compare the years,
 * and only if they are equal does the month matter, and only if the months
 * are equal does the day matter. This is the same shape of comparison you
 * would write to sort any multi-field record.
 *
 * @param a The left-hand date.
 * @param b The right-hand date.
 * @return true if @p a falls strictly before @p b.
 */
inline bool operator<(const Date& a, const Date& b)
{
    if (a.year  != b.year)  return a.year  < b.year;
    if (a.month != b.month) return a.month < b.month;
    return a.day < b.day;
}

/** @brief Reports whether two dates are the same day. */
inline bool operator==(const Date& a, const Date& b)
{
    return a.year == b.year && a.month == b.month && a.day == b.day;
}

/** @brief Reports whether two dates differ. */
inline bool operator!=(const Date& a, const Date& b)
{
    return !(a == b);
}

/** @brief Reports whether @p a falls before or on the same day as @p b. */
inline bool operator<=(const Date& a, const Date& b)
{
    return (a < b) || (a == b);
}

/** @brief Reports whether @p a falls strictly after @p b. */
inline bool operator>(const Date& a, const Date& b)
{
    return b < a;
}

/** @brief Reports whether @p a falls on or after @p b. */
inline bool operator>=(const Date& a, const Date& b)
{
    return !(a < b);
}


/**
 * @brief  Formats a date as "YYYY-MM-DD".
 *
 * @param  d The date to format.
 * @return The date as text, with the month and day zero-padded.
 *
 * @note Implemented in ChartLoader.cpp, so that file must be linked.
 *
 * @code
 * format_date(Date(2004, 8, 21));   // returns "2004-08-21"
 * @endcode
 */
std::string format_date(const Date& d);


/**
 * @brief  Parses a date written as "YYYY-MM-DD".
 *
 * @details
 * Accepted:  "2004-08-21", "2020-01-01" @n
 * Rejected:  "2004-8-21", "21/08/2004", "2004-13-01", "abc", "2004-08-32"
 *
 * The month must be 1 through 12 and the day 1 through 31. No calendar
 * validation beyond that -- "2021-02-30" is accepted, which is harmless
 * here because such a date simply will not match any chart week.
 *
 * @param      text     The text to parse.
 * @param[out] outDate  Set to the parsed date if the text is valid, and left
 *                      completely unchanged otherwise.
 *
 * @return true if the text was a valid date.
 *
 * @note Surrounding spaces are NOT allowed. Trim the text first.
 * @note Implemented in ChartLoader.cpp, so that file must be linked.
 *
 * @code
 * Date d;
 * if (parse_date(userText, d))
 *     cout << "Chart for " << format_date(d) << "\n";
 * else
 *     cout << "Use the form YYYY-MM-DD, for example 2020-03-14.\n";
 * @endcode
 */
bool parse_date(const std::string& text, Date& outDate);


/* ==================================================================== */
/*  Date arithmetic                                                     */
/* ==================================================================== */

/**
 * @brief  Converts a calendar date to a day number, counting from
 *         1970-01-01.
 *
 * @details
 * A helper for days_between(). You will not call this directly.
 *
 * Turning a (year, month, day) triple into a single running count is what
 * makes date arithmetic easy: once both dates are plain integers, the number
 * of days between them is a subtraction. Doing it directly on the three
 * fields means handling month lengths, leap years, and century rules at
 * every call site.
 *
 * The formula below is a well-known closed-form algorithm. It handles leap
 * years, including the century and 400-year exceptions, with no loops and no
 * table of month lengths. You are not expected to derive it or to be able to
 * explain the constants -- it is included so that days_between() can be
 * exact rather than approximate.
 *
 * @param y Four-digit year.
 * @param m Month, 1 through 12.
 * @param d Day of month.
 * @return Days since 1970-01-01. Negative for earlier dates.
 */
inline long days_from_civil(int y, int m, int d)
{
    /* Shift the year so that March is the first month. That is the trick
       that makes the leap day fall at the END of the year, where it stops
       complicating everything else. */
    y -= (m <= 2) ? 1 : 0;

    const long era = (y >= 0 ? y : y - 399) / 400;
    const long yoe = y - era * 400;                       // year of era, 0..399
    const long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;

    return era * 146097L + doe - 719468L;
}


/**
 * @brief  Returns the number of days from one date to another.
 *
 * @details
 * Exact, including across month and year boundaries and over leap days.
 *
 * This is what you need for counting separate chart runs. Charts are
 * published every seven days, so two appearances belong to the same run
 * when days_between() returns exactly 7, and to different runs when it
 * returns more.
 *
 * @param from The earlier date.
 * @param to   The later date.
 * @return The count of days. Positive when @p to is later, negative when
 *         earlier, zero when they are the same day.
 *
 * @code
 * days_between(Date(2004, 2, 28), Date(2004, 3, 6));   // 7, across a leap February
 * days_between(Date(2019,12,28), Date(2020, 1, 4));    // 7, across a year boundary
 * days_between(Date(2020, 3,14), Date(2020, 3,14));    // 0
 * @endcode
 */
inline long days_between(const Date& from, const Date& to)
{
    return days_from_civil(to.year,   to.month,   to.day)
         - days_from_civil(from.year, from.month, from.day);
}


/* ==================================================================== */
/*  SongKey                                                             */
/* ==================================================================== */

/**
 * @struct SongKey
 * @brief  Identifies one song, used as the key of the hash index.
 *
 * @details
 * A title alone is not enough to identify a song. The dataset contains two
 * entirely different songs called "Mi Gente" -- one by Héctor Lavoe from
 * 1975, one by J Balvin from 2017 -- and treating them as the same song
 * would merge a salsa classic with a reggaetón hit into one nonsensical
 * chart history.
 *
 * So a song is identified by title AND artist together.
 *
 * @note The artist here is the FULL CREDIT as published, which may name
 *       several people: "Bad Bunny & Jhay Cortez". That is what identifies
 *       the song. Finding that song under either artist's individual name is
 *       a separate concern, handled by SongIndex's artist index using
 *       split_artists() below.
 *
 * @note Both comparison and hashing are CASE-SENSITIVE and
 *       whitespace-sensitive here, which is a deliberate simplification. The
 *       dataset is machine-generated and internally consistent, so
 *       "Gasolina" always appears with exactly that spelling.
 *
 *       Real chart data is not so tidy. Think about what would break if the
 *       same song appeared as "Gasolina " on one line, and what you would
 *       have to do about it. There is a note on this in the project
 *       specification.
 */
struct SongKey
{
    std::string title;   ///< The song's title, exactly as it appears in the data.
    std::string artist;  ///< The full credit, exactly as it appears.

    /** @brief Creates an empty key. */
    SongKey() { }

    /**
     * @brief Creates a key from a title and artist credit.
     * @param t The title.
     * @param a The full artist credit.
     */
    SongKey(const std::string& t, const std::string& a)
        : title(t), artist(a) { }
};


/**
 * @brief  Reports whether two keys name the same song.
 *
 * @details
 * REQUIRED BY std::unordered_map, and for a reason worth understanding.
 *
 * Hashing is lossy: two different keys can land in the same bucket, which is
 * called a collision. When the hash table looks a key up, it finds the right
 * bucket and then has to compare the candidates in that bucket one by one to
 * see which is actually the key it wants. This operator is that comparison.
 *
 * So a hash container needs BOTH a hash function and an equality test, and
 * the two must agree: if two keys are equal, they must hash to the same
 * value. (The reverse is not required -- equal hashes do not imply equal
 * keys. That is just a collision.)
 *
 * @param a The left-hand key.
 * @param b The right-hand key.
 * @return true if both the title and the artist match exactly.
 */
inline bool operator==(const SongKey& a, const SongKey& b)
{
    return a.title == b.title && a.artist == b.artist;
}

/** @brief Reports whether two keys name different songs. */
inline bool operator!=(const SongKey& a, const SongKey& b)
{
    return !(a == b);
}


/**
 * @brief  Orders two song keys by title, then artist.
 *
 * @details
 * Not required by std::unordered_map, which has no notion of order. Provided
 * because it is convenient for sorting result lists with std::sort, and
 * because it lets a SongKey be used as a std::map key if you want an
 * alphabetical index of songs.
 */
inline bool operator<(const SongKey& a, const SongKey& b)
{
    if (a.title != b.title) return a.title < b.title;
    return a.artist < b.artist;
}


namespace std
{
    /**
     * @brief Hash function for SongKey, so it can be an unordered_map key.
     *
     * @details
     * REQUIRED BY std::unordered_map. Without this specialization, declaring
     * an unordered_map<SongKey, ...> does not compile -- and the error
     * message is a wall of template text that does not obviously say
     * "you need a hash function".
     *
     * The job is to turn a SongKey into a single size_t. Both fields must
     * contribute, or two songs with the same title by different artists
     * would hash identically and collide every time.
     *
     * std::hash<std::string> already exists and is good, so this combines
     * two of those results. The combining step is the awkward part: simply
     * adding or XOR-ing the two hashes together is a poor idea, because
     * hash(a,b) and hash(b,a) would then be identical. The constant and
     * shifts below scatter the bits so that the order of the two fields
     * matters. This is a well-known mixing idiom rather than anything
     * original.
     *
     * You do not need to be able to derive this. You do need to understand
     * why the container demands it, and why both fields have to be in it.
     */
    template <>
    struct hash<SongKey>
    {
        /**
         * @note WHY IS THIS A STRUCT AND NOT A FUNCTION?
         *
         * Because std::unordered_map asks for a TYPE, not a function. Its
         * real declaration is roughly
         *
         *     template <class Key, class T, class Hash = std::hash<Key>, ...>
         *     class unordered_map;
         *
         * so the third template argument is the NAME OF A TYPE. The
         * container then stores an object of that type as a member and calls
         * it. A function is not a type, so it cannot fill that slot.
         *
         * What goes there instead is a FUNCTION OBJECT -- a struct with an
         * operator(), so that an instance of it can be called with function
         * syntax:
         *
         *     std::hash<SongKey> h;
         *     size_t value = h(someKey);      // calls operator()
         *
         * That also explains the odd double parentheses used below.
         * hash<string>() constructs a temporary hash object, and the second
         * set of parentheses calls it:
         *
         *     hash<string>()(key.title)
         *     ^^^^^^^^^^^^^^            construct a hasher
         *                   ^^^^^^^^^^^ call it on the title
         *
         * Note the contrast with operator== just above, which IS a plain
         * free function. The container never looks for your operator==
         * directly -- it uses std::equal_to<SongKey>, another function
         * object, whose operator() happens to evaluate a == b. So both
         * requirements reach the container as function objects; the equality
         * one just has a default implementation that finds your operator==
         * by name.
         *
         * Finally: adding things to namespace std is normally forbidden.
         * Specializing a standard template for a type YOU defined is the
         * explicit exception, which is why this is legal here.
         *
         * You will not write code like this in this project. It is explained
         * because the syntax is unusual enough to be worth recognizing
         * rather than skipping past.
         */
        size_t operator()(const SongKey& key) const
        {
            size_t h = hash<string>()(key.title);

            /* Mix the artist's hash into the running value. The magic
               constant is derived from the golden ratio; the shifts spread
               influence across all the bits. */
            h ^= hash<string>()(key.artist)
                 + 0x9e3779b9 + (h << 6) + (h >> 2);

            return h;
        }
    };
}


/* ==================================================================== */
/*  Artist credit parsing                                               */
/* ==================================================================== */

/**
 * @brief  Artist names that contain "&" but are a single act.
 *
 * @details
 * READ THIS BEFORE USING split_artists().
 *
 * The chart data credits artists as a single string, and that string uses
 * "&" for two completely different things:
 *
 *     "Bad Bunny & Jhay Cortez"    two artists on one song
 *     "Wisin & Yandel"             ONE act whose name contains an ampersand
 *
 * Nothing in the text distinguishes them. A program that splits every "&"
 * invents two artists called "Wisin" and "Yandel" who never recorded
 * anything on their own, and loses the duo that actually charted eleven
 * songs.
 *
 * There is no clever rule that fixes this. The information simply is not in
 * the data, so it has to come from somewhere else -- which is what this list
 * is. Maintaining a small table of known exceptions is the standard
 * engineering answer to an ambiguity like this, and it is worth recognizing
 * as a legitimate technique rather than a hack.
 *
 * This list is provided because knowing that Wisin & Yandel are a duo is
 * music knowledge, not programming. Add to it if you extend the dataset.
 */
inline const std::vector<std::string>& atomic_artist_names()
{
    static const std::vector<std::string> names = {
        "Wisin & Yandel",
        "Zion & Lennox"
    };
    return names;
}


/**
 * @brief  Splits an artist credit into the individual artists in it.
 *
 * @details
 * Used when building the artist index, so that a collaboration is findable
 * under either artist's name.
 *
 * The separator is " & ", with spaces on both sides. Requiring the spaces is
 * what keeps this from mangling a name that merely contains an ampersand
 * without spacing.
 *
 * Names in atomic_artist_names() are returned whole, without splitting.
 *
 * @param credit The artist field from a chart entry.
 * @return The individual artists, in the order they appear in the credit.
 *         Always at least one element unless @p credit is empty.
 *
 * @code
 * split_artists("Bad Bunny & Jhay Cortez");   // {"Bad Bunny", "Jhay Cortez"}
 * split_artists("Wisin & Yandel");            // {"Wisin & Yandel"}  -- a duo
 * split_artists("Marc Anthony");              // {"Marc Anthony"}
 * @endcode
 *
 * @note The ORDER of the credit is preserved, but nothing distinguishes a
 *       lead artist from a featured one. "Daddy Yankee & Alex Zurdo" puts
 *       both artists in the index with no record of who was credited first.
 *       Whether that matters depends on the question being asked, and the
 *       project specification asks you to comment on it.
 */
inline std::vector<std::string> split_artists(const std::string& credit)
{
    std::vector<std::string> result;

    /* Trim helper, kept local so this header needs nothing else. */
    auto trim_copy = [](const std::string& s) -> std::string
    {
        size_t start = s.find_first_not_of(" \t\r\n");
        if (start == std::string::npos)
            return "";
        size_t end = s.find_last_not_of(" \t\r\n");
        return s.substr(start, end - start + 1);
    };

    std::string whole = trim_copy(credit);

    if (whole.empty())
        return result;

    /* Known single acts come back untouched, ampersand and all. */
    const std::vector<std::string>& atomic = atomic_artist_names();
    for (size_t i = 0; i < atomic.size(); i++)
    {
        if (whole == atomic[i])
        {
            result.push_back(whole);
            return result;
        }
    }

    /* Walk the string, cutting at each " & ". */
    size_t pos = 0;

    while (true)
    {
        size_t amp = whole.find(" & ", pos);

        if (amp == std::string::npos)
        {
            std::string piece = trim_copy(whole.substr(pos));
            if (!piece.empty())
                result.push_back(piece);
            break;
        }

        std::string piece = trim_copy(whole.substr(pos, amp - pos));
        if (!piece.empty())
            result.push_back(piece);

        pos = amp + 3;      // length of " & "
    }

    /* A credit that was nothing but separators should still yield something
       rather than an empty list. */
    if (result.empty())
        result.push_back(whole);

    return result;
}


/* ==================================================================== */
/*  ChartEntry                                                          */
/* ==================================================================== */

/**
 * @struct ChartEntry
 * @brief  One song's appearance at one position on one week's chart.
 *
 * @details
 * This is one line of charts.txt. Both indexes store these same records;
 * they differ only in how they are keyed and grouped.
 *
 * Note that the genre and release year are repeated on every appearance of a
 * song, which is redundant -- "Gasolina" carries "Reggaeton" and "2004" on
 * all twenty-odd of its chart weeks. That is a deliberate simplification of
 * the data format so that one file can be parsed in one pass. A properly
 * normalized design would keep song details in a separate file and store
 * only a reference here.
 */
struct ChartEntry
{
    Date        date;         ///< The week this chart was published.
    int         position;     ///< Chart position, 1 (best) through 20.
    std::string title;        ///< The song's title.
    std::string artist;       ///< The full credit, e.g. "Bad Bunny & Jhay Cortez".
    std::string genre;        ///< Genre, e.g. "Reggaeton", "Salsa".
    int         releaseYear;  ///< The year the song was released.

    /** @brief Creates an empty entry. */
    ChartEntry() : position(0), releaseYear(0) { }

    /**
     * @brief Returns the key identifying this entry's song.
     *
     * @details Convenient when feeding entries into the hash index:
     *          @c index[entry.key()] rather than building the key by hand at
     *          every call site.
     */
    SongKey key() const { return SongKey(title, artist); }
};


/**
 * @brief One week's worth of chart entries, in position order 1 to 20.
 *
 * @details An alias rather than a class, because nothing beyond a sequence
 *          is needed. Both indexes hand these back.
 */
typedef std::vector<ChartEntry> WeeklyChart;


/* ==================================================================== */
/*  SongStats                                                           */
/* ==================================================================== */

/**
 * @struct SongStats
 * @brief  Summary of one song's entire chart history.
 *
 * @details
 * Computed from all of a song's ChartEntry records. SongIndex::get_stats()
 * produces these.
 *
 * @note peakPosition is the BEST position reached, which is the LOWEST
 *       number. A song that peaked at #1 outperformed one that peaked at
 *       #12. This inversion trips people up constantly -- when you sort
 *       songs by peak, ascending order puts the biggest hits first.
 */
struct SongStats
{
    SongKey     song;             ///< Which song these statistics describe.
    std::string genre;            ///< The song's genre.
    int         releaseYear;      ///< The song's release year.

    int  peakPosition;            ///< Best position reached (lowest number).
    int  weeksOnChart;            ///< Total number of chart appearances.
    int  weeksAtPeak;             ///< Weeks spent at peakPosition.
    int  weeksAtNumberOne;        ///< Weeks spent at position 1. May be 0.

    Date debutDate;               ///< Date of the earliest appearance.
    Date peakDate;                ///< Date it first reached peakPosition.
    Date lastDate;                ///< Date of the most recent appearance.

    /**
     * @brief Number of separate chart runs.
     *
     * @details
     * A run is a stretch of consecutive weekly appearances. Two appearances
     * more than one week apart belong to different runs.
     *
     * Most songs have exactly one run. Older catalog songs -- the Héctor
     * Lavoe and Frankie Ruiz material, for instance -- re-enter the chart
     * years later and will show several. Finding those is one of the more
     * interesting things the dataset supports.
     */
    int  runCount;

    /** @brief Creates zeroed statistics. */
    SongStats()
        : releaseYear(0), peakPosition(0), weeksOnChart(0),
          weeksAtPeak(0), weeksAtNumberOne(0), runCount(0) { }
};


#endif  // CHARTTYPES_H
