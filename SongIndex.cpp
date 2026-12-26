/**
 * @file    SongIndex.cpp
 * @brief   Implementation of the song- and artist-keyed chart index.
 *          STUDENT B.
 *
 * @details
 * SongIndex uses unordered maps to organize chart entries by song and
 * artist. add_entry() keeps each song's appearances in date order and adds
 * each song only once to the artist index.
 *
 * @author  Adrian G. Irizarry Delgado
 * @author  Janiel A. Guzman Garcia
 */

#include <algorithm>
#include <climits>
#include <set>

#include "SongIndex.h"

using namespace std;
/**
 * @brief Uses the current and previous and current entry to determine if the file has inserted
 * each ChartEntry in order.
 * 
 * @param a previous ChartEntry
 * @param b Current ChartEntry
 * @return true a<b
 * @return false a>b 
 */
static bool earlyDate(const ChartEntry& a, const ChartEntry& b)
{
    return a.date < b.date;
}
/**
 * @details
 * Two things have to happen, and the ORDER MATTERS.
 *
 *   1. Decide whether this is the first time you have seen this song. Check
 *      bySong BEFORE you insert anything, because afterwards the answer is
 *      always yes.
 *
 *   2. Append the entry to its song's appearance list in bySong.
 *
 *   3. If it was the first sighting, register the song in byArtist under
 *      EVERY individual artist in its credit:
 *
 *          vector<string> people = split_artists(entry.artist);
 *
 *      so that "Dákiti" is findable under both "Bad Bunny" and
 *      "Jhay Cortez". split_artists() handles the Wisin & Yandel exception
 *      for you.
 *
 * @note A song with twenty chart weeks arrives here twenty times. Each
 *       artist's song list should gain it ONCE. Getting this wrong gives you
 *       an artist with 200 songs, all duplicates, and songs_by_artist()
 *       output that scrolls off the screen.
 *
 * @note Keeping each song's appearance list in date order makes get_stats()
 *       much easier -- it needs chronological order to count runs and to
 *       find the debut. You can sort on insertion, or sort once after
 *       loading. Either way, get_stats() should not have to care.
 */
void SongIndex::add_entry(const ChartEntry& entry)
{
    SongKey key = entry.key();
    bool isNew = false;

    // Check if  the song has been already added to bySong. If it hasn't isNew turns into 
    // true.
    if(bySong.find(key) == bySong.end())
        isNew = true;

    bySong[key].push_back(entry);
    //Setting date order for future use in get_stats()
    sort(bySong[key].begin(),bySong[key].end(),earlyDate);

    //If this song hasn't been added yet 
    if(isNew)
    {
        // Creates a vector to store the different artist that participated in this song,
        // the function split_artists() recieves the string then returns a vector<string>
        vector<string> songArtists = split_artists(entry.artist);

        //iterates througout all the artist that participated in "key" song while adding
        // it to byArtist
        for (size_t i = 0; i < songArtists.size(); i++)
            byArtist[songArtists[i]].push_back(key); 

    }
    
}


/**
 * @details
 * One line. O(1) -- this is the operation the hash table exists for.
 */
bool SongIndex::has_song(const SongKey& song) const
{
    // If "song" not found the method returns false.
    return (bySong.find(song) != bySong.end());
}


/**
 * @details
 * Return the song's appearances, or an empty vector if it never charted.
 *
 * @warning Do NOT use operator[]. It is unavailable on a const
 *          unordered_map, because it would INSERT an empty entry for a
 *          missing key. Use find() and compare against end().
 */
vector<ChartEntry> SongIndex::get_appearances(const SongKey& song) const
{
    //? Is it working?
    auto found = bySong.find(song);
    vector<ChartEntry> value;
    if(found != bySong.end())
    {
        for(size_t i = 0; i < found->second.size(); i++) 
            value.push_back(found->second[i]);
    }
    return value;
}


/**
 * @details
 * The most substantial method in this class. Walk the song's appearances and
 * fill in every field of SongStats.
 *
 * Most of it is straightforward counting. Three fields need care:
 *
 *   PEAK POSITION is the SMALLEST position number, not the largest. Position
 *   1 beats position 12. Initialize your running best to something larger
 *   than any real position -- INT_MAX from <climits>, or simply 999. Do NOT
 *   initialize it to 0, which nothing would ever beat.
 *
 *   PEAK DATE is the date the song FIRST reached its peak. If it sat at
 *   number three for five weeks, the peak date is the first of those five.
 *   You cannot settle this until you know what the peak is, so either make
 *   two passes, or track the date alongside the running best and update both
 *   together -- only when you find a STRICTLY better position, not an equal
 *   one.
 *
 *   RUN COUNT is the number of separate stretches of consecutive weeks.
 *   Charts are published every seven days, so two appearances belong to the
 *   same run when they are exactly seven days apart, and to different runs
 *   when the gap is larger. Use days_between() from ChartTypes.h:
 *
 *       if (days_between(previous.date, current.date) > 7)
 *           runCount++;
 *
 *   A song with any appearances at all has at least one run, so start the
 *   count at 1 and add one per gap. This requires the appearance list to be
 *   in DATE ORDER -- which is why add_entry() keeps it that way.
 *
 * @note weeksAtNumberOne must be 0 for a song that never reached the top,
 *       not left uninitialized. The SongStats constructor already zeroes
 *       everything, so starting from a fresh SongStats handles this for free.
 *
 * @note No caching. These statistics are recomputed on every call, and that
 *       is fine -- a song has at most a few dozen appearances. A cache would
 *       only add the problem of keeping it valid.
 */
bool SongIndex::get_stats(const SongKey& song, SongStats& outStats) const
{
    auto found = bySong.find(song);
    if(found == bySong.end())
        return false;
    
    const vector<ChartEntry>& weeks = found->second;
    SongStats stats;

    stats.song = song;
    stats.genre = weeks[0].genre;
    stats.releaseYear = weeks[0].releaseYear;
    stats.weeksOnChart = (int)weeks.size();
    stats.debutDate = weeks[0].date;
    stats.lastDate = weeks.back().date;
    stats.runCount++;

    stats.peakPosition = INT_MAX;
    // Gather the peak position and date of the peak position
    for(const auto& week : weeks)
    {
        if(week.position < stats.peakPosition)
        {
            stats.peakPosition = week.position;
            stats.peakDate = week.date;
        }
    }
    // Gather how much time the song spent at peak and how many weeks spent in #1
    for(const auto& week : weeks)
    {
        if(week.position == stats.peakPosition)
            stats.weeksAtPeak++;
        if(week.position == 1)
            stats.weeksAtNumberOne++;
    }
    //  Count separate chartEntry of the same song with less than a 7 day gap
    for (size_t i = 1; i < weeks.size(); i++)
    {
        if (days_between(weeks[i-1].date,weeks[i].date) > 7)
         stats.runCount++;
    }
    // Gives all stats for outStats to return by reference and return true
    outStats = stats;
    return true;
}


/**
 * @details
 * Look the artist up in byArtist and return their song list. O(1).
 *
 * Returning the list SORTED is a kindness to the caller, and the sorting is
 * yours to do -- an unordered_map will not do it for you. operator< for
 * SongKey is provided in ChartTypes.h, so std::sort works directly:
 *
 *     sort(result.begin(), result.end());
 *
 * Compare that against ChartTimeline::all_weeks(), which gets its ordering
 * for free. That contrast is worth a sentence in your writeup.
 */
vector<SongKey> SongIndex::songs_by_artist(const string& artist) const
{
    auto found = byArtist.find(artist);
    if(found != byArtist.end())
    {
        //Vector must be copied before sorting because ->second is const and does not allow modifications
        vector<SongKey> result = found->second;
        sort(result.begin(),result.end());
        return result;
    }
    return vector<SongKey>();
}


/**
 * @details
 * One line against byArtist.
 */
bool SongIndex::has_artist(const string& artist) const
{
    return (byArtist.find(artist) != byArtist.end());
}


/**
 * @details
 * Answers "who has Bad Bunny worked with?".
 *
 * Build it from the artist's song list: for each of their songs, split the
 * credit with split_artists() and collect every name that is not the artist
 * themselves.
 *
 * Watch for duplicates. Two artists who collaborated on three songs should
 * appear ONCE in the result. A std::set would deduplicate for you
 * automatically and hand back sorted output -- but check the project
 * specification for which STL containers are permitted before reaching for
 * one. Doing it with a vector and a membership check is perfectly fine, and
 * the result still needs sorting either way.
 */
vector<string> SongIndex::collaborators_of(const string& artist) const
{   
    vector<SongKey> songs = songs_by_artist(artist);
    set<string> collaboratorsSet;
    //Iterate all songs of the artist then adds it to a set (does no have duplicates)
    for(const auto& song : songs)
    {
        vector<string> splits = split_artists(song.artist);
        for(const auto& split : splits)
            //Ensures the artist himself is not returned
            if(artist != split)
                collaboratorsSet.insert(split);
    }
    //Turns the set into a vector without manually iterating
    return vector<string> (collaboratorsSet.begin(),collaboratorsSet.end());
}


/**
 * @details
 * Iterate bySong and collect the keys.
 *
 * The order you get is whatever the hash function produced. Do not sort here
 * -- the contract promises no order, and callers that need one will sort.
 * Returning them unsorted is the honest implementation of this contract, and
 * it is worth noticing that the container genuinely cannot do better.
 */
vector<SongKey> SongIndex::all_songs() const
{
    vector<SongKey> iteratedSongs;

    // Iterates "bySong" to gather each key and add it to the result.
    for(auto iterate = bySong.begin(); iterate != bySong.end(); iterate++)
        iteratedSongs.push_back(iterate->first);

    return iteratedSongs;
}


/**
 * @details
 * Iterate byArtist and collect the keys. These are the SPLIT names, so
 * "Jhay Cortez" appears even though he has no solo credit in the data.
 */
vector<string> SongIndex::all_artists() const
{
    vector<string> iteratedArtists;
    // Iterates "byArtist" to gather each key and add it to the result.
    for(auto iterate = byArtist.begin(); iterate != byArtist.end(); iterate++)
        iteratedArtists.push_back(iterate->first);

    return iteratedArtists;
}


/**
 * @details
 * One line. unordered_map::size() is O(1).
 */
int SongIndex::song_count() const
{
    // Since the .size() getter returns a size_t type number using cast, (int), tells
    //the compiler to explixitly turn this return vallue into an integer.
    return (int)bySong.size();
}


/**
 *
 * @details
 * One line.
 *
 * @note This will be LARGER than the number of distinct artist strings in
 *       the data file, because collaborations contribute each of their
 *       artists separately. That is not a bug.
 */
int SongIndex::artist_count() const
{
    // Since the .size() getter returns a size_t type number using cast, (int), tells
    //the compiler to explixitly turn this return vallue into an integer.
    return (int)byArtist.size();
}


/**
 *
 * @details
 * Sum the appearance-list sizes across bySong.
 *
 * @note This should agree EXACTLY with ChartTimeline::entry_count(). Both
 *       halves store the same records, so a mismatch means one of the two
 *       add_entry() methods is dropping or duplicating something. Comparing
 *       the two numbers is the cheapest integration test you have.
 */
int SongIndex::entry_count() const
{
    int total = 0;
    //! Can't use "bySong.size()" because it must gather the size of every vector inside "bySong".
    for (auto iterate = bySong.begin(); iterate != bySong.end(); iterate++)
        //Gather the sum total of each song added.
        total += (int)iterate->second.size();
    return total;
}
