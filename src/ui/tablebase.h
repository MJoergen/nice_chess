/***************************************************************
 * tablebase.h: the move of an endgame from Lichess's tablebase
 * (Syzygy, up to 7 pieces), over HTTPS (platform.h).
 *
 * A front end asks once for a move at the root, never in the search,
 * and searches as without it when there is no answer.
 *
 * Copyright (c) 2026 Michael Jørgensen. MIT license (see LICENSE).
 ***************************************************************/

#ifndef TABLEBASE_H
#define TABLEBASE_H

#include "../engine/engine.h"

// The least time, in milliseconds, that a front end should have on the
// engine's clock, or for a move of a fixed time, to ask: a lookup takes
// a second or two, and up to half a minute when the network fails.
#define TABLEBASE_MIN_CLOCK 60000
#define TABLEBASE_MIN_MOVE   3000

// Whether tablebase_move would ask for the engine's position: there is
// HTTPS on this machine, the game goes on, the position has 3 to 7
// pieces and no castling rights, and no lookup failed in the last
// minute.
int tablebase_ready(void);

// Asks for the engine's position, and returns the best move, or 0 if
// there is none. It waits for the answer.
move_t tablebase_move(void);

// What the last tablebase_move found, "win, DTZ 9", for the side to
// move, or why it has no move, such as "the clock is not set": at most
// 24 characters.
const char *tablebase_text(void);

#endif // TABLEBASE_H
