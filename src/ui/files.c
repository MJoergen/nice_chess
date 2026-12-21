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

uint32_t files_first_move(const char *fen, int *black)
{
    // The second and the sixth field of the FEN
    int field = 0;
    uint32_t number = 0;
    *black = 0;
    for (const char *f = fen; *f; ++f)
    {
        if (*f == ' ')
            ++field;
        else if (field == 1)
            *black = *f == 'b';
        else if (field == 5 && *f >= '0' && *f <= '9')
            number = number * 10 + (uint32_t) (*f - '0');
    }
    return number ? number : 1;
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

    int black;
    uint32_t number = files_first_move(g->start_fen, &black);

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

/***************************************************************
 * Loading a game
 ***************************************************************/
typedef struct
{
    int  handle, err;
    int  n, i;
    char buf[256];
} reader_t;

// The next byte of the file, or -1 at its end or at an error.
static int r_get(reader_t *r)
{
    if (r->i == r->n)
    {
        if (r->err)
            return -1;
        int n = platform_file_read(r->handle, r->buf, (int) sizeof r->buf);
        if (n <= 0)
        {
            r->err = n < 0 ? n : 1;  // 1: the end
            return -1;
        }
        r->n = n;
        r->i = 0;
    }
    return (unsigned char) r->buf[r->i++];
}

static int is_space(int c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

// Skips to the end of the line, and returns the byte after it.
static int skip_line(reader_t *r)
{
    int c;
    while ((c = r_get(r)) != -1 && c != '\n')
        ;
    return c == -1 ? -1 : r_get(r);
}

// Reads a tag, after its [: its name, and its value, to value, of
// size bytes. Sets *is_tag if it has both: text in brackets is no tag.
// Returns the byte after the ].
static int read_tag(reader_t *r, char *name, int name_size, char *value, int size, int *is_tag)
{
    int c, n = 0;
    while ((c = r_get(r)) != -1 && is_space(c))
        ;
    for (; c != -1 && !is_space(c) && c != '"' && c != ']'; c = r_get(r))
        if (n + 1 < name_size)
            name[n++] = (char) c;
    name[n] = '\0';
    n = 0;
    while (c != -1 && c != '"' && c != ']')
        c = r_get(r);
    if (c == '"' && name[0])
        *is_tag = 1;
    if (c == '"')
        while ((c = r_get(r)) != -1 && c != '"')
        {
            if (c == '\\' && (c = r_get(r)) == -1)
                break;
            if (n + 1 < size)
                value[n++] = (char) c;
        }
    value[n] = '\0';
    while (c != -1 && c != ']' && c != '\n')
        c = r_get(r);
    return c == -1 ? -1 : r_get(r);
}

static int same_text(const char *a, const char *b)
{
    while (*a && *a == *b)
        ++a, ++b;
    return *a == *b;
}

// Whether a word is a move number: digits, then dots, or a dot.
static int number_end(const char *w)
{
    int i = 0;
    while (w[i] >= '0' && w[i] <= '9')
        ++i;
    if (i == 0 && w[0] != '.')
        return 0;
    int j = i;
    while (w[j] == '.')
        ++j;
    return j > i ? j : 0;
}

// Whether a word is a legal move of the opening position: then that
// position is set, or else the game is as it was.
static int opens_game(const char *word)
{
    static move_t moves[ENGINE_MAX_GAME];
    char first[ENGINE_FEN_MAX];
    engine_start_fen(first);
    int n = engine_game_moves(moves);
    engine_set_fen(ENGINE_START_FEN, 0);
    const char *end;
    if (engine_parse_san(word, &end) && *end == '\0')
        return 1;
    engine_set_fen(first, 0);
    for (int i = 0; i < n; ++i)
        engine_make_move(moves[i]);
    return 0;
}

int files_load_pgn(const char *name, files_pgn_t *info)
{
    reader_t r;
    r.err = r.n = r.i = 0;
    info->plies = info->stop = 0;
    info->word[0] = '\0';
    r.handle = platform_file_open(name, PLATFORM_READ);
    if (r.handle < 0)
        return r.handle;

    char fen[ENGINE_FEN_MAX + 8];
    char tag[16];
    int have_tags = 0, set = 0, depth = 0, line_start = 1;
    fen[0] = '\0';
    int c = r_get(&r);
    if (c == 0xEF && r_get(&r) == 0xBB && r_get(&r) == 0xBF)
        c = r_get(&r);          // A UTF-8 byte order mark, which some editors write
    while (c != -1)
    {
        if (line_start && c == '%')
        {
            c = skip_line(&r);
            continue;
        }
        line_start = c == '\n';
        if (c == '{')
        {
            while ((c = r_get(&r)) != -1 && c != '}')
                ;
            c = r_get(&r);
            continue;
        }
        if (c == ';')
        {
            c = skip_line(&r);
            line_start = 1;
            continue;
        }
        if (c == '(' || c == ')')
        {
            depth += c == '(' ? 1 : depth > 0 ? -1 : 0;
            c = r_get(&r);
            continue;
        }
        if (c == '[' && depth == 0)
        {
            if (set)
                break;          // The tags of the next game
            char value[ENGINE_FEN_MAX + 8];
            c = read_tag(&r, tag, (int) sizeof tag, value, (int) sizeof value, &have_tags);
            line_start = 1;
            if (same_text(tag, "FEN"))
                for (int i = 0; (fen[i] = value[i]) != '\0'; ++i)
                    ;
            continue;
        }
        if (is_space(c) || depth > 0)
        {
            c = r_get(&r);
            continue;
        }

        // A word of the moves
        char w[24];
        int n = 0;
        for (; c != -1 && !is_space(c) && c != '{' && c != '(' && c != ')' && c != ';'
               && c != '[' && c != '}' && (c != '$' || n == 0); c = r_get(&r))
            if (n + 1 < (int) sizeof w)
                w[n++] = (char) c;
        w[n] = '\0';
        if (n == 0)
        {
            c = r_get(&r);      // A stray }
            continue;
        }
        if (w[0] == '$' || w[0] == '!' || w[0] == '?')
            continue;           // A NAG, which may follow a move with no space, or a mark of its own
        if (!set && have_tags)
        {
            if (engine_set_fen(fen[0] ? fen : ENGINE_START_FEN, 0))
            {
                platform_file_close(r.handle);
                return FILES_E_FEN;
            }
            set = 1;
        }
        const char *m = w + number_end(w);
        if (*m == '\0')
            continue;           // A move number alone
        if (same_text(m, "1-0") || same_text(m, "0-1") || same_text(m, "1/2-1/2") || same_text(m, "*"))
            break;              // The result ends the game
        if (!set && !opens_game(m))
            break;              // No tags and no move: the file has no game
        set = 1;
        const char *end;
        move_t mv = engine_parse_san(m, &end);
        if (!mv || *end != '\0')
        {
            info->stop = FILES_E_MOVE;
            int i = 0;
            for (; m[i] && i + 1 < (int) sizeof info->word; ++i)    // Only text, for the messages
                info->word[i] = (unsigned char) m[i] >= ' ' && (unsigned char) m[i] < 0x7F ? m[i] : '?';
            info->word[i] = '\0';
            break;
        }
        if (engine_make_move(mv))
        {
            info->stop = FILES_E_LONG;
            break;
        }
        ++info->plies;
    }
    int err = r.err < 0 ? r.err : 0;
    platform_file_close(r.handle);
    if (!set)
    {
        if (err)
            return err;
        if (!have_tags)
            return FILES_E_NOGAME;
        if (engine_set_fen(fen[0] ? fen : ENGINE_START_FEN, 0))
            return FILES_E_FEN;
    }
    else if (err && !info->stop)
        info->stop = err;
    return 0;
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
        case FILES_E_NOGAME:      return "The file has no game.";
        case FILES_E_MOVE:        return "A move is not legal.";
        case FILES_E_LONG:        return "The game is too long.";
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
