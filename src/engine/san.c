/***************************************************************
 * san.c: moves in standard algebraic notation (SAN), as PGN has
 * them: Nf3, exd5, O-O, e8=Q, Rad1, N1c3, Qh4xe1+, Qf7#.
 *
 * Copyright (c) 2026 Michael Jørgensen. MIT license (see LICENSE).
 ***************************************************************/

#include "internal.h"

static const char san_pieces[] = ".PNBRQK"; // By the piece of white

// The piece of a letter of SAN, or EM.
static int piece_of(char c)
{
    for (int p = WN; p <= WK; ++p)
        if (san_pieces[p] == c)
            return p;
    return EM;
}

/***************************************************************
 * engine_move_to_san
 * The piece, the file or the rank or both of the square it comes
 * from when another piece of the same kind can go to the same
 * square, x for a capture, the square, the piece of a promotion,
 * and + for a check, # for a mate.
 ***************************************************************/
void engine_move_to_san(move_t move, char *buf)
{
    char *p = buf;
    int from = move_from(move), to = move_to(move);
    int piece = for_side(move_piece(move), pos.side); // As white's
    move_t *list = move_stack + move_sp; // Free space, as nothing recurses
    assert(move_stack_room());

    if (move_kind(move) == MK_CASTLE)
    {
        *p++ = 'O'; *p++ = '-'; *p++ = 'O';
        if (file_of(to) == 2)
        {
            *p++ = '-'; *p++ = 'O';
        }
    }
    else
    {
        int capture = move_captured(move) != EM;
        if (piece == WP)
        {
            if (capture)
                *p++ = (char) ('a' + file_of(from));
        }
        else
        {
            *p++ = san_pieces[piece];
            int others = 0, same_file = 0, same_rank = 0;
            int n = gen_legal(list);
            for (int i = 0; i < n; ++i)
            {
                move_t m = list[i];
                if (move_to(m) != to || move_from(m) == from
                        || move_piece(m) != move_piece(move))
                    continue;
                others = 1;
                same_file |= file_of(move_from(m)) == file_of(from);
                same_rank |= rank_of(move_from(m)) == rank_of(from);
            }
            if (others && (!same_file || same_rank))
                *p++ = (char) ('a' + file_of(from));
            if (others && same_file)
                *p++ = (char) ('1' + rank_of(from));
        }
        if (capture)
            *p++ = 'x';
        *p++ = (char) ('a' + file_of(to));
        *p++ = (char) ('1' + rank_of(to));
        if (move_promoted(move) != EM)
        {
            *p++ = '=';
            *p++ = san_pieces[for_side(move_promoted(move), pos.side)];
        }
    }

    make_move(move);
    if (engine_in_check())
        *p++ = gen_legal(list) ? '+' : '#';
    undo_move();
    *p = '\0';
} // end of engine_move_to_san

/***************************************************************
 * engine_parse_san
 * Takes SAN as engine_move_to_san writes it, and also: 0-0 for
 * O-O, the square a piece comes from where it is not needed, as in
 * Ngf3 or e2e4, a capture without x, a - between the squares, a
 * promotion without =, and any of !?+# after the move. A pawn's
 * capture needs the file it comes from: xc3 and c3 are not bxc3.
 ***************************************************************/
move_t engine_parse_san(const char *s, const char **end)
{
    while (*s == ' ' || *s == '\t')
        s++;

    int piece = WP, castle = 0, to = 0, file = -1, rank = -1, promoted = EM;
    if ((s[0] == 'O' || s[0] == '0') && s[1] == '-' && s[2] == s[0])
    {
        castle = 6; // The file the king goes to
        s += 3;
        if (s[0] == '-' && s[1] == s[-1])
        {
            castle = 2;
            s += 2;
        }
    }
    else
    {
        if (piece_of(*s) != EM)
            piece = piece_of(*s++);

        // The files and the ranks, up to 4 of them: the square the
        // piece goes to is the last two.
        // An x, -, or : between them is skipped, but not after them.
        char c[4];
        int k = 0;
        for (const char *q = s;; q++)
        {
            if ((*q >= 'a' && *q <= 'h') || (*q >= '1' && *q <= '8'))
            {
                if (k == 4) return 0;
                c[k++] = *q;
                s = q + 1;
            }
            else if (*q != 'x' && *q != '-' && *q != ':')
                break;
        }
        if (k < 2 || c[k-2] < 'a' || c[k-1] > '8')
            return 0;
        to = square(c[k-2] - 'a', c[k-1] - '1');
        if (k == 4 && (c[0] < 'a' || c[1] > '8'))
            return 0;
        for (int i = 0; i < k - 2; ++i)
        {
            if (c[i] >= 'a')
                file = c[i] - 'a';
            else
                rank = c[i] - '1';
        }

        if (piece == WP)
        {
            const char *q = s + (*s == '=');
            int p = piece_of(*q);
            if (p != EM && p != WK)
            {
                promoted = p;
                s = q + 1;
            }
        }
    }
    while (*s == '+' || *s == '#' || *s == '!' || *s == '?')
        s++;

    // The one legal move that fits
    move_t *list = move_stack + move_sp; // Free space, as nothing recurses
    assert(move_stack_room());
    int n = gen_legal(list);
    move_t found = 0;
    for (int i = 0; i < n; ++i)
    {
        move_t m = list[i];
        int from = move_from(m);
        if (castle)
        {
            if (move_kind(m) != MK_CASTLE || file_of(move_to(m)) != castle)
                continue;
        }
        else if (for_side(move_piece(m), pos.side) != piece || move_to(m) != to
                || (file >= 0 && file_of(from) != file)
                || (rank >= 0 && rank_of(from) != rank)
                || (piece == WP && file < 0 && file_of(from) != file_of(move_to(m)))
                || for_side(move_promoted(m), pos.side) != promoted)
            continue;
        if (found)
            return 0; // More than one
        found = m;
    }
    if (found && end)
        *end = s;
    return found;
} // end of engine_parse_san
