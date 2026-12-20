/***************************************************************
 * sansuite.c: tests moves in SAN (engine_move_to_san and
 * engine_parse_san), with lines read from the console.
 *
 * A line of a perft suite, a FEN and then ";D1 N1 ...", is a round
 * trip: every legal move of the position, and of the positions after
 * them, to the depth of the first argument on the host (2 if none),
 * or SAN_MAX_DEPTH, is written in SAN, which must be shorter than
 * ENGINE_SAN_MAX and parse back, whole, as the same move. So no two
 * moves of a position have the same SAN.
 *
 * Any other line is a FEN and then checks, each after a ';':
 *   out MOVE SAN   the move, in coordinate notation, is SAN, which
 *                  parses back as the move
 *   in TEXT MOVE   TEXT parses as the move, or as none for "none";
 *                  MOVE+REST if the parse ends before REST
 *
 * It prints a line for each check that fails, and a summary. main
 * returns the number of failures.
 *
 * Copyright (c) 2026 Michael Jørgensen. MIT license (see LICENSE).
 ***************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/engine/engine.h"

#ifndef SAN_MAX_DEPTH
#define SAN_MAX_DEPTH 2
#endif

static int line_no, failed, checks;
static unsigned long trips;

static void fail(const char *what, const char *a, const char *b)
{
    printf("line %d: %s %s, got %s\n", line_no, what, a, b);
    failed++;
}

// The round trip of every move to the depth.
static void round_trip(int depth)
{
    move_t moves[ENGINE_MAX_MOVES];
    int n = engine_legal_moves(moves);
    for (int i = 0; i < n; ++i)
    {
        char san[32], coord[8], fen[ENGINE_FEN_MAX];
        memset(san, 0, sizeof(san));
        engine_move_to_san(moves[i], san);
        trips++;
        const char *end = 0;
        move_t back = engine_parse_san(san, &end);
        if (strlen(san) >= ENGINE_SAN_MAX || back != moves[i] || *end != '\0')
        {
            engine_move_to_str(moves[i], coord);
            engine_get_fen(fen);
            printf("line %d: %s in %s: SAN %s does not parse back\n", line_no, coord, fen, san);
            failed++;
            return;
        }
        if (depth > 1)
        {
            engine_make_move(moves[i]);
            round_trip(depth - 1);
            engine_undo();
        }
    }
}

// The text up to the next space or the end, into buf.
static const char *word(const char *p, char *buf, size_t size)
{
    size_t n = 0;
    while (*p == ' ')
        p++;
    while (*p && *p != ' ' && *p != ';' && n + 1 < size)
        buf[n++] = *p++;
    buf[n] = '\0';
    return p;
}

static void check(const char *p)
{
    char kind[8], a[32], b[32], got[32];
    p = word(p, kind, sizeof(kind));
    p = word(p, a, sizeof(a));
    word(p, b, sizeof(b));
    checks++;
    if (strcmp(kind, "out") == 0)
    {
        move_t m = engine_parse_move(a, 0);
        if (!m)
        {
            fail("not a legal move:", a, "none");
            return;
        }
        engine_move_to_san(m, got);
        if (strcmp(got, b) != 0)
            fail(a, "should be", got);
        else if (engine_parse_san(got, 0) != m)
            fail(got, "does not parse back as", a);
    }
    else if (strcmp(kind, "in") == 0)
    {
        const char *end = 0;
        move_t m = engine_parse_san(a, &end);
        strcpy(got, "none");
        if (m)
            engine_move_to_str(m, got);
        if (m && *end != '\0')
            snprintf(got + strlen(got), sizeof(got) - strlen(got), "+%s", end);
        if (strcmp(got, b) != 0)
        {
            char what[64];
            snprintf(what, sizeof(what), "%s should be", a);
            fail(what, b, got);
        }
    }
    else
        fail("unknown check", kind, "-");
}

int main(int argc, char **argv)
{
    int max_depth = (argc > 1) ? atoi(argv[1]) : SAN_MAX_DEPTH;
    int positions = 0;
    char line[512];

    while (fgets(line, sizeof(line), stdin) != NULL)
    {
        line_no++;
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0' || line[0] == '#')
            continue;

        const char *p;
        if (engine_set_fen(line, &p))
        {
            printf("line %d: invalid FEN\n", line_no);
            failed++;
            continue;
        }
        positions++;

        if (strstr(p, ";D"))
        {
            round_trip(max_depth);
            continue;
        }
        while ((p = strchr(p, ';')) != NULL)
            check(++p);
    }

    printf("SAN suite: %d positions, %d checks, %lu round trips, %d failed\n",
            positions, checks, trips, failed);
    return failed;
}
