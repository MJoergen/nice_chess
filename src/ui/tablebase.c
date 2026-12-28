/***************************************************************
 * tablebase.c: the move of an endgame from Lichess's tablebase.
 *
 * The API (https://github.com/lichess-org/lila-tablebase):
 *
 *     GET /standard?fen=8/8/8/8/8/4k3/4P3/4K3_w_-_-_0_1
 *
 * gives a JSON object with the category of the position, such as "win"
 * or "blessed-loss", for the side to move, its dtz, the plies to the
 * next capture or move of a pawn, and moves, an array of every legal
 * move, the best first, each with its uci. The reply is a few K, up to
 * some 20K, so it is read as it comes, and no more than up to the first
 * move's uci. No User-Agent is sent, as the API needs none.
 *
 * The request is of HTTP/1.0, whose reply comes as it is, where one of
 * HTTP/1.1 may come in chunks.
 *
 * After a lookup that fails there is none for a minute, which is what
 * the API asks for after HTTP 429, and which keeps a network that does
 * not answer from costing its wait at every move.
 *
 * Copyright (c) 2026 Michael Jørgensen. MIT license (see LICENSE).
 ***************************************************************/

#include "../platform/platform.h"
#include "tablebase.h"

static const char host[] = "tablebase.lichess.ovh";

#define MIN_PIECES 3               // Two kings are a draw with no lookup
#define MAX_PIECES 7
#define PAUSE_SECONDS 60

static int      paused;            // The last lookup failed,
static uint32_t paused_at;         // at this platform_micros
static char     text[25];          // tablebase_text

/***************************************************************
 * The reply, a byte at a time
 ***************************************************************/
#define TOKEN_MAX 16               // Longer than each key and value used

static struct
{
    int  pos;                      // Of the status line, "HTTP/1.1 200 OK"
    int  status;
    int  newline;                  // The last byte of the headers ended a line
    int  body;                     // The headers are over
    // JSON: the depth of the objects and arrays, the string being read,
    // and the last string or word, which is a key once its : comes.
    int  depth, in_string, escaped, too_long;
    int  token_len;
    char token[TOKEN_MAX];
    char key[TOKEN_MAX];
    // What was found
    char category[TOKEN_MAX];
    char uci[TOKEN_MAX];
    char dtz[TOKEN_MAX];
} in;

static int same(const char *a, const char *b)
{
    while (*a && *a == *b)
        ++a, ++b;
    return *a == *b;
}

// Appends s to buf, up to its end, and returns the new end of the text.
static char *append(char *p, const char *end, const char *s)
{
    while (*s && p < end - 1)
        *p++ = *s++;
    *p = '\0';
    return p;
}

static void token_clear(void)
{
    in.token_len = 0;
    in.token[0] = '\0';
    in.too_long = 0;
}

static void token_add(char c)
{
    if (in.token_len == TOKEN_MAX - 1)
    {
        in.too_long = 1;
        return;
    }
    in.token[in.token_len++] = c;
    in.token[in.token_len] = '\0';
}

// The end of a value: kept, if it is one that is asked for. A token that
// does not fit is none of them.
static void value_end(void)
{
    char *to = 0;
    if (in.depth == 1 && same(in.key, "category"))
        to = in.category;
    else if (in.depth == 1 && same(in.key, "dtz"))
        to = in.dtz;
    else if (in.depth == 3 && !in.uci[0] && same(in.key, "uci"))
        to = in.uci; // Of the first object of the array moves
    if (to && !in.too_long)
        append(to, to + TOKEN_MAX, in.token);
    in.key[0] = '\0';
    token_clear();
}

static void json_byte(char c)
{
    if (in.in_string)
    {
        if (in.escaped)
            in.escaped = 0;
        else if (c == '\\')
        {
            in.escaped = 1;
            return;
        }
        else if (c == '"')
        {
            in.in_string = 0;
            return;
        }
        token_add(c);
        return;
    }
    switch (c)
    {
        case '"':
            in.in_string = 1;
            token_clear();
            break;
        case ':':
            in.key[0] = '\0';
            if (!in.too_long)
                append(in.key, in.key + TOKEN_MAX, in.token);
            token_clear();
            break;
        case '{': case '[':
            ++in.depth;
            in.key[0] = '\0';
            token_clear();
            break;
        case '}': case ']':
            value_end();
            --in.depth;
            break;
        case ',':
            value_end();
            break;
        case ' ': case '\t': case '\r': case '\n':
            break;
        default:
            token_add(c);          // A number, true, false, or null
            break;
    }
}

// Takes the bytes of the reply. Returns 1 once it has what it needs, or
// the status is not 200.
static int take(const char *buf, int n)
{
    for (int i = 0; i < n; ++i)
    {
        char c = buf[i];
        if (in.body)
        {
            json_byte(c);
            if (in.category[0] && in.uci[0])
                return 1;
            continue;
        }
        // The status is the characters 9 to 11 of the first line.
        if (in.pos >= 9 && in.pos < 12)
            in.status = c >= '0' && c <= '9' ? in.status * 10 + c - '0' : 1000;
        if (in.pos < 12 && ++in.pos == 12 && in.status != 200)
            return 1;
        // The headers end at an empty line.
        if (c == '\n')
        {
            in.body = in.newline;
            in.newline = 1;
        }
        else if (c != '\r')
            in.newline = 0;
    }
    return 0;
}

/***************************************************************
 * The text of the result
 ***************************************************************/
static void set_text(const char *a, const char *b, const char *c)
{
    const char *end = text + sizeof text;
    append(append(append(text, end, a), end, b), end, c);
}

// a, and the number n.
static void set_text_number(const char *a, int n)
{
    char buf[12];
    char *p = buf + sizeof buf;
    unsigned u = n < 0 ? 0u - (unsigned) n : (unsigned) n;
    *--p = '\0';
    do
        *--p = (char) ('0' + u % 10);
    while ((u /= 10) != 0);
    if (n < 0)
        *--p = '-';
    set_text(a, p, "");
}

static move_t fail(void)
{
    paused = 1;
    paused_at = platform_micros();
    return 0;
}

/***************************************************************
 * The interface
 ***************************************************************/
// Writes the position as FEN to fen, at least ENGINE_FEN_MAX bytes, and
// returns whether the tablebase may have it.
static int covered(char *fen)
{
    engine_get_fen(fen);
    int pieces = 0;
    const char *p = fen;
    for (; *p && *p != ' '; ++p)
        pieces += (*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z');
    // " w -": the side to move, and no castling rights
    return pieces >= MIN_PIECES && pieces <= MAX_PIECES && p[0] && p[1] && p[2] && p[3] == '-';
}

int tablebase_ready(void)
{
    char fen[ENGINE_FEN_MAX];
    if (paused && platform_micros() - paused_at < PAUSE_SECONDS * platform_clock_second())
        return 0;
    paused = 0;
    return covered(fen) && platform_https_there() && engine_result() == ENGINE_PLAYING;
}

move_t tablebase_move(void)
{
    static char request[256];
    char fen[ENGINE_FEN_MAX];
    if (!covered(fen))
    {
        set_text("not a position of it", "", "");
        return 0;
    }
    for (char *p = fen; *p; ++p)
        if (*p == ' ')
            *p = '_';
    const char *end = request + sizeof request;
    char *p = append(request, end, "GET /standard?fen=");
    p = append(p, end, fen);
    p = append(p, end, " HTTP/1.0\r\nHost: ");
    p = append(p, end, host);
    p = append(p, end, "\r\nConnection: close\r\n\r\n");

    char *z = (char *) &in;
    for (unsigned i = 0; i < sizeof in; ++i)
        z[i] = 0;
    int r = platform_https(host, request, (int) (p - request), take);
    if (r < 0)
    {
        switch (r)
        {
            case PLATFORM_E_NOIP:    set_text("no IP address", "", ""); break;
            case PLATFORM_E_NODHCP:  set_text("no DHCP server", "", ""); break;
            case PLATFORM_E_NODNS:   set_text("no DNS server", "", ""); break;
            case PLATFORM_E_TIMEOUT: set_text("no answer in time", "", ""); break;
            case PLATFORM_E_NOCLOCK: set_text("the clock is not set", "", ""); break;
            case PLATFORM_E_NOHTTPS: set_text("no HTTPS here", "", ""); break;
            default:                 set_text_number("error ", r); break;
        }
        return fail();
    }
    if (in.pos == 12 && in.status != 200 && in.status < 1000)
    {
        set_text_number("HTTP ", in.status);
        return fail();
    }
    // Only a legal move is played, and only a name goes to the screen.
    const char *rest = "?";
    move_t m = in.uci[0] ? engine_parse_move(in.uci, &rest) : 0;
    int good = m && !*rest && in.category[0];
    for (const char *c = in.category; *c; ++c)
        good = good && ((*c >= 'a' && *c <= 'z') || *c == '-');
    if (!good)
    {
        set_text("a bad reply", "", "");
        return fail();
    }
    if (same(in.category, "unknown"))
    {
        // It has the moves, but not which is best.
        set_text("not in it", "", "");
        return 0;
    }
    int number = in.dtz[0] != '\0';
    for (const char *c = in.dtz; *c; ++c)
        number = number && ((*c >= '0' && *c <= '9') || (*c == '-' && c == in.dtz));
    set_text(in.category, number ? ", DTZ " : "", number ? in.dtz : "");
    return m;
}

const char *tablebase_text(void)
{
    return text;
}
