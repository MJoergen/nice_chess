/***************************************************************
 * files.c: positions in files, for the front ends (files.h).
 *
 * It uses no printf, as the windowed front end does not.
 *
 * Copyright (c) 2026 Michael Jørgensen. MIT license (see LICENSE).
 ***************************************************************/

#include "../engine/engine.h"
#include "../platform/platform.h"
#include "files.h"

static int lower(int c)
{
    return c >= 'A' && c <= 'Z' ? c + 'a' - 'A' : c;
}

// Whether a name ends in ext, a dot and three lower-case letters.
static int ends_in(const char *name, const char *ext)
{
    int n = 0;
    while (name[n])
        ++n;
    if (n <= 4)
        return 0;
    for (int i = 0; i < 4; ++i)
        if (lower(name[n - 4 + i]) != ext[i])
            return 0;
    return 1;
}

int files_kind(const char *name)
{
    return ends_in(name, ".fen") ? FILES_FEN : ends_in(name, ".pgn") ? FILES_PGN : FILES_OTHER;
}

int files_name(const char *name, const char *ext, char *out)
{
    int n = 0, dot = -1;
    for (; name[n]; ++n)
    {
        if (n + 1 >= FILES_NAME_MAX)
            return PLATFORM_E_NAME;
        if (name[n] == '.')
            dot = n;
        out[n] = name[n];
    }
    if (n == 0 || dot == 0)
        return PLATFORM_E_NAME;
    out[n] = '\0';
    if (dot < 0)
    {
        if (n + 5 > FILES_NAME_MAX)
            return PLATFORM_E_NAME;
        for (int i = 0; i < 5; ++i)
            out[n + i] = ext[i];
        return 0;
    }
    return files_kind(out) != FILES_OTHER ? 0 : FILES_E_KIND;
}

int files_exists(const char *name)
{
    int h = platform_file_open(name, PLATFORM_READ);
    if (h < 0)
        return 0;
    platform_file_close(h);
    return 1;
}

int files_save_fen(const char *name)
{
    char fen[ENGINE_FEN_MAX + 1];
    engine_get_fen(fen);
    int n = 0;
    while (fen[n])
        ++n;
    fen[n++] = '\n';
    int h = platform_file_open(name, PLATFORM_WRITE);
    if (h < 0)
        return h;
    int w = platform_file_write(h, fen, n);
    int c = platform_file_close(h);
    if (w < 0)
        return w;
    if (w < n)
        return PLATFORM_E_FULL;
    return c;
}

int files_load_fen(const char *name)
{
    char buf[256];
    int h = platform_file_open(name, PLATFORM_READ);
    if (h < 0)
        return h;
    int n = 0, r;
    while (n < (int) sizeof buf - 1 && (r = platform_file_read(h, buf + n, (int) sizeof buf - 1 - n)) > 0)
        n += r;
    platform_file_close(h);
    if (n == 0 && r < 0)
        return r;
    buf[n] = '\0';

    // The first line that is not blank
    char *line = buf;
    while (*line == ' ' || *line == '\t' || *line == '\r' || *line == '\n')
        ++line;
    char *end = line;
    while (*end && *end != '\r' && *end != '\n')
        ++end;
    *end = '\0';
    return *line && engine_set_fen(line, 0) == 0 ? 0 : FILES_E_FEN;
}

/***************************************************************
 * PGN
 ***************************************************************/
static char *put_text(char *p, const char *s)
{
    while (*s)
        *p++ = *s++;
    *p = '\0';
    return p;
}

// A number, with at least width digits.
static char *put_num(char *p, uint32_t v, int width)
{
    char d[12];
    int n = 0;
    do
        d[n++] = (char) ('0' + v % 10);
    while ((v /= 10) > 0 || n < width);
    while (n > 0)
        *p++ = d[--n];
    *p = '\0';
    return p;
}

// The date of a time, as YYYY.MM.DD (Howard Hinnant's days_from_civil,
// backwards), or ????.??.?? for -1.
static void put_date(char *p, long long t)
{
    if (t < 0)
    {
        put_text(p, "????.??.??");
        return;
    }
    long long z = t / 86400 + 719468;
    long long era = z / 146097;
    uint32_t doe = (uint32_t) (z - era * 146097);
    uint32_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    uint32_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    uint32_t mp = (5 * doy + 2) / 153;
    uint32_t d = doy - (153 * mp + 2) / 5 + 1;
    uint32_t m = mp < 10 ? mp + 3 : mp - 9;
    uint32_t y = (uint32_t) (yoe + era * 400) + (m <= 2);
    p = put_num(p, y, 4);
    *p++ = '.';
    p = put_num(p, m, 2);
    *p++ = '.';
    put_num(p, d, 2);
}

// The writer of a file, a line at a time.
#define LINE_MAX_PGN 79
typedef struct
{
    int  handle, err;
    int  len;
    char line[LINE_MAX_PGN + 2];
} writer_t;

static void w_bytes(writer_t *w, const char *s, int n)
{
    if (w->err || n == 0)
        return;
    int r = platform_file_write(w->handle, s, n);
    if (r < 0)
        w->err = r;
    else if (r < n)
        w->err = PLATFORM_E_FULL;
}

static void w_text(writer_t *w, const char *s)
{
    int n = 0;
    while (s[n])
        ++n;
    w_bytes(w, s, n);
}

static void w_flush(writer_t *w)
{
    if (w->len)
    {
        w->line[w->len++] = '\n';
        w_bytes(w, w->line, w->len);
        w->len = 0;
    }
}

// A word of the moves, after a space, or on the next line if it does
// not fit.
static void w_word(writer_t *w, const char *s)
{
    int n = 0;
    while (s[n])
        ++n;
    if (w->len && w->len + 1 + n > LINE_MAX_PGN)
        w_flush(w);
    if (w->len)
        w->line[w->len++] = ' ';
    for (int i = 0; i < n && w->len < LINE_MAX_PGN; ++i)
        w->line[w->len++] = s[i];
}

static void w_tag(writer_t *w, const char *tag, const char *value)
{
    w_text(w, "[");
    w_text(w, tag);
    w_text(w, " \"");
    for (const char *s = value; *s; ++s)
    {
        if (*s == '"' || *s == '\\')
            w_bytes(w, "\\", 1);
        w_bytes(w, s, 1);
    }
    w_text(w, "\"]\n");
}

int files_save_pgn(const char *name, const files_game_t *g, int append)
{
    writer_t w;
    w.err = w.len = 0;
    w.handle = platform_file_open(name, append ? PLATFORM_APPEND : PLATFORM_WRITE);
    if (w.handle < 0)
        return w.handle;

    char date[12];
    put_date(date, platform_time());
    w_tag(&w, "Event", "Casual game");
    w_tag(&w, "Site", "?");
    w_tag(&w, "Date", date);
    w_tag(&w, "Round", "-");
    w_tag(&w, "White", g->white);
    w_tag(&w, "Black", g->black);
    w_tag(&w, "Result", g->result);
    int standard = 1;
    for (const char *a = g->start_fen, *b = ENGINE_START_FEN; *a || *b; ++a, ++b)
        if (*a != *b)
        {
            standard = 0;
            break;
        }
    if (!standard)
    {
        w_tag(&w, "SetUp", "1");
        w_tag(&w, "FEN", g->start_fen);
    }
    if (g->termination)
        w_tag(&w, "Termination", g->termination);
    if (g->time_control)
        w_tag(&w, "TimeControl", g->time_control);
    w_text(&w, "\n");

    // The side to move and the move number of the first position: the
    // second and the sixth field of its FEN.
    const char *f = g->start_fen;
    int field = 0;
    int black = 0;
    uint32_t number = 0;
    for (; *f; ++f)
    {
        if (*f == ' ')
            ++field;
        else if (field == 1)
            black = *f == 'b';
        else if (field == 5 && *f >= '0' && *f <= '9')
            number = number * 10 + (uint32_t) (*f - '0');
    }
    if (number == 0)
        number = 1;

    char word[24];
    int numbered = 0;       // Whether black's move follows white's, and so needs no number
    for (int i = 0; i < g->n; ++i)
    {
        if (!black || !numbered)
        {
            char *p = put_num(word, number, 1);
            put_text(p, black ? "..." : ".");
            w_word(&w, word);
        }
        w_word(&w, g->san[i]);
        numbered = 1;
        if (g->clk)
        {
            uint32_t c = g->clk[i];
            char *p = put_num(put_text(word, "{ [%clk "), c / 3600, 1);
            *p++ = ':';
            p = put_num(p, c / 60 % 60, 2);
            *p++ = ':';
            p = put_num(p, c % 60, 2);
            put_text(p, "] }");
            w_word(&w, word);
            numbered = 0;   // After a comment, black's move has its number
        }
        if (black)
        {
            ++number;
            numbered = 0;
        }
        black = !black;
    }
    w_word(&w, g->result);
    w_flush(&w);
    w_text(&w, "\n");
    int c = platform_file_close(w.handle);
    return w.err ? w.err : c;
}

#define ERROR_MAX 64
static char buf[ERROR_MAX];

// Copies s to p, within buf, and returns the end.
static char *put_str(char *p, const char *s)
{
    while (*s && p < buf + ERROR_MAX - 1)
        *p++ = *s++;
    *p = '\0';
    return p;
}

const char *files_error(int err)
{
    switch (err)
    {
        case -1:                  return "No card in the slot.";
        case -6:                  return "The card is write-protected.";
        case -16: case -17:
        case -18: case -19:       return "The card has no FAT32.";
        case PLATFORM_E_NAME:     return "Not a valid name.";
        case PLATFORM_E_NOFILE:   return "No such file.";
        case -22:                 return "That is a folder.";
        case -23:                 return "Too many files open.";
        case -29:                 return "No folder NICE on the card.";
        case PLATFORM_E_FULL:     return "The card is full.";
        case -32:                 return "The file is read-only.";
        case PLATFORM_E_NOFILES:  return "No files on this machine.";
        case FILES_E_FEN:         return "The file has no valid FEN.";
        case FILES_E_KIND:        return "A name ends in .fen or .pgn.";
        case FILES_E_GAME:        return "Only positions load, from .fen files.";
        case PLATFORM_E_NOFOLDER:
        {
            const char *f = platform_folder();
            char *p = put_str(put_str(buf, "No folder "), f);
            int card = 1;
            for (const char *a = f, *b = "NICE/CHESS"; *a || *b; ++a, ++b)
                if (*a != *b)
                {
                    card = 0;
                    break;
                }
            put_str(p, card ? " on the card." : ".");
            return buf;
        }
        default:
        {
            // "File error 26."
            char digits[12];
            int n = 0;
            unsigned v = (unsigned) (err < 0 ? -err : err);
            do
                digits[n++] = (char) ('0' + v % 10);
            while ((v /= 10) > 0);
            char *p = put_str(buf, "File error ");
            while (n > 0)
                *p++ = digits[--n];
            put_str(p, ".");
            return buf;
        }
    }
}
