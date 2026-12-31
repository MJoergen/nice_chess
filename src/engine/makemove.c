/***************************************************************
 * makemove.c: making and taking back moves.
 *
 * make_move keeps the evaluation's sums, the king squares, and
 * the Zobrist key up to date as it goes. undo_move restores the state, the
 * sums and the key from the history, and reverses the rest.
 *
 * Copyright (c) 2026 Michael Jørgensen. MIT license (see LICENSE).
 ***************************************************************/

#include "internal.h"

// The castling rights that remain after a move from or to a square.
static int32_t castle_keep(int sq)
{
    switch (sq)
    {
        case A1 : return ~CASTLE_WQ;
        case E1 : return ~(CASTLE_WK | CASTLE_WQ);
        case H1 : return ~CASTLE_WK;
        case A8 : return ~CASTLE_BQ;
        case E8 : return ~(CASTLE_BK | CASTLE_BQ);
        case H8 : return ~CASTLE_BK;
        default : return ~0;
    }
}

static inline uint32_t zob(int piece, int sq)
{
    return zob_piece[piece + 6][sq64[sq]];
}

static inline int32_t pv(int piece, int sq)
{
    return psqt[piece + 6][sq64[sq]];
}

// The change that a move makes to pos.psqt. side is the side that
// moves.
static int32_t psqt_delta(move_t m, int side)
{
    int from     = move_from(m);
    int to       = move_to(m);
    int piece    = move_piece(m);
    int captured = move_captured(m);
    int promoted = move_promoted(m);
    int kind     = move_kind(m);

    int32_t d = pv((promoted != EM) ? promoted : piece, to) - pv(piece, from);
    if (captured != EM)
        d -= pv(captured, (kind == MK_EP) ? to - N*side : to);
    if (kind == MK_CASTLE)
    {
        int rook = side*WR;
        d += (to > from) ? pv(rook, to - 1) - pv(rook, to + 1)
                         : pv(rook, to + 1) - pv(rook, to - 2);
    }
    return d;
}

// The change that a move makes to pos.phase.
static int phase_delta(move_t m)
{
    int d = -phase_value[move_captured(m) + 6];
    int promoted = move_promoted(m);
    if (promoted != EM)
        d += phase_value[promoted + 6];
    return d;
}

/***************************************************************
 * make_move
 * Makes a pseudo-legal move. The caller checks move_was_legal.
 ***************************************************************/
void make_move(move_t m)
{
    int from     = move_from(m);
    int to       = move_to(m);
    int piece    = move_piece(m);
    int captured = move_captured(m);
    int promoted = move_promoted(m);
    int kind     = move_kind(m);
    uint32_t h   = pos.hash;

    assert(pos.ply < MAX_HISTORY);
    history_t *hs = &hist[pos.ply++];
    hs->move  = m;
    hs->state = pos.castle | pos.ep << 4 | pos.halfmove << 11;
    hs->hash  = h;
    hs->psqt  = pos.psqt;

    int us = pos.side > 0;
    int slot = 0;
    if (captured != EM)
    {
        int csq = (kind == MK_EP) ? to + for_side(S, pos.side) : to;
        slot = pos.index[csq];
        pos.pieces[!us][slot] = 0;
        pos.board[csq] = EM;
        h ^= zob(captured, csq);
    }
    hs->rest = slot | pos.phase << 4;

    int arrives = (promoted != EM) ? promoted : piece;
    pos.board[from] = EM;
    pos.board[to]   = arrives;
    pos.index[to]   = pos.index[from];
    pos.pieces[us][pos.index[to]] = to;
    h ^= zob(piece, from) ^ zob(arrives, to);

    if (kind == MK_CASTLE)
    {
        int rook = pos.side*WR;
        int rfrom = (to > from) ? to + 1 : to - 2;
        int rto   = (to > from) ? to - 1 : to + 1;
        pos.board[rfrom] = EM;
        pos.board[rto]   = rook;
        pos.index[rto]   = pos.index[rfrom];
        pos.pieces[us][pos.index[rto]] = rto;
        h ^= zob(rook, rfrom) ^ zob(rook, rto);
    }

    if (piece == WK) pos.king[1] = to;
    if (piece == BK) pos.king[0] = to;

    pos.psqt  += psqt_delta(m, pos.side);
    pos.phase += phase_delta(m);

    h ^= zob_castle[pos.castle];
    pos.castle &= castle_keep(from) & castle_keep(to);
    h ^= zob_castle[pos.castle];

    if (pos.ep)
        h ^= zob_ep[file_of(pos.ep)];
    pos.ep = 0;
    if (kind == MK_DOUBLE)
    {
        pos.ep = (from + to) / 2;
        h ^= zob_ep[file_of(pos.ep)];
    }

    if (captured != EM || piece == WP || piece == BP)
        pos.halfmove = 0;
    else
        pos.halfmove++;

    if (pos.side < 0)
        pos.fullmove++;
    pos.side = -pos.side;
    h ^= zob_side;
    pos.hash = h;
} // end of make_move

/***************************************************************
 * undo_move
 * Takes back the last move made.
 ***************************************************************/
void undo_move(void)
{
    assert(pos.ply > 0);
    history_t *hs = &hist[--pos.ply];
    move_t m = hs->move;
    int from     = move_from(m);
    int to       = move_to(m);
    int piece    = move_piece(m);
    int captured = move_captured(m);
    int kind     = move_kind(m);

    pos.side = -pos.side;
    if (pos.side < 0)
        pos.fullmove--;

    int us = pos.side > 0;
    pos.board[from] = piece;
    pos.board[to]   = EM;
    pos.index[from] = pos.index[to];
    pos.pieces[us][pos.index[from]] = from;
    if (captured != EM)
    {
        int csq = (kind == MK_EP) ? to + for_side(S, pos.side) : to;
        int slot = hs->rest & 0xF;
        pos.pieces[!us][slot] = csq;
        pos.index[csq] = slot;
        pos.board[csq] = captured;
    }

    if (kind == MK_CASTLE)
    {
        int rfrom = (to > from) ? to + 1 : to - 2;
        int rto   = (to > from) ? to - 1 : to + 1;
        pos.board[rto]   = EM;
        pos.board[rfrom] = pos.side*WR;
        pos.index[rfrom] = pos.index[rto];
        pos.pieces[us][pos.index[rfrom]] = rfrom;
    }

    if (piece == WK) pos.king[1] = from;
    if (piece == BK) pos.king[0] = from;

    pos.psqt     = hs->psqt;
    pos.phase    = hs->rest >> 4;
    pos.castle   = hs->state & 0xF;
    pos.ep       = (hs->state >> 4) & 0x7F;
    pos.halfmove = hs->state >> 11;
    pos.hash     = hs->hash;
} // end of undo_move

/***************************************************************
 * make_null_move
 * Passes the move to the other side, for the search's null move.
 * It is in the history as move 0. The 50-move count starts again,
 * so that no repetition is looked for across it.
 ***************************************************************/
void make_null_move(void)
{
    assert(pos.ply < MAX_HISTORY);
    history_t *hs = &hist[pos.ply++];
    hs->move  = 0;
    hs->state = pos.castle | pos.ep << 4 | pos.halfmove << 11;
    hs->hash  = pos.hash;

    if (pos.ep)
        pos.hash ^= zob_ep[file_of(pos.ep)];
    pos.ep = 0;
    pos.halfmove = 0;
    pos.side = -pos.side;
    pos.hash ^= zob_side;
} // end of make_null_move

/***************************************************************
 * undo_null_move
 * Takes back make_null_move.
 ***************************************************************/
void undo_null_move(void)
{
    assert(pos.ply > 0 && hist[pos.ply - 1].move == 0);
    history_t *hs = &hist[--pos.ply];
    pos.side     = -pos.side;
    pos.ep       = (hs->state >> 4) & 0x7F;
    pos.halfmove = hs->state >> 11;
    pos.hash     = hs->hash;
} // end of undo_null_move

/***************************************************************
 * line_attacked
 * True if the first piece on the line from the king on k through sq
 * is a slider of the side e that attacks along it; false if k and
 * sq are not on one line. The king is not next to a king.
 ***************************************************************/
static int line_attacked(int k, int sq, int e)
{
    const int d = line_dir[sq - k + LINE_MAX];
    if (d == 0)
        return 0;
    const int32_t *q = &pos.board[k];
    int p;
    do
        p = *(q += d);
    while (p == EM);
    p = for_side(p, e);
    return p == WQ || p == ((d == N || d == S || d == E || d == W) ? WR : WB);
} // end of line_attacked

/***************************************************************
 * move_was_legal
 * After make_move: true if the king of the side that moved is not
 * attacked. was_in_check: that side was in check before the move.
 * If it was not, only the line that the piece left can attack the
 * king, unless the king moved, or a pawn was captured en passant.
 ***************************************************************/
int move_was_legal(int was_in_check)
{
    const move_t m = hist[pos.ply - 1].move;
    const int k = king_of(-pos.side);
    if (was_in_check || move_to(m) == k || move_kind(m) == MK_EP)
        return !is_attacked(k, -pos.side);
    int ok = !line_attacked(k, move_from(m), pos.side);
#ifdef CHECK_STATE
    assert(ok == !is_attacked(k, -pos.side));
#endif
    return ok;
} // end of move_was_legal

/***************************************************************
 * move_gave_check
 * After a legal move, or a null move out of check: true if the side
 * to move is in check. As it was not before the move, only the piece
 * that moved, or a slider behind it, can give the check.
 ***************************************************************/
int move_gave_check(void)
{
    assert(pos.ply > 0);
    const move_t m = hist[pos.ply - 1].move;
    const int k = king_of(pos.side);
    const int e = -pos.side;
    int check;
    if (m == 0)
        check = 0;
    else if (move_kind(m) == MK_EP || move_kind(m) == MK_CASTLE)
        check = is_attacked(k, pos.side);
    else
    {
        const int to = move_to(m);
        const int p = for_side(pos.board[to], e);
        const int d = for_side(k - to, e); // From the piece to the king
        if (p == WP)
            check = d == NE || d == NW;
        else if (p == WN)
            check = d == 21 || d == 19 || d == 12 || d == 8
                 || d == -21 || d == -19 || d == -12 || d == -8;
        else
            check = line_attacked(k, to, e);
        check = check || line_attacked(k, move_from(m), e);
    }
#ifdef CHECK_STATE
    assert(!check == !is_attacked(k, pos.side));
#endif
    return check;
} // end of move_gave_check
