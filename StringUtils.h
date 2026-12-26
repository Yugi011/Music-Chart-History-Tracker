/**
 * @file    StringUtils.h
 * @brief   Text helpers shared across the chart explorer. Provided complete.
 *
 * @details
 * PROVIDED FOR YOU. Nothing here needs to be written or changed.
 *
 * These live in their own header because more than one source file needs
 * them -- ChartExplorer.cpp for its query output, Benchmark.cpp for its
 * result tables. Duplicating them in both would mean fixing every bug twice.
 *
 * Everything is declared inline, so there is no StringUtils.cpp to compile
 * or link.
 *
 * @note This is NOT the StringUtils.h from Project 2. That one had
 *       parse_duration(), format_duration(), and split(). This one has
 *       different contents for a different project. Do not copy the old file
 *       forward -- you will end up with the right filename and the wrong
 *       functions.
 *
 * @author  Juan O. Lopez
 */

#ifndef STRINGUTILS_H
#define STRINGUTILS_H

#include <string>
#include <cctype>


/**
 * @brief  Removes leading and trailing whitespace.
 *
 * @param  text The string to trim.
 * @return A copy with surrounding spaces, tabs, newlines, and carriage
 *         returns removed. An all-whitespace string becomes empty.
 *
 * @note The carriage return matters. A file edited on Windows ends every
 *       line with "\r\n", and getline() strips only the '\n'. Without
 *       trimming, every field read from such a file would end with an
 *       invisible '\r', and every string comparison against it would
 *       mysteriously fail.
 *
 * @code
 * trim("  Gasolina  ");     // "Gasolina"
 * trim("\tSalsa\r\n");      // "Salsa"
 * trim("     ");            // ""
 * @endcode
 */
inline std::string trim(const std::string& text)
{
    size_t start = text.find_first_not_of(" \t\r\n");
    if (start == std::string::npos)
        return "";

    size_t end = text.find_last_not_of(" \t\r\n");
    return text.substr(start, end - start + 1);
}


/**
 * @brief  Converts ASCII letters to lowercase.
 *
 * @param  text The string to convert.
 * @return A lowercased copy. Bytes of 128 or above are left alone.
 *
 * @note DELIBERATELY LIMITED TO ASCII. This dataset is full of accented
 *       characters, and in UTF-8 each of those is two bytes, neither of
 *       which is a letter as far as tolower() is concerned. Lowercasing "Á"
 *       correctly requires real Unicode support, which is well beyond what
 *       this project is about.
 *
 *       The practical effect: "DESPACITO" matches "Despacito", but
 *       "ARCANGEL" will not match "Arcángel" -- and neither would
 *       "Arcangel", since the accent is a different character entirely.
 *       Accept that and move on.
 *
 * @note The cast to unsigned char is not optional. tolower() has undefined
 *       behavior for negative values, and plain char is signed on most
 *       platforms, so any byte above 127 could arrive as a negative number.
 */
inline std::string to_lower(const std::string& text)
{
    std::string out = text;

    for (size_t i = 0; i < out.size(); i++)
    {
        unsigned char c = static_cast<unsigned char>(out[i]);
        if (c < 128)
            out[i] = static_cast<char>(tolower(c));
    }

    return out;
}


/**
 * @brief  Compares two strings ignoring ASCII capitalization.
 *
 * @param  a The first string.
 * @param  b The second string.
 * @return true if they match apart from the case of ASCII letters.
 *
 * @note Subject to the same accent limitation as to_lower().
 */
inline bool equals_ignore_case(const std::string& a, const std::string& b)
{
    return to_lower(a) == to_lower(b);
}


/**
 * @brief  Counts how many characters a string occupies on screen.
 *
 * @param  text The string to measure.
 * @return The number of characters, which is NOT the number of bytes.
 *
 * @details
 * In UTF-8, an accented character takes two bytes. "Arcángel" is eight
 * characters but nine bytes, and "Olga Tañón" is ten characters but twelve
 * bytes.
 *
 * std::setw counts BYTES. Using it directly on this dataset indents every
 * row containing an accent by one column too few, and since roughly half the
 * artist names here carry an accent somewhere, the whole table ends up
 * ragged.
 *
 * This function counts only the bytes that START a character. In UTF-8 a
 * continuation byte always has its top two bits set to 10, so skipping those
 * gives the real display width.
 *
 * Provided because character encoding is not what this project is about, but
 * the misalignment it causes is distracting enough to be worth fixing.
 *
 * @code
 * display_width("Gasolina");   // 8  (8 bytes)
 * display_width("Arcángel");   // 8  (9 bytes)
 * @endcode
 */
inline size_t display_width(const std::string& text)
{
    size_t width = 0;

    for (size_t i = 0; i < text.size(); i++)
    {
        unsigned char c = static_cast<unsigned char>(text[i]);
        if ((c & 0xC0) != 0x80)      // not a UTF-8 continuation byte
            width++;
    }

    return width;
}


/**
 * @brief  Pads or truncates a string to a given display width.
 *
 * @param  text  The text to fit.
 * @param  width The column width to fill.
 * @return The text padded with spaces on the right, or cut short and marked
 *         with '~' if it was too long.
 *
 * @details
 * USE THIS INSTEAD OF setw() FOR ANY TEXT COLUMN. setw() counts bytes and
 * will misalign every row containing an accent.
 *
 * Truncation cuts at a character boundary rather than mid-character, so a
 * shortened string never ends in half an accented letter -- which would
 * print as a replacement glyph or garbage.
 *
 * @code
 * cout << fit(entry.title, 34) << "  " << fit(entry.artist, 28) << "\n";
 * @endcode
 */
inline std::string fit(const std::string& text, size_t width)
{
    size_t actual = display_width(text);

    if (actual <= width)
        return text + std::string(width - actual, ' ');

    /* Too long: advance through whole characters until one short of the
       limit, leaving room for the truncation mark. */
    size_t kept = 0;
    size_t i = 0;

    while (i < text.size() && kept < width - 1)
    {
        unsigned char c = static_cast<unsigned char>(text[i]);
        if ((c & 0xC0) != 0x80)
            kept++;
        i++;

        /* Step past any continuation bytes belonging to this character. */
        while (i < text.size()
               && (static_cast<unsigned char>(text[i]) & 0xC0) == 0x80)
            i++;
    }

    return text.substr(0, i) + "~";
}


#endif  // STRINGUTILS_H
