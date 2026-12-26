/**
 * @file    ChartLoader.cpp
 * @brief   Implementation of the chart file loader. Provided complete.
 *
 * @author  Juan O. Lopez
 */

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <chrono>
#include <cctype>

#include "ChartLoader.h"

using namespace std;


/* How many rejected lines to keep as examples. */
static const size_t MAX_SAMPLES = 5;

/* Positions outside this range are treated as corrupt. Generous on purpose
   so that a chart of a different size would still load. */
static const int MIN_POSITION = 1;
static const int MAX_POSITION = 200;

/* Release years outside this range are treated as corrupt. */
static const int MIN_YEAR = 1900;
static const int MAX_YEAR = 2100;


/* ==================================================================== */
/*  Small local helpers                                                 */
/* ==================================================================== */

/**
 * @brief Removes leading and trailing whitespace, including '\r'.
 *
 * @details The carriage return matters. A file edited on Windows ends every
 *          line with "\r\n", and getline() strips only the '\n'. Without
 *          this, every genre field would end with an invisible '\r' and
 *          every genre comparison would mysteriously fail.
 */
static string trim(const string& text)
{
    size_t start = text.find_first_not_of(" \t\r\n");
    if (start == string::npos)
        return "";

    size_t end = text.find_last_not_of(" \t\r\n");
    return text.substr(start, end - start + 1);
}


/**
 * @brief Reports whether a string is a non-empty run of digits.
 *
 * @details The cast to unsigned char is not optional. isdigit() has
 *          undefined behavior for negative values, and a plain char is
 *          signed on most platforms -- so any byte above 127, as produced by
 *          an accented character, could be passed as a negative number.
 */
static bool digits_only(const string& text)
{
    if (text.empty())
        return false;

    for (size_t i = 0; i < text.size(); i++)
    {
        if (!isdigit(static_cast<unsigned char>(text[i])))
            return false;
    }

    return true;
}


/**
 * @brief Converts digit text to an int, with a length guard.
 *
 * @details The length check is what keeps stoi() from throwing
 *          std::out_of_range on an absurdly long number. An uncaught throw
 *          here would kill the program, which is exactly what a loader must
 *          never do.
 */
static bool to_int(const string& text, int& outValue)
{
    if (!digits_only(text) || text.size() > 9)
        return false;

    outValue = stoi(text);
    return true;
}


/* ==================================================================== */
/*  Date helpers declared in ChartTypes.h                               */
/* ==================================================================== */

string format_date(const Date& d)
{
    ostringstream out;

    out << d.year << "-";

    if (d.month < 10)
        out << "0";
    out << d.month << "-";

    if (d.day < 10)
        out << "0";
    out << d.day;

    return out.str();
}


bool parse_date(const string& text, Date& outDate)
{
    /* Exactly "YYYY-MM-DD": ten characters, dashes in two fixed places. */
    if (text.size() != 10)
        return false;

    if (text[4] != '-' || text[7] != '-')
        return false;

    string yearText  = text.substr(0, 4);
    string monthText = text.substr(5, 2);
    string dayText   = text.substr(8, 2);

    if (!digits_only(yearText) || !digits_only(monthText) || !digits_only(dayText))
        return false;

    int year  = stoi(yearText);
    int month = stoi(monthText);
    int day   = stoi(dayText);

    if (month < 1 || month > 12)
        return false;

    if (day < 1 || day > 31)
        return false;

    /* No deeper calendar validation. "2021-02-30" is accepted, which is
       harmless here -- such a date simply will not match any chart week. */

    outDate = Date(year, month, day);
    return true;
}


/* ==================================================================== */
/*  Timer                                                               */
/* ==================================================================== */

void Timer::start()
{
    auto now = chrono::steady_clock::now().time_since_epoch();
    startTime = chrono::duration<double>(now).count();
}


double Timer::stop()
{
    auto now = chrono::steady_clock::now().time_since_epoch();
    double endTime = chrono::duration<double>(now).count();
    return endTime - startTime;
}


/* ==================================================================== */
/*  The loader                                                          */
/* ==================================================================== */

/**
 * @brief Parses one line into a ChartEntry.
 *
 * @param line The line to parse, already known to be non-blank.
 * @param[out] outEntry Filled in if the line is valid.
 * @return true if every field was present and sensible.
 *
 * @details
 * Parses from an istringstream rather than reading the fields straight from
 * the file. That is what keeps a malformed line contained: getline() with a
 * '|' delimiter reads straight THROUGH newlines, so a line missing its
 * delimiters would otherwise swallow the following line and corrupt it too.
 */
static bool parse_entry(const string& line, ChartEntry& outEntry)
{
    istringstream fields(line);

    string dateText, positionText, title, artist, genre, yearText;

    if (!getline(fields, dateText,     '|')) return false;
    if (!getline(fields, positionText, '|')) return false;
    if (!getline(fields, title,        '|')) return false;
    if (!getline(fields, artist,       '|')) return false;
    if (!getline(fields, genre,        '|')) return false;
    if (!getline(fields, yearText))          return false;

    dateText     = trim(dateText);
    positionText = trim(positionText);
    title        = trim(title);
    artist       = trim(artist);
    genre        = trim(genre);
    yearText     = trim(yearText);

    /* A seventh field means the line has an extra delimiter in it. The last
       getline() reads to end of line, so the extra would end up buried
       inside yearText. Rejecting is better than storing nonsense. */
    if (yearText.find('|') != string::npos)
        return false;

    ChartEntry entry;

    if (!parse_date(dateText, entry.date))
        return false;

    if (!to_int(positionText, entry.position))
        return false;

    if (entry.position < MIN_POSITION || entry.position > MAX_POSITION)
        return false;

    if (!to_int(yearText, entry.releaseYear))
        return false;

    if (entry.releaseYear < MIN_YEAR || entry.releaseYear > MAX_YEAR)
        return false;

    /* A record with no title or no artist cannot be indexed usefully. */
    if (title.empty() || artist.empty())
        return false;

    entry.title  = title;
    entry.artist = artist;
    entry.genre  = genre.empty() ? "Unknown" : genre;

    outEntry = entry;
    return true;
}


bool load_chart_file(const string& filename,
                     vector<ChartEntry>& outEntries,
                     LoadReport& outReport)
{
    outReport = LoadReport();
    outReport.filename = filename;

    ifstream inFile(filename.c_str());

    if (!inFile)
    {
        outReport.opened = false;
        return false;
    }

    outReport.opened = true;

    Timer timer;
    timer.start();

    /* The provided dataset is about 27,000 entries. Reserving up front
       avoids a few dozen reallocations as the vector grows, each of which
       would copy everything accumulated so far. */
    outEntries.reserve(outEntries.size() + 28000);

    string line;

    while (getline(inFile, line))
    {
        outReport.linesRead++;

        if (trim(line).empty())
        {
            outReport.blankLines++;
            continue;
        }

        ChartEntry entry;

        if (parse_entry(line, entry))
        {
            outEntries.push_back(entry);
            outReport.entriesLoaded++;
        }
        else
        {
            outReport.malformedLines++;

            if (outReport.samples.size() < MAX_SAMPLES)
                outReport.samples.push_back(line);
        }
    }

    outReport.seconds = timer.stop();

    return true;
}


void print_load_report(const LoadReport& report)
{
    if (!report.opened)
    {
        cout << "  !! Could not open \"" << report.filename << "\".\n";
        cout << "     Check the spelling, and that the file is in the same\n";
        cout << "     folder as the program.\n";
        return;
    }

    cout << "  Read \"" << report.filename << "\"\n";
    cout << "    Lines examined : " << report.linesRead << "\n";
    cout << "    Entries loaded : " << report.entriesLoaded << "\n";

    if (report.blankLines > 0)
        cout << "    Blank lines    : " << report.blankLines
             << "  (ignored)\n";

    if (report.malformedLines > 0)
    {
        cout << "    Malformed      : " << report.malformedLines
             << "  (skipped)\n";

        cout << "\n    First few rejected lines:\n";
        for (size_t i = 0; i < report.samples.size(); i++)
            cout << "      " << report.samples[i] << "\n";

        if (report.malformedLines > (int)report.samples.size())
            cout << "      ... and " << (report.malformedLines - (int)report.samples.size())
                 << " more\n";
    }

    cout << "    Parse time     : " << report.seconds << " s\n";
}
