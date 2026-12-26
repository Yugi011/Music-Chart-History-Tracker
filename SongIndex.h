/**
 * @file    SongIndex.h
 * @brief   The chart history, indexed by song and by artist. Built on
 *          std::unordered_map.
 *
 * @details
 * This is one half of the project. ChartTimeline stores the same records
 * keyed by date; this class keys them by song.
 *
 * @section purpose What this half is for
 *
 * Every question about WHICH SONG or WHICH ARTIST belongs here:
 *
 *   - what is the complete chart history of "Gasolina"?
 *   - how many weeks did it spend at number one, and when did it peak?
 *   - what songs has Bad Bunny charted?
 *   - who has Shakira collaborated with?
 *   - which songs in the data ran the longest?
 *
 * @section why_hash Why std::unordered_map and not std::map
 *
 * The questions above are all EXACT LOOKUPS. The user names a song or an
 * artist and wants that one record, immediately. Nothing here needs the keys
 * in any particular order.
 *
 * That is precisely the case a hash table is built for. A lookup computes
 * the key's hash, jumps to a bucket, and compares against the handful of
 * keys that landed there -- O(1) on average, regardless of how many songs
 * are stored. A std::map would walk a tree instead, O(log n), comparing
 * strings at every step.
 *
 * What you give up is every ordered operation. An unordered_map cannot:
 *
 *   - iterate alphabetically (iteration order is arbitrary)
 *   - answer "all songs from Gi- to Gz-"
 *   - find the key nearest to one you did not store
 *   - tell you its first or last key without examining all of them
 *
 * So whenever this class returns a sorted list, something has to sort it
 * explicitly -- std::sort on the way out. ChartTimeline never has to,
 * because its container was already keeping order. That contrast is the
 * clearest practical difference between the two halves of this project.
 *
 * @section two_maps Two indexes, not one
 *
 * This class holds TWO unordered_maps:
 *
 *   bySong    SongKey -> every chart appearance of that song
 *   byArtist  individual artist name -> every song they appear on
 *
 * The second is not redundant. Without it, answering "what has Bad Bunny
 * charted?" would mean examining all 430 songs and checking each artist
 * field -- O(n). With it, that question is also O(1).
 *
 * This is a real technique: when a dataset needs to be searched by more
 * than one field, you build one index per field. The cost is memory and the
 * discipline of keeping every index updated on insertion.
 *
 * @section credits Credited artists versus individual artists
 *
 * One song has ONE credited artist string, and that string may name several
 * people:
 *
 *     ChartEntry::artist   "Bad Bunny & Jhay Cortez"   the credit, as published
 *     byArtist keys        "Bad Bunny", "Jhay Cortez"  indexed separately
 *
 * The credit is what gets displayed. The individual names are what gets
 * indexed, so that "Dákiti" is findable under either artist.
 * split_artists() in ChartTypes.h does the separating, including the
 * exception handling for acts like Wisin & Yandel whose own name contains
 * an ampersand.
 *
 * Keep the distinction straight. A SongKey holds the full CREDIT, because
 * that is what identifies the song. byArtist is keyed by INDIVIDUAL names,
 * because that is what people search for.
 *
 * @section yours What you implement
 *
 * Every method below. The declarations and contracts are given; the bodies
 * are in SongIndex.cpp, each marked TODO.
 *
 * @author  <STUDENT B NAME>
 */

#ifndef SONGINDEX_H
#define SONGINDEX_H

#include <unordered_map>
#include <vector>
#include <string>

#include "ChartTypes.h"


/**
 * @class SongIndex
 * @brief Chart history organized by song and by artist, for fast exact
 *        lookup.
 */
class SongIndex
{
    public:
        /**
         * @brief Adds one chart entry to both indexes.
         *
         * @param entry The entry to add.
         *
         * @details
         * Called once per line of charts.txt, about 27,000 times.
         *
         * Two things have to happen:
         *
         *   1. The entry is appended to its song's appearance list in
         *      bySong, keyed by entry.key().
         *
         *   2. If this is the FIRST time the song has been seen, it is
         *      registered in byArtist under every individual artist in its
         *      credit. Use split_artists(entry.artist) to get that list --
         *      a collaboration registers the song under each name, so it is
         *      findable under either.
         *
         * @note Watch for duplicates in byArtist. A song with twenty chart
         *       weeks arrives here twenty times, and each artist's song list
         *       should gain it ONCE, not twenty times. Checking whether the
         *       song is already in bySong before touching byArtist is the
         *       simplest way to get this right -- and note that the check
         *       has to happen BEFORE you insert into bySong, or the answer
         *       is always yes.
         *
         * @note Keeping each song's appearance list in date order is worth
         *       doing -- get_stats() needs chronological order to count
         *       separate chart runs, and the debut date is much easier to
         *       find when the list is sorted.
         */
        void add_entry(const ChartEntry& entry);

        /**
         * @brief Reports whether a song appears anywhere in the data.
         *
         * @param song The song to look for.
         * @return true if it charted at least once.
         *
         * @note O(1). This is the operation the hash table exists for.
         */
        bool has_song(const SongKey& song) const;

        /**
         * @brief Returns every chart appearance of one song.
         *
         * @param song The song to look up.
         * @return Its appearances in chronological order, or an empty vector
         *         if the song never charted.
         */
        std::vector<ChartEntry> get_appearances(const SongKey& song) const;

        /**
         * @brief Computes the full chart statistics for one song.
         *
         * @param song The song to summarize.
         * @param[out] outStats Set to the computed statistics if the song
         *                      exists, and left unchanged otherwise.
         * @return true if the song was found.
         *
         * @details
         * The most substantial method in this class. Walk the song's
         * appearances and fill in every field of SongStats.
         *
         * Most fields are straightforward counting. Three need care:
         *
         *   PEAK POSITION is the SMALLEST position number, not the largest.
         *   Position 1 beats position 12. Initialize your running best to
         *   something larger than any real position, not to zero -- zero
         *   would never be beaten.
         *
         *   PEAK DATE is the date the song FIRST reached its peak. If it sat
         *   at number three for five weeks, the peak date is the first of
         *   those five, which means you cannot settle it until you know what
         *   the peak was. Either make two passes, or track the date
         *   alongside the running best and update both together.
         *
         *   RUN COUNT is the number of separate stretches of consecutive
         *   weeks. Charts are published every seven days, so two
         *   appearances belong to the same run when they are exactly seven
         *   days apart, and to different runs when the gap is larger.
         *
         *   Use days_between() from ChartTypes.h, which handles month
         *   boundaries, year boundaries, and leap days correctly:
         *
         *       if (days_between(previous.date, current.date) > 7)
         *           runCount++;
         *
         *   A song with any appearances at all has at least one run, so
         *   start the count at 1 and add one for every gap you find. This
         *   requires the appearance list to be in date order -- which is
         *   why add_entry() keeps it that way.
         *
         * @note weeksAtNumberOne should be 0 for a song that never reached
         *       the top, not left uninitialized.
         *
         * @note These statistics are recomputed on every call. No caching is
         *       required or expected -- a song has at most a few dozen
         *       appearances, so the work is trivial, and a cache would only
         *       add the problem of keeping it valid.
         */
        bool get_stats(const SongKey& song, SongStats& outStats) const;

        /**
         * @brief Lists every song an artist appears on.
         *
         * @param artist An individual artist name, e.g. "Bad Bunny".
         * @return Every song they appear on, whether solo or in a
         *         collaboration. Empty if the artist is not in the data.
         *
         * @details
         * O(1) thanks to the byArtist index.
         *
         * Because add_entry() indexes each artist of a collaboration
         * separately, asking for "Bad Bunny" returns his solo tracks AND
         * "Dákiti" (credited to "Bad Bunny & Jhay Cortez") AND "La Jumpa"
         * (credited to "Arcángel & Bad Bunny").
         *
         * The SongKey objects returned still hold the FULL credit, so a
         * caller displaying them shows "Arcángel & Bad Bunny" rather than
         * pretending the song was a solo release.
         *
         * @note Returning the list sorted is a kindness to the caller, but
         *       the sorting is YOUR job -- an unordered_map will not do it
         *       for you. operator< for SongKey is provided in ChartTypes.h
         *       so that std::sort works on these directly.
         *
         * @note The name must match exactly, including capitalization.
         *       "bad bunny" will not find "Bad Bunny". Making the lookup
         *       case-insensitive would mean normalizing keys on insertion as
         *       well as on lookup; the project specification asks you to
         *       comment on this rather than implement it.
         */
        std::vector<SongKey> songs_by_artist(const std::string& artist) const;

        /**
         * @brief Reports whether an artist appears in the data.
         *
         * @param artist The individual artist name to check.
         * @return true if that artist appears on at least one charting song.
         */
        bool has_artist(const std::string& artist) const;

        /**
         * @brief Returns the collaborators credited alongside an artist.
         *
         * @param artist An individual artist name.
         * @return Every other individual artist who shares a credit with
         *         them on at least one song, with no duplicates. Empty if
         *         the artist always appears alone.
         *
         * @details
         * Answers "who has Bad Bunny worked with?". Build it from the
         * artist's song list: for each song, split the credit and collect
         * every name that is not @p artist.
         *
         * Watch for duplicates -- two artists who collaborated on three
         * songs should appear once in the result, not three times.
         *
         * @note Returning the list sorted makes it readable, and again the
         *       sorting is yours to do.
         */
        std::vector<std::string> collaborators_of(const std::string& artist) const;

        /**
         * @brief Returns every song in the index.
         *
         * @return All songs that ever charted, in no particular order.
         *
         * @details
         * The caller will usually want to sort or filter these. Note that
         * "in no particular order" is not laziness in the contract -- it is
         * the honest description of what iterating an unordered_map gives
         * you, and it may differ between two runs of the same program.
         */
        std::vector<SongKey> all_songs() const;

        /**
         * @brief Returns every individual artist in the index.
         *
         * @return All individual artist names, in no particular order.
         *
         * @details
         * These are the SPLIT names, so "Jhay Cortez" appears here even
         * though he never has a solo credit in the data. The duos listed in
         * atomic_artist_names() appear whole.
         */
        std::vector<std::string> all_artists() const;

        /**
         * @brief Returns the number of distinct songs indexed.
         * @return The song count. Around 430 for the provided dataset.
         */
        int song_count() const;

        /**
         * @brief Returns the number of distinct individual artists indexed.
         *
         * @return The artist count, counting each collaborator separately.
         *
         * @note This will be LARGER than the number of distinct artist
         *       strings in the data file, because collaborations contribute
         *       each of their artists separately. That is not a bug.
         */
        int artist_count() const;

        /**
         * @brief Returns the total number of chart entries stored.
         * @return The sum of all songs' appearance counts, about 27,000.
         *
         * @note This should agree exactly with
         *       ChartTimeline::entry_count(). The two halves of the project
         *       store the same records, so if these two numbers differ,
         *       one of the two add_entry() methods is dropping or
         *       duplicating something. Comparing them is the cheapest
         *       integration test you have -- run it as soon as both halves
         *       load.
         */
        int entry_count() const;

    private:
        /**
         * Song -> all of that song's chart appearances.
         *
         * The primary index. Keyed by the FULL credit, via SongKey. Hashing
         * uses the std::hash specialization in ChartTypes.h; telling two
         * keys in one bucket apart uses operator==.
         */
        std::unordered_map<SongKey, std::vector<ChartEntry> > bySong;

        /**
         * Individual artist name -> every song that artist appears on.
         *
         * The secondary index. Keyed by plain std::string, for which the
         * standard library already provides a hash, so nothing extra is
         * needed here.
         *
         * One song appears under SEVERAL keys when it is a collaboration.
         * The vectors therefore overlap between keys, which is normal for a
         * secondary index -- it stores references to songs, not the songs
         * themselves.
         */
        std::unordered_map<std::string, std::vector<SongKey> > byArtist;
};

#endif  // SONGINDEX_H
