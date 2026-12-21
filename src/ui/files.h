/***************************************************************
 * files.h: positions and games in files, for the front ends: a FEN, or
 * a game as PGN, in a file of the platform's folder (platform.h), and
 * the texts of the errors.
 *
 * Copyright (c) 2026 Michael Jørgensen. MIT license (see LICENSE).
 ***************************************************************/

#ifndef FILES_H
#define FILES_H

#include <stdint.h>
#include "../engine/engine.h"

// The longest name of a file, with its extension and the final zero.
#define FILES_NAME_MAX 40

// A file that holds no valid FEN, after the platform's errors.
#define FILES_E_FEN (-102)
// A name that ends in neither .fen nor .pgn.
#define FILES_E_KIND (-103)
// A file with no game in it.
#define FILES_E_NOGAME (-104)
// The reasons a load of a game stops early (files_pgn_t's stop).
#define FILES_E_MOVE (-105)  // A move that is not legal, or no move
#define FILES_E_LONG (-106)  // The game is longer than the history holds

// The kinds of files, by their extension, in either case.
enum { FILES_OTHER, FILES_FEN, FILES_PGN };
int files_kind(const char *name);

// The name of a file: name, with ext (".fen" or ".pgn") added when it
// has no extension, to out, of FILES_NAME_MAX bytes. Returns 0, or
// FILES_E_KIND for an extension other than .fen and .pgn, or
// PLATFORM_E_NAME for a name that is empty or too long.
int files_name(const char *name, const char *ext, char *out);

// Whether the file is there.
int files_exists(const char *name);

// Writes the engine's position as FEN, and a newline, to the file,
// made or replaced. Returns 0, or an error.
int files_save_fen(const char *name);

// Sets the engine's position from the first line of the file that is
// not blank (engine_set_fen). Returns 0, or an error: FILES_E_FEN if
// the line is no valid FEN, and then the position is as it was.
int files_load_fen(const char *name);

// A game, for files_save_pgn.
typedef struct
{
    const char *white, *black;    // The names of the players
    const char *result;           // "1-0", "0-1", "1/2-1/2", or "*"
    const char *termination;      // A Termination tag, as "time forfeit", or 0
    const char *time_control;     // A TimeControl tag, as "300+3", or 0
    const char *start_fen;        // The first position (engine_start_fen)
    const char (*san)[ENGINE_SAN_MAX]; // The moves, in SAN
    const uint32_t *clk;          // The seconds on the clock of the side
                                  // that moved, after each move, or 0
    int n;                        // The number of moves
} files_game_t;

// The move number of a FEN, and whether black is to move, to *black.
uint32_t files_first_move(const char *fen, int *black);

// Writes the game as PGN: the Seven Tag Roster, with Event "Casual
// game", the date of platform_time, or ????.??.?? without one, and Round
// "-"; then SetUp and FEN if the game did not start from the opening
// position, Termination, and TimeControl; then the moves, with the clock
// as a comment [%clk H:MM:SS] after each, in lines of at most 79
// characters, and a blank line. The file is made or replaced, or with
// append, the game is added at its end. Returns 0, or an error.
int files_save_pgn(const char *name, const files_game_t *g, int append);

// What files_load_pgn loaded.
typedef struct
{
    int  plies;       // The moves made
    int  stop;        // 0 if the whole game, or why the load stopped:
                      // FILES_E_MOVE, FILES_E_LONG, or an error of the file
    char word[16];    // Of FILES_E_MOVE: the word that is no legal move
} files_pgn_t;

// Loads the first game of a PGN file: the position of its FEN tag, or
// the opening position, and the moves of its main line, made one by one
// (engine_make_move), so that the engine's history goes back to the
// first position. A byte order mark, tags other than FEN, comments, lines
// that start with ; or %, variations, NAGs, move numbers, and the marks !?
// are skipped.
// The load stops at the result, or at a tag after the moves, or early, at
// a move that is not legal, or when the history is full, and says so in
// info. Returns 0 if the position was set, or an error, and then the
// position and the history are as they were: FILES_E_NOGAME for a file
// that has no tags and does not start with a legal move of the opening
// position, FILES_E_FEN, or one of the file.
int files_load_pgn(const char *name, files_pgn_t *info);

// The text of an error of the files, as "No such file.": at most 38
// characters, but for a folder of the host's, which is cut short at 63.
// It may be in a buffer of its own, which the next call overwrites.
const char *files_error(int err);

#endif // FILES_H
