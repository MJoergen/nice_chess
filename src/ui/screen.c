/***************************************************************
 * screen.c: the windowed front end, on the 80x32 character screen.
 *
 * The board takes the left half of the screen: 8x8 squares of 5
 * columns and 3 rows each, with the ranks in column 0 and the files
 * in row 24. The right half has the players and their clocks, the
 * state of the game,
 * what the engine is thinking, the moves, the move being typed, and
 * the keys. The moves and the principal variation are in SAN; a move
 * is typed in coordinate notation, as the letters N, B, R, Q, and K
 * are keys of their own. Both take rows 0 to 24, and the rows below are blank.
 *
 * The keys:
 *   Arrows          move the cursor on the board
 *   Enter, Space    pick up the piece under the cursor, or put it
 *                   down on a square it can go to
 *   e2e4, e7e8n     type a move, then Enter. Backspace erases.
 *   Esc             drop the piece or the typed move; while the
 *                   engine thinks, make it move now
 *   U               take back your last move (and the engine's reply)
 *   S               switch sides: the engine plays the side to move
 *   R               rotate the board
 *   N               a new game; during a game it asks first, and Y
 *                   starts it, N or Esc does not, and any other key
 *                   does not either, but does what it does
 *   + -             with no time control, make the engine stronger
 *                   or weaker, levels 1 to 5, by its time and noise;
 *                   under a time control, strengths 1 to 5
 *   T               the next time control, and a new game; during a
 *                   game it asks first, as N
 *   O               the opening book on or off (on at first)
 *   P               pondering on or off (on at first)
 *   Y               Lichess's tablebase on or off (below)
 *   ?               a hint: a good move for you (below)
 *   Z               set up a position (below)
 *   W               the panel of the files (below)
 *   L               remote play: look for boards, and play the first
 *                   that answers; again, the next one, or leave
 *   Q               quit, and clear the screen; during a game it asks
 *                   first, as N
 * The letters of commands act only when no move is being typed.
 *
 * Z sets up a position, from the one on the board, and Enter, or Z
 * again, plays a new game from it. The cursor moves as in play, and:
 *   K Q R B N P     put a piece on the square, of the color of C
 *   C               white or black, for the keys above (white at first)
 *   Del, Space      empty the square
 *   X               clear the board
 *   O               the opening position
 *   S               change the side to move
 *   Enter, Z        play from the position, if it is legal
 *   Esc             leave the position as it was
 * The castling rights are those that the kings and the rooks on their
 * squares allow, with no en passant square, at move 1. A position that
 * is not legal is refused, with the reason, and the setup goes on. In
 * the new game the player has the side to move and the engine the
 * other, the clocks start again, with the time control, and the book
 * is not used. The clock stops while a position is set up. Z is off in
 * remote play. The position is written to the console, as
 * "position FEN".
 *
 * W opens the panel of the files: the .fen and .pgn files of the
 * platform's folder (files.h), NICE/CHESS on the card, in place of the
 * game's rows. Without that folder, or files, W says so and does not
 * open.
 *   Up, Down        choose a file
 *   Enter           load it: a new game from it, as from a setup, with
 *                   the moves of a game (files_load_pgn); not in
 *                   remote play
 *   a-z 0-9 - _     type a name, of up to 16; Enter then saves the
 *                   position as NAME.fen, or the game as NAME.pgn, and
 *                   replaces a file of that name only after a second
 *                   Enter
 *   Left, Right     save the position or the game (kept)
 *   Del             erase a letter of the name
 *   Esc             erase the name, or close the panel
 * The clock stops while the panel is open. At the end of a game, it is
 * added to games.pgn (files_save_pgn), with the clocks under a time
 * control. The console gets "saved NAME", "loaded NAME", and the
 * panel's messages, as "files TEXT".
 *
 * Remote play (remote.h): with another board chosen by L, N asks it
 * for a game, with this board playing the side the player has, and
 * the time control; a board that asks this one starts a game at once.
 * The other board then plays the other side, and in the game:
 *   M               the engine (the machine) plays this side, or the
 *                   player again
 *   U               ask to take back this side's last move, before the
 *                   other board replies; or agree to its asking
 *   =               offer a draw, or accept the other board's offer
 *   X               resign
 * (A to H are the files of a typed move, so no command has them.)
 * S is off. Each board keeps the clocks itself. The other board's move
 * is checked, by its ply, its legality, and the FEN after it. The
 * engine ponders on the other board's time, as on the player's.
 *
 * The pieces are glyphs of 3x3 characters, drawn by tools/mkpieces.py
 * (pieces.h), the same for both sides: white's in light yellow, and
 * black's in black, on the square's color. The program copies the
 * character ROM into the font RAM, with Spleen's letters, writes the
 * pieces over the codes 0x80 to 0xB5, and shows the font RAM
 * (nice_cpu's DEVICES.md §1.8). On Q it shows the ROM again.
 *
 * Each move is also written to the console, in coordinate notation for
 * the tools that read it, as "move e2e4", the end of
 * the game as "result ...", and the position at the end as "fen ...".
 * The program ends on Q, or at the end of the console's input, which
 * leaves the screen as it is.
 *
 * T steps through the time controls: none, Blitz 3+2, Rapid 15+10,
 * and Classical 90+30, and starts a new game. With none, each side's
 * clock counts up the time it has taken, and the level sets the time
 * of the engine's move and the noise in its evaluation
 * (engine_set_noise), none at level 5. With a time control, each
 * clock counts down from the base time and gains the increment after
 * each of its side's moves; a side whose clock reaches 0 loses,
 * whatever the material. The engine takes a share of the time on its
 * clock (engine_time_share), at its strength (engine_set_strength),
 * 1, the weakest, at first. A new game has a new seed of the noise,
 * of the level or of the strength, the same in niceemu each time. U
 * takes back moves, not time. N sets the clocks as at the start. In niceemu the clocks count steps, at 54
 * million a second, the MEGA65's rate, so the engine's time there is
 * what it would take on the board.
 *
 * The engine polls the keyboard during its search on a board, and in
 * niceemu only once a read of the console has found no byte waiting:
 * that is, once the input is a keyboard. Input from a file (niceemu
 * -i, in the tests) is then read only between moves, so a run is the
 * same every time.
 *
 * Pondering: after its move, the engine makes the move it expects of
 * the player, the second of its principal variation, and searches the
 * position after it, on the player's time. The search reads a key
 * every 1024 nodes, from a keyboard or a file alike, so a run from a
 * file is still the same every time. The keys that need the engine's
 * board (U, S, Z, W, ?, Y after N, T, or Q, the end of the input) stop
 * it, and in remote play L, X, and M, after which a hit would not be
 * the engine's to go on with; they then wait in ahead, and the expected
 * move is taken back. So does a move of the player other than the
 * expected one, which is then played. The expected move is a hit: it is
 * played on the screen only, and the search goes on as the engine's,
 * with its time from then. Meanwhile
 * the screen draws the position, and checks the player's moves, from
 * view, a copy taken before the search. There is no pondering after a
 * move of the book, when the principal variation has no second move,
 * or when the expected move ends the game, and none with P off.
 *
 * The hint of ? is the tablebase's move, with the tablebase on and the
 * position one that it has; else a move of the book, with the book on;
 * else that of a short search at full strength, whatever the level. It
 * is for the player's side, and takes its time from the player's clock.
 * Esc, or any key, ends the search with the move it has. A ponder stops
 * for the hint, as the engine's board is needed, and starts again after
 * it, below full strength with an empty transposition table, as the
 * noise of the evaluation changes.
 *
 * The tablebase (tablebase.h): with it on, the engine asks Lichess's
 * tablebase for its move in a position of up to 7 pieces, on a board
 * with HTTPS and a network, and plays it with no search. When it gets none, the reason is shown, and
 * the engine searches. It is on at first at level 5, or strength 5
 * under a time control, and off below, as its perfect play would undo
 * the weakness of the level. Y changes that at any level. A new game
 * keeps the player's choice, and +, -, and T, which change the level,
 * set it as at first. With less than a minute on the
 * engine's clock it is not asked either. There is no pondering on a
 * move after which it would be asked.
 *
 * Each move sounds as a piece put on a wooden board, by the sample
 * player (nice_cpu's DEVICES.md §12.7), if the machine has one. Castling
 * sounds as two, and a promotion, an en passant capture, and a check
 * with a few short notes after it: those of the check, if a move is
 * both. The end of the game sounds as a short fanfare.
 *
 * This front end is for NICE only. It does not use printf.
 *
 * Copyright (c) 2026 Michael Jørgensen. MIT license (see LICENSE).
 ***************************************************************/

#include <stdint.h>
#include <nice.h>
#include "../engine/engine.h"
#include "../platform/platform.h"
#include "files.h"
#include "pieces.h"
#include "remote.h"
#include "tablebase.h"
#include "version.h"

/***************************************************************
 * Colors: a screen word has the background in bits 31..20, the
 * foreground in bits 19..8, and the character in bits 7..0.
 ***************************************************************/
#define COLOR(bg, fg) ((uint32_t) (bg) << 20 | (uint32_t) (fg) << 8)

// The squares, the last move, the pieces, and the light yellow of the
// text on black are those of chess.bas, of NiceMonMEGA65's examples.
enum
{
    SQ_LIGHT    = 0xB85, SQ_DARK    = 0x853,  // The squares
    LAST_LIGHT  = 0xCA4, LAST_DARK  = 0xA72,  // The last move
    SEL_LIGHT   = 0x6A5, SEL_DARK   = 0x483,  // The piece picked up
    TGT_LIGHT   = 0x69A, TGT_DARK   = 0x478,  // Where it can go
    INK_WHITE   = 0xFE9, INK_BLACK  = 0x000,  // The pieces
    CHECK_LIGHT = 0xD54, CHECK_DARK = 0xB32,  // A king in check
    MARK        = 0xFFF,                      // The cursor's brackets
    PANEL       = 0x000,                      // The background of the rest
    TEXT        = 0xCB7, BRIGHT = 0xFE9, DIM = 0x986, WARN = 0xF94
};

// The rows of the board and of the right half: 8 of 3, and the files.
#define BOARD_ROWS 25

// The first column of the right half.
#define PX 42

// The rows of the right half.
enum
{
    ROW_TITLE = 0, ROW_PLAYERS = 1,           // Players: white, then black
    ROW_STATUS = 3, ROW_LEVEL = 4, ROW_PONDER = 5,
    ROW_INFO = 6, ROW_PV = 7,                 // PV: two rows
    ROW_MOVES = 10, MOVE_ROWS = 8,            // Two columns of 8 moves
    ROW_NET = 18,                             // Remote play
    ROW_INPUT = 19, ROW_MSG = 20, ROW_HELP = 21, // Help: four rows
    ROW_FILES = 5, FILE_ROWS = 13             // The panel of the files: its list
};

/***************************************************************
 * The keys
 ***************************************************************/
enum
{
    K_END = -1, K_NONE = -2,
    K_ENTER = 13, K_ESC = 27, K_BS = 127,
    K_UP = 256, K_DOWN, K_RIGHT, K_LEFT, K_OTHER
};

/***************************************************************
 * The state of the front end
 ***************************************************************/
#define MAX_PLAYED 512

static move_t played[MAX_PLAYED];  // The moves of the game
static char   played_san[MAX_PLAYED][ENGINE_SAN_MAX]; // And in SAN
static uint32_t played_clk[MAX_PLAYED]; // The mover's seconds left after it

static void copy_san(char *to, const char *from)
{
    while ((*to++ = *from++) != '\0')
        ;
}
static int    n_played;
static uint32_t first_number;      // The move number of the first position
static int    first_black;         // Black moves first in it
static int    human;               // The side the player has: 1 white, -1 black
static int    flipped;             // Black at the bottom
static int    cur_file, cur_rank;  // The cursor
static int    selected = -1;       // The square of the piece picked up, or -1
static int32_t targets[64];        // The squares it can go to
static char   typed[6];            // The move being typed
static int    n_typed;
static const char *message = "";   // A line for the last thing that went wrong
static int    editing;             // Z: a position is being set up
static int    ed_piece[64];        // The position being set up
static int    ed_side;             // Its side to move
static int    ed_color = 1;        // The color of the pieces that K Q R B N P put
static int    set_up;              // The game started from a position set up
static int    asking;              // N, T, or Q, if it asked and waits for Y, or 0
static int    filing;              // W: the panel of the files is open
#define MAX_FILES 128
static char   f_names[MAX_FILES][FILES_NAME_MAX]; // The .fen and .pgn files, sorted
static int    f_n, f_sel, f_top;   // Their number, the one chosen, the first shown
static int    f_total;             // The number in the folder: more than f_n if the list is cut
#define NAME_TYPED 16               // The longest name typed, without .fen
static char   f_typed[NAME_TYPED + 1]; // The name being typed
static int    f_game;              // Save the game as .pgn, not the position
static int    f_n_typed;
static int    f_replace;           // Enter again replaces the file of the name
static char   msg_buf[48];

// The levels: the time of a move, as a share of platform_move_time,
// and the noise in the evaluation, in centipawns (LOG.md, 2026-11-11).
// tools/rate.sh, tools/screen_uci.py, and README.md have copies of the
// table, which tools/test_levels.py compares with it.
static const uint8_t level_num[5] = {1, 1, 1, 3, 9};
static const uint8_t level_den[5] = {9, 3, 1, 1, 1};
static const int16_t level_noise[5] = {800, 600, 320, 170, 0};
static int    level = 1;
static int    book = 1;            // The engine plays from its opening book
static int    tablebase;           // And from the tablebase (tablebase_default)

// The time controls: a base time and an increment, in seconds. The
// first is none: the clocks count up, and the levels apply.
static const struct
{
    const char *name;
    uint32_t    base, inc;
} controls[] =
{
    {"",                   0,  0},
    {"Blitz 3+2",        180,  2},
    {"Rapid 15+10",      900, 10},
    {"Classical 90+30", 5400, 30},
};
#define N_CONTROLS ((int) (sizeof controls / sizeof controls[0]))
static int    control;             // The time control: an index of controls
static int    strength = 1;       // Under a time control
static uint32_t game_seed;         // Of the noise of a level or a strength

// The results of a game beside the engine's: lost on time, and those
// of remote play.
enum
{
    RESULT_TIME = 16,
    RESULT_RESIGN,                 // r_loser resigned
    RESULT_AGREED,                 // A draw by agreement
    RESULT_BYE,                    // The other board left
    RESULT_ERROR                   // The other board's move did not check
};

// Remote play (see the top, and "Remote play" below)
static int    net_open;            // L opened the network
static int    r_game;              // The other side is the other board's
static int    r_asked;             // N sent NEW; the game starts at its ACCEPT
static int    r_auto;              // M: the engine plays this side
static int    r_over;              // A result of remote play, or 0
static int    r_loser;             // Of RESULT_RESIGN: 1 white, -1 black
static int    r_undo_in, r_draw_in;   // The other board asks
static int    r_undo_out, r_draw_out; // This board asked
static int    r_gone;              // The other board does not answer
static char   r_fen[ENGINE_FEN_MAX];  // After its move, to check
static int    r_fen_wait;
#define MAX_FOUND 4
static uint32_t r_found[MAX_FOUND];   // The boards that answered L
static int    n_found;

// The position the screen shows, and its legal moves. While the engine
// ponders, its own board is in the search, so what is drawn, and the
// player's moves, come from here. snapshot takes it from the engine.
// play, new_game, and undo call it when they change the position, and
// a ponder hit takes view_next, so the main loop does not.
typedef struct
{
    int    piece[64];
    int    side;                   // 1 if white is to move, -1 if black
    int    in_check;
    int    result;                 // engine_result
    int    n_moves;
    move_t moves[ENGINE_MAX_MOVES];
} view_t;
static view_t view;
static view_t view_next;           // After the move the engine expects

static void snapshot(view_t *v)
{
    for (int sq = 0; sq < 64; ++sq)
        v->piece[sq] = engine_piece_at(sq % 8, sq / 8);
    v->side = engine_side_to_move();
    v->in_check = engine_in_check();
    v->result = engine_result();
    v->n_moves = engine_legal_moves(v->moves);
}

// The legal move of the view that s, such as "e2e4" or "e7e8n", names,
// or 0. A promotion with no piece given is to a queen.
static move_t view_move(const char *s)
{
    int len = 0;
    while (s[len])
        ++len;
    for (int i = 0; i < view.n_moves; ++i)
    {
        char m[8];
        engine_move_to_str(view.moves[i], m);
        int j = 0;
        while (j < len && m[j] == s[j])
            ++j;
        if (j == len && (m[j] == '\0' || (len == 4 && m[4] == 'q')))
            return view.moves[i];
    }
    return 0;
}

// Pondering: the engine searches the position after the move it
// expects of the player, while the player thinks (see the top).
static int    ponder_on = 1;       // P turns it off
static move_t expected;            // The player's move the engine expects, or 0
static char   expected_san[ENGINE_SAN_MAX];
static int    pondering;           // The search runs on the player's time
static move_t ponder_miss;         // The player's move, if not the expected one
static int    ponder_stop;         // A key that needs the engine's board
static engine_info_t ponder_info;  // Of the last iteration of the ponder
static int    have_ponder_info;
static char   ponder_san[ENGINE_MAX_PV][ENGINE_SAN_MAX]; // Its PV in SAN
static int    ponder_n_san;
static int    hinting;             // The search is for the player's hint (?)
static move_t hint_resume;         // The expected move of the ponder that ? stopped, or 0

// What the engine thought about its last move.
static engine_info_t info;
static char   info_san[ENGINE_MAX_PV][ENGINE_SAN_MAX]; // Its PV in SAN
static int    info_n_san;           // The moves of the PV in info_san
static int    have_info;           // 1 if info is set, 2 if the move was the
                                   // book's, 3 if the tablebase's
static char   info_tablebase[25];  // What the tablebase said of it
static int    thinking;

// The clocks: for white [0] and black [1], the seconds taken, and the
// counts of platform_micros beyond them.
static uint32_t clock_secs[2], clock_rest[2];
static uint32_t clock_last;        // platform_micros at the last tick
static int    clock_side;          // The side the clock runs for: 0 white, 1 black
static int    clock_on;            // The game goes on, and so does the clock
static uint32_t clock_bonus[2];    // The seconds of increment each side has gained
static int    flagged;             // 1 + the side whose time ran out, or 0

static void log_result(void);
static int remote_service(int in_ponder);

/***************************************************************
 * Writing to the screen
 ***************************************************************/
static void put(int col, int row, uint32_t color, int c)
{
    nice_screen_put(col, row, (int) (color | (uint8_t) c));
}

// Writes s at col, row, and returns the column after it.
static int put_str(int col, int row, uint32_t color, const char *s)
{
    while (*s && col < 80)
        put(col++, row, color, *s++);
    return col;
}

// Fills a row of the right half from col to its end with blanks.
static void clear_to_end(int col, int row)
{
    while (col < 80)
        put(col++, row, COLOR(PANEL, TEXT), ' ');
}

// Writes the decimal digits of n to buf, and returns the end.
static char *fmt_uint(char *buf, uint32_t n)
{
    char tmp[10];
    int i = 0;
    do
        tmp[i++] = (char) ('0' + n % 10);
    while ((n /= 10) != 0);
    while (i > 0)
        *buf++ = tmp[--i];
    *buf = '\0';
    return buf;
}

static char *fmt_str(char *buf, const char *s)
{
    while (*s)
        *buf++ = *s++;
    *buf = '\0';
    return buf;
}

static void set_cursor(int show, int col, int row)
{
    nice_poke(0xFFFFFF81u, (unsigned) col);
    nice_poke(0xFFFFFF82u, (unsigned) row);
    nice_poke(0xFFFFFF80u, show ? 0x60u : 0u); // Shown, blinking
}

/***************************************************************
 * The font
 ***************************************************************/
#define FONT_RAM  0xFFFE0000u
#define FONT_ROM  0xFFFE2000u
#define FONT_BASE 0xFFFFFF86u
#define GLYPH_PIECES 0x80          // The code of the first glyph of a piece

// The ROM's glyphs, and the pieces over them from GLYPH_PIECES on, into
// the font RAM, and the RAM shown.
static void font_init(void)
{
    for (unsigned i = 0; i < 256 * 32; ++i)
        nice_poke(FONT_RAM + i, nice_peek(FONT_ROM + i));
    for (unsigned g = 0; g < 6 * 9; ++g)
        for (unsigned r = 0; r < 32; ++r)
            nice_poke(FONT_RAM + 32 * (GLYPH_PIECES + g) + r, piece_glyphs[g][r]);
    nice_poke(FONT_BASE, FONT_RAM);
}

/***************************************************************
 * The sound of a move
 *
 * A piece put on a wooden board: a click of noise, which rings three
 * damped resonators, y[n] = a y[n-1] - b y[n-2], for the thud of the
 * board and the knock of the piece. The samples are computed as they go
 * into the sample player's FIFO, some 3 ms, and nothing waits for them.
 * The monitor resets the player when the program ends.
 ***************************************************************/
#define OPM_STATUS 0xFFFFFF09u
#define PCM_DATA   0xFFFFFF0Au
#define PCM_RATE   0xFFFFFF0Bu
#define PCM_STATUS 0xFFFFFF0Cu
#define SOUND_RATE 16000
#define SOUND_LEN  1200            // The samples of the sound, 75 ms
#define SOUND_GAP  800             // The silence after it, 50 ms

// A machine may have no sound; then these words are not the sound's.
static int has_sound(void)
{
    return (unsigned) nice_peek(OPM_STATUS) >> 16 == 0x2151 && nice_peek(PCM_STATUS) != 0;
}

static int pcm_room(void)
{
    return 4096 - (int) (nice_peek(PCM_STATUS) & 0x1FFF);
}

// Writes the sound of a piece put down.
static void knock(void)
{
    // 340, 910, and 2100 Hz, which fall by e in 14, 8, and 3 ms, in 1/16384.
    static const int32_t a[3] = {32332, 30459, 21784}, b[3] = {16238, 16130, 15715};
    int32_t y1[3] = {0, 0, 0}, y2[3] = {0, 0, 0};
    uint32_t noise = 1;
    for (int i = 0; i < SOUND_LEN; ++i)
    {
        int32_t out = 0, in = 0;
        if (i < 24)
        {
            noise = noise * 1664525u + 1013904223u;
            in = (int32_t) noise >> 20; // -2048 to 2047
        }
        for (int k = 0; k < 3; ++k)
        {
            int32_t y = ((a[k] * y1[k] - b[k] * y2[k]) >> 14) + in;
            y2[k] = y1[k];
            y1[k] = y;
            out += y;
        }
        nice_poke(PCM_DATA, (uint32_t) out << 16 | (uint16_t) out);
    }
}

/***************************************************************
 * The fanfare at the end of a game
 *
 * Six chords of three voices, 1.4 s. The player's FIFO holds a quarter
 * of a second, so fanfare_poll, which wait_key calls while it waits for
 * a key, fills it again as it empties.
 ***************************************************************/
// One period of the voice, of six harmonics
static const int16_t brass[64] =
{
        0,  2576,  4817,  6455,  7349,  7500,  7039,  6184,
     5183,  4249,  3521,  3045,  2784,  2651,  2546,  2394,
     2167,  1883,  1594,  1356,  1208,  1155,  1169,  1196,
     1182,  1090,   915,   682,   439,   232,    93,    24,
        0,   -24,   -93,  -232,  -439,  -682,  -915, -1090,
    -1182, -1196, -1169, -1155, -1208, -1356, -1594, -1883,
    -2167, -2394, -2546, -2651, -2784, -3045, -3521, -4249,
    -5183, -6184, -7039, -7500, -7349, -6455, -4817, -2576,
};

// The voice at the phase ph, of 24 bits, between two of its samples.
static inline int32_t voice(uint32_t ph)
{
    int32_t y0 = brass[ph >> 18 & 63], y1 = brass[((ph >> 18) + 1) & 63];
    return y0 + ((y1 - y0) * (int32_t) (ph >> 10 & 255) >> 8);
}

// What a move sounds with, after its knock.
enum { MOVE_PLAIN, MOVE_CASTLES, MOVE_PROMOTES, MOVE_EN_PASSANT, MOVE_CHECKS };

// The notes of a promotion, C5 E5 G5 C6, an en passant capture, A5 D5,
// and a check, A5 D6: 100 ms in all, for each.
#define NOTES_LEN 1600
static const struct { int n; uint32_t step[4]; } notes[] =
{
    [MOVE_PROMOTES]   = {4, {548667, 691284, 822073, 1097334}},
    [MOVE_EN_PASSANT] = {2, {922747, 615860}},
    [MOVE_CHECKS]     = {2, {922747, 1231720}},
};

static void play_notes(int kind)
{
    const int len = notes[kind].n == 4 ? NOTES_LEN / 4 : NOTES_LEN / 2;
    const int fall = 65536 / (len - 64);
    uint32_t ph = 0;
    for (int k = 0; k < notes[kind].n; ++k)
        for (int i = 0; i < len; ++i)
        {
            // Each note rises in 4 ms, and falls to 0 from there. It is
            // twice as loud as a voice of the fanfare, which has three.
            int32_t env = i < 64 ? i * 4 : (len - i) * fall >> 8;
            int32_t out = voice(ph += notes[kind].step[k]) * env >> 7;
            nice_poke(PCM_DATA, (uint32_t) out << 16 | (uint16_t) out);
        }
}

// The sound of a move: a knock, and then a second one for the rook, or
// notes, or a silence. The FIFO has room for the longest of them and
// the knock of the next move, so that a move of the book right after
// the player's sounds after it. What has no room is left out.
static void move_sound(int kind)
{
    if (!has_sound() || pcm_room() < SOUND_LEN)
        return;
    knock();
    int room = pcm_room();
    if (kind == MOVE_CASTLES && room >= SOUND_LEN)
        knock();
    else if (kind >= MOVE_PROMOTES && room >= NOTES_LEN)
        play_notes(kind);
    else
        for (int i = 0; i < SOUND_GAP && i < room; ++i)
            nice_poke(PCM_DATA, 0);
    nice_poke(PCM_RATE, SOUND_RATE);
}

// The samples of a chord, and what its voices add to their phases, of
// 24 bits, for each.
static const struct { int32_t len; uint32_t step[3]; } fanfare[] =
{
    { 1760, {411042, 411042, 274339}}, // G4 G4 C4
    { 1760, {548667, 411042, 345642}}, // C5 G4 E4
    { 1760, {691284, 548667, 411042}}, // E5 C5 G4
    { 4480, {822073, 691284, 548667}}, // G5 E5 C5
    { 1760, {691284, 548667, 411042}}, // E5 C5 G4
    {11200, {822073, 691284, 548667}}, // G5 E5 C5
};
#define N_FANFARE ((int) (sizeof fanfare / sizeof fanfare[0]))
static int      fan_note = N_FANFARE; // The chord that sounds; N_FANFARE: none
static int32_t  fan_at;               // The samples of it written
static uint32_t fan_phase[3];

static void fanfare_poll(void)
{
    if (fan_note >= N_FANFARE)
        return;
    int room = pcm_room();
    for (; room > 0 && fan_note < N_FANFARE; --room)
    {
        // Each chord rises in 8 ms, falls to half, and ends in 16 ms.
        int32_t len = fanfare[fan_note].len, left = len - fan_at;
        int32_t env = 256 - fan_at * 128 / len;
        if (fan_at < 128)
            env = env * fan_at >> 7;
        if (left < 256)
            env = env * left >> 8;
        int32_t out = 0;
        for (int k = 0; k < 3; ++k)
            out += voice(fan_phase[k] += fanfare[fan_note].step[k]);
        out = out * env >> 8;
        nice_poke(PCM_DATA, (uint32_t) out << 16 | (uint16_t) out);
        if (++fan_at == len)
        {
            fan_at = 0;
            ++fan_note;
        }
    }
    nice_poke(PCM_RATE, SOUND_RATE);
}

// It sounds after the sound of the last move.
static void fanfare_start(void)
{
    if (!has_sound())
        return;
    fan_note = 0;
    fan_at = 0;
    fanfare_poll();
}

// A new game, or a move taken back, ends it.
static void fanfare_stop(void)
{
    if (fan_note < N_FANFARE)
        nice_poke(PCM_STATUS, 0x80000000u); // Empties the FIFO
    fan_note = N_FANFARE;
}

/***************************************************************
 * The board
 ***************************************************************/
static int sq_index(int file, int rank) { return file + 8 * rank; }

// The screen column and row of the top left cell of a square.
static int sq_col(int file) { return 1 + 5 * (flipped ? 7 - file : file); }
static int sq_row(int rank) { return 3 * (flipped ? rank : 7 - rank); }

static void draw_square(int file, int rank)
{
    int sq = sq_index(file, rank);
    int light = (file + rank) & 1;
    int bg = light ? SQ_LIGHT : SQ_DARK;
    int piece = editing ? ed_piece[sq] : view.piece[sq];
    if (n_played && !editing)
    {
        move_t last = played[n_played - 1];
        if (sq == engine_move_from(last) || sq == engine_move_to(last))
            bg = light ? LAST_LIGHT : LAST_DARK;
    }
    if ((piece == WK || piece == BK) && piece * view.side > 0 && view.in_check && !editing)
        bg = light ? CHECK_LIGHT : CHECK_DARK;
    if (sq == selected)
        bg = light ? SEL_LIGHT : SEL_DARK;
    else if (targets[sq])
        bg = light ? TGT_LIGHT : TGT_DARK;

    int col = sq_col(file), row = sq_row(rank);
    uint32_t blank = COLOR(bg, 0);
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 5; ++c)
            put(col + c, row + r, blank, ' ');

    // A piece is 3x3 glyphs, in the middle columns of the square.
    if (piece != EM)
    {
        int g = GLYPH_PIECES + 9 * ((piece > 0 ? piece : -piece) - 1);
        uint32_t ink = COLOR(bg, piece > 0 ? INK_WHITE : INK_BLACK);
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 3; ++c)
                put(col + 1 + c, row + r, ink, g++);
    }
    if (file == cur_file && rank == cur_rank && !thinking)
    {
        put(col, row + 1, COLOR(bg, MARK), '[');
        put(col + 4, row + 1, COLOR(bg, MARK), ']');
    }
}

static void draw_board(void)
{
    uint32_t label = COLOR(PANEL, DIM);
    for (int rank = 0; rank < 8; ++rank)
    {
        int row = sq_row(rank);
        put(0, row, label, ' ');
        put(0, row + 1, label, '1' + rank);
        put(0, row + 2, label, ' ');
        for (int file = 0; file < 8; ++file)
            draw_square(file, rank);
    }
    for (int col = 0; col <= 40; ++col)
        put(col, 24, label, ' ');
    for (int file = 0; file < 8; ++file)
        put(sq_col(file) + 2, 24, label, 'a' + file);
    put(41, 24, label, ' ');
    for (int row = 0; row < 24; ++row)
        put(41, row, label, ' ');
}

/***************************************************************
 * The right half
 ***************************************************************/
static void draw_line(int row, uint32_t color, const char *s)
{
    clear_to_end(put_str(PX, row, color, s), row);
}

// The seconds on a side's clock under a time control, from which its
// time taken counts.
static uint32_t clock_limit(int side)
{
    return controls[control].base + clock_bonus[side];
}

// The game's result: the engine's, RESULT_TIME, or one of remote play.
static int game_result(void)
{
    return flagged ? RESULT_TIME : r_over ? r_over : view.result;
}

// Whether the engine plays a side, 1 white or -1 black: the side the
// player does not have, or in remote play this side, after M.
static int engine_plays(int side)
{
    return r_game ? r_auto && side == human : side != human;
}

// Whether the player moves now.
static int players_turn(void)
{
    return game_result() == ENGINE_PLAYING && view.side == human && !engine_plays(human);
}

// A player and their clock: "White  you          0:12", the side whose
// clock runs bright. The clock shows the time taken, or under a time
// control the whole seconds left.
static void draw_player(int side)
{
    char buf[40];
    char *p = fmt_str(buf, side ? "Black  " : "White  ");
    int color = side ? -1 : 1;
    char ip[16];
    if (r_game && color != human)
    {
        remote_ip_to_str(remote_peer(), ip);
        p = fmt_str(p, ip);
    }
    else
        p = fmt_str(p, engine_plays(color) ? "nice_chess" : "you");
    while (p < buf + 20)
        *p++ = ' ';
    uint32_t s = clock_secs[side];
    if (control)
    {
        uint32_t limit = clock_limit(side);
        s = s >= limit ? 0 : limit - s - (clock_rest[side] != 0);
    }
    if (s >= 3600)
    {
        p = fmt_uint(p, s / 3600);
        *p++ = ':';
        *p++ = (char) ('0' + s / 600 % 6);
        *p++ = (char) ('0' + s / 60 % 10);
    }
    else
        p = fmt_uint(p, s / 60);
    *p++ = ':';
    *p++ = (char) ('0' + s / 10 % 6);
    *p++ = (char) ('0' + s % 10);
    *p = '\0';
    draw_line(ROW_PLAYERS + side, COLOR(PANEL, clock_on && side == clock_side ? BRIGHT : TEXT), buf);
}

static void draw_players(void)
{
    draw_player(0);
    draw_player(1);
}

// Charges the time since the last tick to the side the clock runs
// for, and draws its clock when a second has passed. Under a time
// control, a side whose time has run out loses. The engine's search
// calls it too, so it does not ask the engine whose move it is.
static void clock_tick(void)
{
    uint32_t now = platform_micros();
    uint32_t d = now - clock_last;
    clock_last = now;
    if (!clock_on)
        return;
    uint32_t second = platform_clock_second();
    uint32_t rest = clock_rest[clock_side] + d;
    if (rest >= second)
    {
        clock_secs[clock_side] += rest / second;
        rest %= second;
        if (control && clock_secs[clock_side] >= clock_limit(clock_side))
        {
            clock_secs[clock_side] = clock_limit(clock_side);
            rest = 0;
            flagged = 1 + clock_side;
            clock_on = 0;
            log_result();
        }
        draw_player(clock_side);
    }
    clock_rest[clock_side] = rest;
}

// Charges the clock, then runs it for the side to move, if the game
// goes on. Called after each change to the game.
static void clock_switch(void)
{
    clock_tick();
    clock_side = view.side < 0;
    clock_on = game_result() == ENGINE_PLAYING && !editing;
    if (game_result() == ENGINE_PLAYING)
        fanfare_stop();
}

static const char *status_text(int result)
{
    if (editing)
        return ed_side > 0 ? "Set up: white to move" : "Set up: black to move";
    int white = view.side > 0;
    switch (result)
    {
        case ENGINE_CHECKMATE:  return white ? "Checkmate. Black wins." : "Checkmate. White wins.";
        case ENGINE_STALEMATE:  return "Stalemate. A draw.";
        case ENGINE_FIFTY:      return "A draw by the 50-move rule.";
        case ENGINE_REPETITION: return "A draw by repetition.";
        case RESULT_TIME:       return flagged == 1 ? "White's time is up. Black wins."
                                                    : "Black's time is up. White wins.";
        case RESULT_RESIGN:     return r_loser > 0 ? "White resigns. Black wins."
                                                   : "Black resigns. White wins.";
        case RESULT_AGREED:     return "A draw by agreement.";
        case RESULT_BYE:        return "The other board left.";
        case RESULT_ERROR:      return "The other board's move is wrong.";
        default: break;
    }
    if (thinking)
        return "Thinking... Esc: move now";
    if (r_game && view.side != human)
        return r_gone ? "The other board does not answer" : "The other board's move";
    if (view.in_check)
        return white ? "White to move, in check" : "Black to move, in check";
    return white ? "White to move" : "Black to move";
}

static void draw_status(void)
{
    int result = game_result();
    draw_line(ROW_STATUS, COLOR(PANEL, (result != ENGINE_PLAYING || thinking) && !editing ? WARN : BRIGHT),
              status_text(result));
}

static void draw_ponder(void)
{
    char buf[48];
    fmt_str(fmt_str(buf, !ponder_on ? "Ponder off" : pondering ? "Pondering on your time" : "Ponder on"),
            tablebase ? ", tablebase on" : ", tablebase off");
    draw_line(ROW_PONDER, COLOR(PANEL, DIM), buf);
}

static void draw_level(void)
{
    char buf[48];
    char *p = control ? fmt_uint(fmt_str(fmt_str(buf, controls[control].name), ", strength "),
                                 (uint32_t) strength)
                      : fmt_str(fmt_uint(fmt_str(buf, "Level "), (uint32_t) level), " of 5");
    fmt_str(p, set_up ? ", no book" : book ? ", book on" : ", book off");
    draw_line(ROW_LEVEL, COLOR(PANEL, DIM), buf);
}

// The score, for the engine, as +1.25, or "mate 3", or "mated 2".
static char *fmt_score(char *p, int score)
{
    if (score > ENGINE_MATE - ENGINE_MAX_PLY)
        return fmt_uint(fmt_str(p, "mate "), (uint32_t) (ENGINE_MATE - score + 1) / 2);
    if (score < -ENGINE_MATE + ENGINE_MAX_PLY)
        return fmt_uint(fmt_str(p, "mated "), (uint32_t) (ENGINE_MATE + score) / 2);
    *p++ = score < 0 ? '-' : '+';
    uint32_t a = (uint32_t) (score < 0 ? -score : score);
    p = fmt_uint(p, a / 100);
    *p++ = '.';
    *p++ = (char) ('0' + a / 10 % 10);
    *p++ = (char) ('0' + a % 10);
    *p = '\0';
    return p;
}

static void draw_info(void)
{
    char buf[48];
    char *p = buf;
    *p = '\0';
    if (have_info == 2)
        fmt_str(p, "A move of the book.");
    if (have_info == 3)
        fmt_str(fmt_str(p, "Tablebase: "), info_tablebase);
    if (have_info == 1)
    {
        p = fmt_uint(fmt_str(p, "Depth "), (uint32_t) info.depth);
        p = fmt_score(fmt_str(p, "  Score "), info.score);
        fmt_uint(fmt_str(p, "  Nodes "), info.nodes);
    }
    draw_line(ROW_INFO, COLOR(PANEL, TEXT), buf);

    // The principal variation, in as many moves as fit on two rows.
    int col = PX, row = ROW_PV;
    if (have_info == 1)
        col = put_str(col, row, COLOR(PANEL, DIM), "PV");
    for (int i = 0; have_info == 1 && i < info_n_san; ++i)
    {
        const char *m = info_san[i];
        int len = 1;
        while (m[len - 1])
            ++len; // The move and a space
        if (col + len > 80)
        {
            clear_to_end(col, row);
            if (++row > ROW_PV + 1)
                break;
            col = PX + 2;
        }
        col = put_str(put_str(col, row, COLOR(PANEL, DIM), " "), row, COLOR(PANEL, DIM), m);
    }
    for (; row <= ROW_PV + 1; ++row, col = PX)
        clear_to_end(col, row);
}

// Two columns of moves: "12. Nf3    Nc6", each move in 7 columns and
// a space, or 7 from move 100 on. The last ones that fit. A game that
// starts with black to move has "..." for white's first move.
static void draw_moves(void)
{
    draw_line(ROW_MOVES - 1, COLOR(PANEL, DIM), "Moves");
    // Full moves, the first and the last maybe half
    int full = n_played ? (n_played + first_black + 1) / 2 : 0;
    int first = full > 2 * MOVE_ROWS ? full - 2 * MOVE_ROWS : 0;
    for (int row = 0; row < MOVE_ROWS; ++row)
        clear_to_end(PX, ROW_MOVES + row);
    for (int k = first; k < full; ++k)
    {
        int slot = k - first;
        int col = PX + (slot / MOVE_ROWS) * 19;
        int row = ROW_MOVES + slot % MOVE_ROWS;
        char buf[20];
        uint32_t number = first_number + (uint32_t) k;
        char *p = fmt_uint(buf, number);
        p = fmt_str(p, ". ");
        int c = col + (number < 10 ? 1 : 0);
        c = put_str(c, row, COLOR(PANEL, DIM), buf);
        for (int h = 0; h < 2; ++h)
        {
            int i = 2 * k + h - first_black;
            if (i < n_played)
                put_str(c + (number < 100 ? 8 : 7) * h, row, COLOR(PANEL, TEXT), i < 0 ? "..." : played_san[i]);
        }
    }
}

static void draw_input(void)
{
    if (editing)
    {
        draw_line(ROW_INPUT, COLOR(PANEL, BRIGHT), ed_color > 0 ? "Pieces: white" : "Pieces: black");
        set_cursor(0, 0, 0);
        draw_line(ROW_MSG, COLOR(PANEL, WARN), message);
        return;
    }
    int col = put_str(PX, ROW_INPUT, COLOR(PANEL, DIM), "Your move: ");
    typed[n_typed] = '\0';
    int end = put_str(col, ROW_INPUT, COLOR(PANEL, BRIGHT), typed);
    clear_to_end(end, ROW_INPUT);
    set_cursor(!thinking, end, ROW_INPUT);
    draw_line(ROW_MSG, COLOR(PANEL, WARN), message);
}

// The row of remote play: what L, N, and the keys of the game do now.
static void draw_net(void)
{
    char buf[48];
    char ip[16];
    remote_ip_to_str(remote_peer(), ip);
    const char *s = "L: play another board";
    if (net_open && !remote_peer())
        s = "Looking for boards; L again";
    else if (r_asked)
    {
        fmt_str(fmt_str(fmt_str(buf, "Asked "), ip), " for a game");
        s = buf;
    }
    else if (r_game && game_result() == ENGINE_PLAYING)
        s = r_auto ? "M you  = draw  X resign  L leave" : "M engine  = draw  X resign  L leave";
    else if (net_open)
    {
        fmt_str(fmt_str(fmt_str(buf, "Board "), ip), ": N game, L next");
        s = buf;
    }
    draw_line(ROW_NET, COLOR(PANEL, net_open ? TEXT : DIM), s);
}

// Blanks the rows below the board, once: the monitor runs a program
// with BASIC's text still on the screen, and draw_all writes only the
// rows above.
static void clear_below(void)
{
    for (int row = BOARD_ROWS; row < NICE_SCREEN_ROWS; ++row)
        clear_to_end(0, row);
}

// The four rows of the keys.
static void draw_help(const char *a, const char *b, const char *c, const char *d)
{
    draw_line(ROW_HELP,     COLOR(PANEL, DIM), a);
    draw_line(ROW_HELP + 1, COLOR(PANEL, DIM), b);
    draw_line(ROW_HELP + 2, COLOR(PANEL, DIM), c);
    draw_line(ROW_HELP + 3, COLOR(PANEL, DIM), d);
}

// "The first 128 of 140 files.", of a list that is cut.
static void fmt_cut(char *buf)
{
    char *p = fmt_uint(fmt_str(buf, "The first "), (uint32_t) f_n);
    fmt_str(fmt_uint(fmt_str(p, " of "), (uint32_t) f_total), " files.");
}

// The panel of the files (W), in place of the rows from the status on:
// the .fen and .pgn files of the folder, the one chosen bright after a
// >, and the name being typed. A line above the list says if it is cut.
static void draw_files(void)
{
    char buf[56];
    fmt_str(fmt_str(buf, "Files of "), platform_folder());
    draw_line(ROW_STATUS, COLOR(PANEL, BRIGHT), buf);
    if (f_total > f_n)
        fmt_cut(buf);
    draw_line(ROW_FILES - 1, COLOR(PANEL, DIM), !f_n ? "No .fen or .pgn files yet."
                                                : f_total > f_n ? buf : "");
    for (int row = 0; row < FILE_ROWS; ++row)
    {
        int i = f_top + row;
        if (i >= f_n)
        {
            draw_line(ROW_FILES + row, COLOR(PANEL, TEXT), "");
            continue;
        }
        int chosen = i == f_sel && !f_n_typed;
        fmt_str(fmt_str(buf, chosen ? "> " : "  "), f_names[i]);
        draw_line(ROW_FILES + row, COLOR(PANEL, chosen ? BRIGHT : TEXT), buf);
    }
    draw_line(ROW_NET, COLOR(PANEL, TEXT), "");
    f_typed[f_n_typed] = '\0';
    int col = put_str(PX, ROW_INPUT, COLOR(PANEL, DIM), f_game ? "Save game as: " : "Save position as: ");
    int end = put_str(col, ROW_INPUT, COLOR(PANEL, BRIGHT), f_typed);
    clear_to_end(put_str(end, ROW_INPUT, COLOR(PANEL, DIM), !f_n_typed ? "" : f_game ? ".pgn" : ".fen"),
                 ROW_INPUT);
    set_cursor(1, end, ROW_INPUT);
    draw_line(ROW_MSG, COLOR(PANEL, WARN), message);
    draw_help("Up/Down choose  Enter load  Esc close", "Or type a name, and Enter: save it.",
              "Left/Right: save the position or game.", "Del erases a letter.");
}

static void draw_all(void)
{
    draw_board();
    int col = put_str(PX, ROW_TITLE, COLOR(PANEL, BRIGHT), "nice_chess ");
    clear_to_end(put_str(col, ROW_TITLE, COLOR(PANEL, BRIGHT), nice_chess_version), ROW_TITLE);
    draw_players();
    if (filing)
    {
        draw_files();
        return;
    }
    draw_status();
    draw_level();
    draw_ponder();
    draw_info();
    draw_moves();
    draw_net();
    draw_input();
    if (editing)
        draw_help("K Q R B N P put  C color  Del empty", "X clear  O opening  S side to move",
                  "Enter play  Esc cancel", "");
    else
        draw_help("Arrows+Enter or e2e4: move  Q quit", "U undo  S switch  R rotate  N new",
                  "+/- level  T time  O book  P ponder", "Z setup  W files  Y tablebase  ? hint");
}

/***************************************************************
 * The console: the keys, and the log of the moves
 ***************************************************************/
static int pushed_back = K_NONE;
static int live;                   // The input is a keyboard (see the top)

// The log goes to the console's register itself, not through
// nice_putc: under the monitor on the board, nice_putc prints on the
// screen too, where the board is (NiceMonMEGA65's monitor/README.md).
static void console_putc(int c)
{
    nice_poke(NICE_CONSOLE, (unsigned) c);
}

static void console_print(const char *s)
{
    while (*s)
        console_putc(*s++);
}

static int read_byte(void)
{
    int c = pushed_back;
    if (c != K_NONE)
    {
        pushed_back = K_NONE;
        return c;
    }
    c = platform_pollc();
    if (c == K_NONE)
        live = 1;
    return c;
}

// The byte after an ESC: the rest of a key's bytes may still be on
// their way from a keyboard, so this waits up to 20 ms for one.
static int read_byte_soon(void)
{
    uint32_t t0 = platform_micros();
    int c;
    while ((c = read_byte()) == K_NONE && platform_micros() - t0 < 20000)
        ;
    return c;
}

// The next key, K_NONE if none waits, or K_END.
static int poll_key(void)
{
    int c = read_byte();
    if (c == '\n')
        return K_ENTER;
    if (c != K_ESC)
        return c;

    // Esc alone, or the start of the bytes of a key: ESC [ A for Up,
    // ESC [ 1 5 ~ for F5, ESC O P for F1.
    int d = read_byte_soon();
    if (d != '[' && d != 'O')
    {
        pushed_back = d;
        return K_ESC;
    }
    int e = read_byte_soon();
    switch (e)
    {
        case 'A': return K_UP;
        case 'B': return K_DOWN;
        case 'C': return K_RIGHT;
        case 'D': return K_LEFT;
        default: break;
    }
    while (e >= '0' && e <= '9')
        e = read_byte_soon();
    return K_OTHER;
}

// The keys typed while the engine thought, for after its move.
#define AHEAD 16
static int ahead[AHEAD];
static int n_ahead;

static int wait_key(void)
{
    if (n_ahead)
    {
        int k = ahead[0];
        for (int i = 1; i < n_ahead; ++i)
            ahead[i - 1] = ahead[i];
        --n_ahead;
        return k;
    }
    // K_NONE when a side's time runs out, for the screen to show it.
    // K_NONE too when the other board's message changed the screen.
    int k, was = flagged;
    while ((k = poll_key()) == K_NONE && flagged == was)
    {
        clock_tick();
        fanfare_poll();
        if (remote_service(0))
            return K_NONE;
    }
    return k;
}

// What the move m of view, in SAN, sounds with.
static int move_kind(move_t m, const char *san)
{
    int kind = san[0] == 'O' ? MOVE_CASTLES : MOVE_PLAIN, takes = 0;
    for (const char *s = san; *s; ++s)
    {
        if (*s == '+')
            return MOVE_CHECKS;
        if (*s == '=')
            kind = MOVE_PROMOTES;
        takes |= *s == 'x';
    }
    // En passant takes a pawn that is not on the square it goes to.
    char buf[8];
    engine_move_to_str(m, buf);
    if (takes && view.piece[sq_index(buf[2] - 'a', buf[3] - '1')] == EM)
        kind = MOVE_EN_PASSANT;
    return kind;
}

static void log_move(move_t m)
{
    char buf[8];
    engine_move_to_str(m, buf);
    console_print("move ");
    console_print(buf);
    console_putc('\n');
}

/***************************************************************
 * The game
 ***************************************************************/
static void clear_selection(void)
{
    selected = -1;
    for (int i = 0; i < 64; ++i)
        targets[i] = 0;
}

// Writes the result of the game to the console.
static void autosave(void);

static void log_result(void)
{
    console_print("result ");
    console_print(status_text(game_result()));
    console_putc('\n');
    autosave();
    fanfare_start(); // After the card, which could hold up fanfare_poll
}

static void ponder_hit(void);
static void remote_moved(int side, move_t m);

// Keeps the seconds left on the clock of side, 0 white or 1 black, which
// has just moved, for the PGN's [%clk].
static void record_clock(int side)
{
    uint32_t limit = clock_limit(side);
    played_clk[n_played - 1] = limit > clock_secs[side] ? limit - clock_secs[side] : 0;
}

// Plays a move, unless the mover's time ran out first, and gives the
// mover the increment. While the engine ponders, the player's move is
// a hit, which the search goes on with, or a miss, which stops it.
static void play(move_t m)
{
    if (pondering)
    {
        if (m == expected)
            ponder_hit();
        else
            ponder_miss = m;
        return;
    }
    clock_tick();
    if (flagged)
        return;
    int side = view.side < 0;
    char san[ENGINE_SAN_MAX];
    engine_move_to_san(m, san);
    if (n_played >= MAX_PLAYED || engine_make_move(m))
    {
        message = "The game is too long.";
        return;
    }
    copy_san(played_san[n_played], san);
    played[n_played++] = m;
    clock_bonus[side] += controls[control].inc;
    record_clock(side);
    int kind = move_kind(m, san);
    snapshot(&view);
    log_move(m);
    move_sound(game_result() == ENGINE_PLAYING ? kind : MOVE_PLAIN);
    if (game_result() != ENGINE_PLAYING)
        log_result();
    remote_moved(side ? -1 : 1, m);
}

// A new game from the engine's position: the moves, the clocks, and
// the state of remote play start again.
static void reset_game(void)
{
    editing = 0;
    filing = 0;
    asking = 0;
    n_played = 0;
    char fen[ENGINE_FEN_MAX];
    engine_start_fen(fen);
    first_number = files_first_move(fen, &first_black);
    for (int i = 0; i < 2; ++i)
        clock_secs[i] = clock_rest[i] = clock_bonus[i] = 0;
    flagged = 0;
    clock_on = 0;
    expected = 0;
    snapshot(&view);
    game_seed = platform_seed();
    clock_last = platform_micros();
    have_info = 0;
    r_over = r_undo_in = r_draw_in = r_undo_out = r_draw_out = r_fen_wait = 0;
    clear_selection();
}

static void new_game(void)
{
    engine_new_game();
    set_up = 0;
    reset_game();
}

// Takes back moves until it is the player's turn again, at least one.
static void undo(void)
{
    if (n_played == 0)
    {
        message = "Nothing to take back.";
        return;
    }
    do
    {
        engine_undo();
        --n_played;
    } while (n_played > 0 && engine_side_to_move() != human);
    snapshot(&view);
    expected = 0; // It was of the position before
    have_info = 0;
    clear_selection();
}

/***************************************************************
 * The engine's move
 ***************************************************************/
// The engine's time is that of its clock, in ms, which does not wrap
// as platform_micros does, after 79 seconds of steps in niceemu.
static uint32_t start_time, soft_time, hard_time;

static uint32_t clock_ms(int side)
{
    return clock_secs[side] * 1000 + clock_rest[side] / (platform_clock_second() / 1000);
}

static uint32_t elapsed(void)
{
    return clock_ms(clock_side) - start_time;
}

static int handle_key(int k);

static int stop_search(void)
{
    if (pondering)
    {
        // The keys are read, as between moves, a key at a time: first
        // those typed while the engine thought. A key that stops the
        // search stays in ahead, or goes there, for after it.
        clock_tick();
        if (flagged)
            return 1;
        // The other board's move is a hit or a miss, as the player's;
        // another message stops the search, and waits.
        if (net_open && remote_service(1))
        {
            if (!pondering)
                return 0;
            if (ponder_stop || ponder_miss)
                return 1;
        }
        int queued = n_ahead > 0;
        int k = queued ? wait_key() : poll_key();
        if (k == K_NONE)
            return 0;
        if (k == K_END)
            ponder_stop = 1;
        else
        {
            handle_key(k);
            if (!ponder_stop && !ponder_miss)
                draw_all();
        }
        if (ponder_stop && queued)
        {
            for (int i = n_ahead; i > 0; --i)
                ahead[i] = ahead[i - 1];
            ahead[0] = k;
            ++n_ahead;
        }
        else if (ponder_stop && n_ahead < AHEAD)
            ahead[n_ahead++] = k;
        return ponder_stop || ponder_miss || !ponder_on;
    }
    clock_tick();
    if (net_open)
        remote_poll(); // The ACKs and resends; a message waits
    if (flagged || elapsed() >= hard_time)
        return 1;
    if (!live)
        return 0;
    int k = poll_key();
    if (k == K_ESC)
        return 1;
    if (k != K_NONE && n_ahead < AHEAD)
        ahead[n_ahead++] = k;
    return hinting && k != K_NONE; // The player goes on
}

// Writes the moves of a principal variation in SAN to san, and
// returns how many it wrote: all, unless the history is full. The
// engine's board is at the root of the search while on_info runs, so
// the moves are made on it, and taken back.
static int pv_san(const engine_info_t *in, char san[][ENGINE_SAN_MAX])
{
    int n = 0;
    while (n < in->pv_len)
    {
        engine_move_to_san(in->pv[n], san[n]);
        if (engine_make_move(in->pv[n]))
            break;
        ++n;
    }
    for (int i = 0; i < n; ++i)
        engine_undo();
    return n;
}

static int on_info(const engine_info_t *in)
{
    if (pondering)
    {
        // The info of the engine's last move stays on the screen.
        ponder_info = *in;
        ponder_n_san = pv_san(in, ponder_san);
        have_ponder_info = 1;
        return 0;
    }
    if (hinting)
    {
        clock_tick();
        return elapsed() >= soft_time;
    }
    info = *in;
    info_n_san = pv_san(in, info_san);
    have_info = 1;
    draw_info();
    clock_tick();
    return elapsed() >= soft_time;
}

// The limits of the time of the engine's move, from now.
static void set_times(void)
{
    clock_tick();
    start_time = clock_ms(clock_side);
    if (control)
    {
        uint32_t limit = clock_limit(clock_side) * 1000;
        uint32_t left = limit > start_time ? limit - start_time : 0;
        hard_time = engine_time_share(left, controls[control].inc * 1000, 0);
        if (hard_time == 0)
            hard_time = 1;
    }
    else
        hard_time = platform_move_time() / (platform_clock_second() / 1000)
                    / level_den[level - 1] * level_num[level - 1];
    hard_time = engine_strength_share(hard_time);
    soft_time = hard_time / 2;
}

static void remote_check(void);

// Plays the move that the search found, and keeps the reply it
// expects, the second move of its principal variation, to ponder on.
static void engine_moved(move_t m)
{
    thinking = 0;
    // After a ponder hit, the other board's move is checked now, with
    // the engine's board back at the position after it.
    remote_check();
    if (!m || game_result() != ENGINE_PLAYING)
        return;
    play(m);
    if (have_info == 1 && info.pv_len >= 2 && info.pv[0] == m)
        expected = info.pv[1];
}

// The engine's strength: the strength of the time control, or with
// none, the noise of the level.
static void set_strength(void)
{
    if (control)
        engine_set_strength(strength, game_seed);
    else
        engine_set_noise(level_noise[level - 1], game_seed);
}

// The tablebase as the level has it: on at level 5, or strength 5 under
// a time control. At the start, and after a change of the level.
static void tablebase_default(void)
{
    tablebase = control ? strength == ENGINE_STRENGTH_MAX : level == 5;
}

// Whether to ask the tablebase for the move of the engine's position,
// which is the engine's to make.
static int ask_tablebase(void)
{
    if (!tablebase)
        return 0;
    if (control)
    {
        int side = engine_side_to_move() < 0;
        if (clock_limit(side) < clock_secs[side] + TABLEBASE_MIN_CLOCK / 1000)
            return 0;
    }
    return tablebase_ready();
}

// Says why the tablebase gave no move.
static void no_tablebase(void)
{
    static char why[48];
    fmt_str(fmt_str(why, "No tablebase: "), tablebase_text());
    message = why;
}

static void think(void)
{
    have_info = 0;
    expected = 0;
    clear_selection();
    move_t m = book && !set_up ? engine_book_move() : 0;
    if (m)
    {
        have_info = 2;
        play(m);
        return;
    }
    thinking = 1;
    draw_all();

    if (ask_tablebase())
    {
        m = tablebase_move();
        if (m)
        {
            have_info = 3;
            fmt_str(info_tablebase, tablebase_text());
            engine_moved(m);
            return;
        }
        no_tablebase();
    }
    set_strength();
    set_times();
    engine_limits_t limits = {0, 0, stop_search};
    engine_moved(engine_search(&limits, on_info));
}

// The player played the expected move: the search becomes the
// engine's, with its time from now. The engine's board has the move.
static void ponder_hit(void)
{
    clock_tick();
    if (flagged)
        return;
    copy_san(played_san[n_played], expected_san);
    played[n_played++] = expected;
    clock_bonus[view.side < 0] += controls[control].inc;
    record_clock(view.side < 0);
    log_move(expected);
    move_sound(move_kind(expected, expected_san));
    view = view_next;
    clock_switch();
    pondering = 0;
    thinking = 1;
    info = ponder_info;
    for (int i = 0; i < ponder_n_san; ++i)
        copy_san(info_san[i], ponder_san[i]);
    info_n_san = ponder_n_san;
    have_info = have_ponder_info;
    clear_selection();
    set_times();
    draw_all();
}

// Searches the position after the expected move until the player
// moves, or presses a key that needs the engine's board, which then
// waits in ahead. The player's keys are read in the search.
static void ponder(void)
{
    move_t e = expected;
    expected = 0;
    engine_move_to_san(e, expected_san);
    if (n_played + 1 >= MAX_PLAYED || engine_make_move(e))
        return;
    if (engine_result() != ENGINE_PLAYING || ask_tablebase())
    {
        engine_undo();
        return;
    }
    snapshot(&view_next);
    expected = e;
    set_strength();
    pondering = 1;
    have_ponder_info = 0;
    ponder_miss = 0;
    ponder_stop = 0;
    draw_ponder();
    engine_limits_t limits = {0, 0, stop_search};
    move_t m = engine_search(&limits, on_info);
    expected = 0;
    if (!pondering)
    {
        engine_moved(m); // A hit
        return;
    }
    // A miss, a key, or the end of the search with no move yet
    pondering = 0;
    engine_undo();
    if (ponder_miss)
        play(ponder_miss);
}

/***************************************************************
 * Remote play: the other board plays the side the player does not
 * have. Its moves come in as the player's do, through play, so a
 * ponder on its time hits or misses as on the player's.
 ***************************************************************/
static int same(const char *a, const char *b)
{
    while (*a && *a == *b)
        ++a, ++b;
    return *a == *b;
}

// The time control as NEW gives it: none, or base+inc in minutes and
// seconds, such as 3+2.
static void tc_name(char *buf, int c)
{
    if (!c)
        fmt_str(buf, "none");
    else
        fmt_uint(fmt_str(fmt_uint(buf, controls[c].base / 60), "+"), controls[c].inc);
}

// The milliseconds left on a side's clock, 1 white or -1 black, under
// a time control, and 0 without one.
static uint32_t ms_left(int color)
{
    if (!control)
        return 0;
    int side = color < 0;
    uint32_t limit = clock_limit(side) * 1000, used = clock_ms(side);
    return limit > used ? limit - used : 0;
}

static void remote_error(void)
{
    r_over = RESULT_ERROR;
    r_fen_wait = 0;
    remote_send("BYE", "");
    log_result();
    ponder_stop = 1;
}

// Compares the FEN after the other board's move with the engine's.
static void remote_check(void)
{
    if (!r_fen_wait)
        return;
    r_fen_wait = 0;
    char fen[ENGINE_FEN_MAX];
    engine_get_fen(fen);
    if (!same(fen, r_fen))
        remote_error();
}

// After play: this side's move goes to the other board, and the other
// board's is checked.
static void remote_moved(int color, move_t m)
{
    if (!r_game || !net_open)
        return;
    if (color != human)
    {
        remote_check();
        return;
    }
    remote_send_move(m, ms_left(color));
    if (r_draw_in)
    {
        remote_send("NO", ""); // A move declines the offer
        r_draw_in = 0;
    }
    r_undo_in = 0; // And refuses to take back: the other board reads the move so
}

// The other board's move: legal in the view, at this ply, and played
// as the player's would be, its FEN checked after it.
static void remote_arrived(const remote_msg_t *m)
{
    move_t mv = m->ply == n_played ? view_move(m->move) : 0;
    char b[8];
    if (mv)
        engine_move_to_str(mv, b);
    if (!mv || !same(b, m->move))
    {
        remote_error();
        return;
    }
    fmt_str(r_fen, m->fen);
    r_fen_wait = 1;
    r_undo_out = 0; // A move after UNDO? refuses it
    play(mv);
}

static void remote_start(int color)
{
    human = color;
    flipped = human < 0;
    new_game();
    r_game = 1;
    r_asked = 0;
}

// Takes back the last move, of either side.
static void undo_one(void)
{
    if (!n_played)
        return;
    engine_undo();
    --n_played;
    snapshot(&view);
    expected = 0;
    have_info = 0;
    clear_selection();
}

static void remote_handle(const remote_msg_t *m)
{
    int playing = r_game && game_result() == ENGINE_PLAYING;
    switch (m->type)
    {
    case REMOTE_HELLO:
    {
        // A board of another version of the protocol is not listed.
        if (m->version != REMOTE_VERSION)
        {
            message = "A board of another version.";
            break;
        }
        int known = 0;
        for (int i = 0; i < n_found; ++i)
            known |= r_found[i] == m->ip;
        if (!known && n_found < MAX_FOUND)
            r_found[n_found++] = m->ip;
        if (!remote_peer())
            remote_connect(m->ip);
        break;
    }
    case REMOTE_NEW:
        remote_connect(m->ip);
        control = 0;
        for (int c = 1; c < N_CONTROLS; ++c)
        {
            char tc[8];
            tc_name(tc, c);
            if (same(tc, m->tc))
                control = c;
        }
        remote_send("ACCEPT", "");
        remote_start(-m->color);
        message = "A new game from the other board.";
        break;
    case REMOTE_ACCEPT:
        if (r_asked)
            remote_start(human);
        break;
    case REMOTE_MOVE:
        if (playing && view.side != human)
            remote_arrived(m);
        break;
    case REMOTE_RESIGN:
        if (playing)
        {
            r_over = RESULT_RESIGN;
            r_loser = -human;
            log_result();
        }
        break;
    case REMOTE_DRAW_OFFER:
        if (!playing)
            break;
        if (r_auto)
            remote_send("NO", "");
        else
        {
            r_draw_in = 1;
            message = "A draw offered: = accepts.";
        }
        break;
    case REMOTE_DRAW_ACCEPT:
        if (playing && r_draw_out)
        {
            r_over = RESULT_AGREED;
            log_result();
        }
        break;
    case REMOTE_UNDO_ASK:
        // Only right after the other board's move, before the reply.
        if (playing && view.side == human && !r_auto && n_played)
        {
            r_undo_in = 1;
            message = "Take back its move? U agrees.";
        }
        else
            remote_send("NO", "");
        break;
    case REMOTE_UNDO_AGREE:
        if (playing && r_undo_out)
        {
            r_undo_out = 0;
            undo_one();
        }
        break;
    case REMOTE_NO:
        if (r_undo_out || r_draw_out)
            message = "Refused.";
        r_undo_out = r_draw_out = 0;
        break;
    case REMOTE_BYE:
        if (playing)
        {
            r_over = RESULT_BYE;
            log_result();
        }
        r_asked = 0;
        break;
    default:
        break;
    }
}

// Takes in the other board's messages. During a ponder, a move is
// played as the player's would be, and any other message stops the
// search and waits for after it. Returns 1 if the screen changed.
static int remote_service(int in_ponder)
{
    if (!net_open)
        return 0;
    int changed = 0;
    if (remote_gone() != r_gone)
    {
        r_gone = !r_gone;
        changed = 1;
    }
    const remote_msg_t *m = remote_poll();
    if (!m)
        return changed;
    if (in_ponder && m->type != REMOTE_MOVE)
    {
        ponder_stop = 1;
        return 1;
    }
    remote_handle(m);
    remote_done();
    return 1;
}

// Nothing is left of a game with the other board, or of what was asked
// of it, when the player leaves it for the next board, or the network.
static void remote_forget(void)
{
    r_game = r_asked = r_auto = 0;
    r_undo_in = r_draw_in = r_undo_out = r_draw_out = 0;
}

// L, leaving: the game goes on against the engine.
static void remote_leave(void)
{
    if (r_game && game_result() == ENGINE_PLAYING)
        remote_send("BYE", "");
    uint32_t t = platform_micros();
    while (remote_pending() && !remote_gone()
           && platform_micros() - t < 2 * platform_clock_second())
        remote_poll();
    remote_close();
    remote_forget();
    net_open = n_found = 0;
    remote_connect(0);
    message = "Left the network.";
}

// L: open the network and look for boards, or the next board that
// answered, or leave.
static void key_net(void)
{
    if (!net_open)
    {
        if (remote_open("full"))
        {
            message = "No network.";
            return;
        }
        net_open = 1;
        n_found = r_gone = 0;
        remote_hello(REMOTE_BROADCAST);
        return;
    }
    if (!remote_peer())
    {
        remote_hello(REMOTE_BROADCAST);
        return;
    }
    if (!r_game || game_result() != ENGINE_PLAYING)
        for (int i = 0; i + 1 < n_found; ++i)
            if (r_found[i] == remote_peer())
            {
                // A NEW that waits for the board before is dropped too.
                remote_connect(r_found[i + 1]);
                remote_forget();
                return;
            }
    remote_leave();
}

// N with another board: ask it for a game, with this side and the time
// control. The game starts at its ACCEPT.
static void key_new_remote(void)
{
    char tc[8];
    tc_name(tc, control);
    r_asked = remote_send_new(human, tc) == 0;
}

// U in remote play: agree to take back the other board's move, or ask
// to take back this side's.
static void key_undo_remote(void)
{
    if (game_result() != ENGINE_PLAYING)
        message = "The game is over.";
    else if (r_undo_in)
    {
        r_undo_in = 0;
        remote_send("UNDO!", "");
        undo_one();
    }
    else if (view.side != human && n_played)
    {
        remote_send("UNDO?", "");
        r_undo_out = 1;
        message = "Asked to take back.";
    }
    else
        message = "Only your move, before the reply.";
}

// =: offer a draw, or accept the other board's offer.
static void key_draw(void)
{
    if (game_result() != ENGINE_PLAYING)
        return;
    if (r_draw_in)
    {
        remote_send("DRAW!", "");
        r_over = RESULT_AGREED;
        log_result();
    }
    else
    {
        remote_send("DRAW?", "");
        r_draw_out = 1;
        message = "A draw offered.";
    }
}

// X: resign.
static void key_resign(void)
{
    if (game_result() != ENGINE_PLAYING)
        return;
    remote_send("RESIGN", "");
    r_over = RESULT_RESIGN;
    r_loser = human;
    log_result();
}

/***************************************************************
 * The keys
 ***************************************************************/

// Makes the typed move, if it is legal.
static void enter_typed(void)
{
    typed[n_typed] = '\0';
    move_t m = view_move(typed);
    if (m && !players_turn())
        m = 0;
    if (m)
        play(m);
    else
    {
        fmt_str(fmt_str(msg_buf, "Not a legal move: "), typed);
        message = msg_buf;
    }
    n_typed = 0;
}

// Enter on the board: pick up the piece under the cursor, or put
// the one picked up on the cursor's square.
static void enter_square(void)
{
    int sq = sq_index(cur_file, cur_rank);
    if (!players_turn())
        return;

    if (selected >= 0 && targets[sq])
    {
        // A promotion by the cursor is to a queen, the first that
        // view_move finds.
        char s[6];
        s[0] = (char) ('a' + selected % 8);
        s[1] = (char) ('1' + selected / 8);
        s[2] = (char) ('a' + cur_file);
        s[3] = (char) ('1' + cur_rank);
        s[4] = '\0';
        clear_selection();
        play(view_move(s));
        return;
    }
    if (sq == selected)
    {
        clear_selection();
        return;
    }
    clear_selection();
    for (int i = 0; i < view.n_moves; ++i)
        if (engine_move_from(view.moves[i]) == sq)
        {
            selected = sq;
            targets[engine_move_to(view.moves[i])] = 1;
        }
    if (selected < 0)
        message = "No move from there.";
}

static void move_cursor(int k)
{
    int up = flipped ? -1 : 1;
    switch (k)
    {
        case K_UP:    cur_rank += up; break;
        case K_DOWN:  cur_rank -= up; break;
        case K_RIGHT: cur_file += up; break;
        case K_LEFT:  cur_file -= up; break;
        default: break;
    }
    if (cur_rank < 0) cur_rank = 0;
    if (cur_rank > 7) cur_rank = 7;
    if (cur_file < 0) cur_file = 0;
    if (cur_file > 7) cur_file = 7;
}

// Whether c can come next in the move being typed.
static int fits_typed(int c)
{
    switch (n_typed)
    {
        case 0: case 2: return c >= 'a' && c <= 'h';
        case 1: case 3: return c >= '1' && c <= '8';
        case 4:         return c == 'q' || c == 'r' || c == 'b' || c == 'n';
        default:        return 0;
    }
}

/***************************************************************
 * Setting up a position (Z; see the top)
 ***************************************************************/
static void start_edit(void)
{
    if (r_game || r_asked)
    {
        message = "Not in remote play.";
        return;
    }
    for (int sq = 0; sq < 64; ++sq)
        ed_piece[sq] = view.piece[sq];
    ed_side = view.side;
    editing = 1;
    expected = 0;
    have_info = 0;
    clear_selection();
}

// The position set up, as FEN, with the castling rights that the kings
// and the rooks on their squares allow.
static void edit_fen(char *buf)
{
    static const char letters[] = "kqrbnp.PNBRQK"; // By piece + 6
    char *p = buf;
    for (int rank = 7; rank >= 0; --rank)
    {
        int empty = 0;
        for (int file = 0; file < 8; ++file)
        {
            int piece = ed_piece[sq_index(file, rank)];
            if (piece == EM)
            {
                ++empty;
                continue;
            }
            if (empty)
                *p++ = (char) ('0' + empty);
            empty = 0;
            *p++ = letters[piece + 6];
        }
        if (empty)
            *p++ = (char) ('0' + empty);
        if (rank)
            *p++ = '/';
    }
    *p++ = ' ';
    *p++ = ed_side > 0 ? 'w' : 'b';
    *p++ = ' ';
    char *rights = p;
    if (ed_piece[4] == WK && ed_piece[7] == WR)   *p++ = 'K';
    if (ed_piece[4] == WK && ed_piece[0] == WR)   *p++ = 'Q';
    if (ed_piece[60] == BK && ed_piece[63] == BR) *p++ = 'k';
    if (ed_piece[60] == BK && ed_piece[56] == BR) *p++ = 'q';
    if (p == rights)
        *p++ = '-';
    fmt_str(p, " - 0 1");
}

// Why the position set up is not legal, or 0. engine_set_fen checks the
// rest: that the side not to move is not in check.
static const char *edit_problem(void)
{
    int kings[2] = {0, 0}, count[2] = {0, 0};
    for (int sq = 0; sq < 64; ++sq)
    {
        int piece = ed_piece[sq];
        if (piece == EM)
            continue;
        count[piece > 0]++;
        if (piece == WK || piece == BK)
            kings[piece > 0]++;
        if ((piece == WP || piece == BP) && (sq < 8 || sq >= 56))
            return "No pawn on the first or last rank.";
    }
    if (kings[0] != 1 || kings[1] != 1)
        return "Each side needs one king.";
    if (count[0] > 16 || count[1] > 16)
        return "At most 16 pieces a side.";
    return 0;
}

// A new game from the engine's position, which Z set up or W loaded,
// with the moves of a loaded game: the player has the side to move, and
// the book is not used.
static void play_set_up(void)
{
    static move_t moves[ENGINE_MAX_GAME];
    char fen[ENGINE_FEN_MAX];
    set_up = 1;
    human = engine_side_to_move();
    flipped = human < 0;

    // The moves of a loaded game, taken back and made again, for their
    // SAN; the clocks start full.
    int n = engine_game_moves(moves);
    for (int i = 0; i < n; ++i)
        engine_undo();
    reset_game();
    for (int i = 0; i < n && n_played < MAX_PLAYED; ++i)
    {
        int side = engine_side_to_move() < 0;
        engine_move_to_san(moves[i], played_san[n_played]);
        engine_make_move(moves[i]);
        played[n_played++] = moves[i];
        record_clock(side);
    }
    snapshot(&view);
    engine_get_fen(fen);
    console_print("position ");
    console_print(fen);
    console_putc('\n');
}

// Plays a new game from the position set up, if it is legal.
static void finish_edit(void)
{
    char fen[ENGINE_FEN_MAX];
    edit_fen(fen);
    const char *problem = edit_problem();
    if (!problem && engine_set_fen(fen, 0))
        problem = "The side not to move is in check.";
    if (problem)
    {
        message = problem;
        return;
    }
    play_set_up();
}

// A key while a position is set up; k is in lower case.
static void edit_key(int k)
{
    static const char opening[] = "RNBQKBNR";
    int sq = sq_index(cur_file, cur_rank);
    switch (k)
    {
        case K_UP: case K_DOWN: case K_RIGHT: case K_LEFT:
            move_cursor(k);
            break;
        case 'k': ed_piece[sq] = ed_color * WK; break;
        case 'q': ed_piece[sq] = ed_color * WQ; break;
        case 'r': ed_piece[sq] = ed_color * WR; break;
        case 'b': ed_piece[sq] = ed_color * WB; break;
        case 'n': ed_piece[sq] = ed_color * WN; break;
        case 'p': ed_piece[sq] = ed_color * WP; break;
        case 'c': ed_color = -ed_color; break;
        case K_BS: case ' ': ed_piece[sq] = EM; break;
        case 'x':
            for (int i = 0; i < 64; ++i)
                ed_piece[i] = EM;
            break;
        case 'o':
            for (int i = 0; i < 64; ++i)
                ed_piece[i] = EM;
            for (int file = 0; file < 8; ++file)
            {
                int piece = WN;
                while (" PNBRQK"[piece] != opening[file])
                    ++piece;
                ed_piece[sq_index(file, 0)] = piece;
                ed_piece[sq_index(file, 1)] = WP;
                ed_piece[sq_index(file, 6)] = BP;
                ed_piece[sq_index(file, 7)] = -piece;
            }
            ed_side = 1;
            break;
        case 's': ed_side = -ed_side; break;
        case K_ENTER: case 'z': finish_edit(); break;
        case K_ESC: editing = 0; break;
        default: message = "Not a key of the setup."; break;
    }
}

/***************************************************************
 * The panel of the files (W): load a position, or save it
 ***************************************************************/
static int name_before(const char *a, const char *b)
{
    while (*a && *a == *b)
        ++a, ++b;
    return (unsigned char) *a < (unsigned char) *b;
}

static void copy_name(char *to, const char *from)
{
    while ((*to++ = *from++) != '\0')
        ;
}

// A message of the panel, which is written to the console too, as
// "files TEXT", for the tests under the monitor, where Q leaves no
// screen to compare.
static void file_message(const char *text)
{
    console_print("files ");
    console_print(text);
    console_putc('\n');
    message = text;
}

static void file_error(int err)
{
    file_message(files_error(err));
}

// Opens the panel, with the .fen and .pgn files of the folder, if it is
// there: the first MAX_FILES by name. The console is told if there are
// more.
static void open_files(void)
{
    int h = platform_dir_open();
    if (h < 0)
    {
        file_error(h);
        return;
    }
    char name[64];
    int r;
    f_n = f_total = 0;
    while ((r = platform_dir_next(h, name, sizeof name)) == 1)
    {
        int len = 0;
        while (name[len])
            ++len;
        if (len >= FILES_NAME_MAX || files_kind(name) == FILES_OTHER)
            continue;
        ++f_total;
        if (f_n == MAX_FILES && !name_before(name, f_names[f_n - 1]))
            continue;
        int i = f_n < MAX_FILES ? f_n++ : f_n - 1;   // Of a full list, the last goes
        for (; i > 0 && name_before(name, f_names[i - 1]); --i)
            copy_name(f_names[i], f_names[i - 1]);
        copy_name(f_names[i], name);
    }
    platform_file_close(h);
    if (r < 0)
    {
        file_error(r);
        return;
    }
    if (f_total > f_n)
    {
        char buf[48];
        fmt_cut(buf);
        console_print("files ");
        console_print(buf);
        console_putc('\n');
    }
    filing = 1;
    f_sel = f_top = f_n_typed = f_replace = 0;
    n_typed = 0;
    expected = 0;
    clear_selection();
}

// Writes "WHAT NAME" to the console, and "What NAME." to the message.
static void file_done(const char *what, const char *What, const char *name)
{
    console_print(what);
    console_putc(' ');
    console_print(name);
    console_putc('\n');
    fmt_str(fmt_str(fmt_str(msg_buf, What), name), ".");
    message = msg_buf;
}

// The game's result for the PGN, and its Termination.
static const char *pgn_result(const char **termination)
{
    *termination = 0;
    switch (game_result())
    {
        case ENGINE_CHECKMATE:  return view.side > 0 ? "0-1" : "1-0";
        case ENGINE_STALEMATE:
        case ENGINE_FIFTY:
        case ENGINE_REPETITION:
        case RESULT_AGREED:     return "1/2-1/2";
        case RESULT_TIME:       *termination = "time forfeit";
                                return flagged == 1 ? "0-1" : "1-0";
        case RESULT_RESIGN:     return r_loser > 0 ? "0-1" : "1-0";
        case RESULT_BYE:        *termination = "abandoned"; return "*";
        case RESULT_ERROR:      *termination = "rules infraction"; return "*";
        default:                return "*";
    }
}

// The name of a player in the PGN: the other board's address, the
// engine's with its version and level or strength, or "Player".
static void pgn_player(char *buf, int color)
{
    if (r_game && color != human)
        remote_ip_to_str(remote_peer(), buf);
    else if (engine_plays(color))
    {
        char *p = fmt_str(fmt_str(buf, "nice_chess "), nice_chess_version);
        if (control)
            fmt_uint(fmt_str(p, ", strength "), (uint32_t) strength);
        else
            fmt_uint(fmt_str(p, ", level "), (uint32_t) level);
    }
    else
        fmt_str(buf, "Player");
}

// Writes the game as PGN to the file, or adds it at its end.
static int save_game(const char *name, int append)
{
    char white[64], black[64], tc[24], fen[ENGINE_FEN_MAX];
    pgn_player(white, 1);
    pgn_player(black, -1);
    fmt_uint(fmt_str(fmt_uint(tc, controls[control].base), "+"), controls[control].inc);
    engine_start_fen(fen);
    files_game_t g;
    g.white = white;
    g.black = black;
    g.result = pgn_result(&g.termination);
    g.time_control = control ? tc : 0;
    g.start_fen = fen;
    g.san = (const char (*)[ENGINE_SAN_MAX]) played_san;
    g.clk = control ? played_clk : 0;
    g.n = n_played;
    return files_save_pgn(name, &g, append);
}

// At the end of a game: adds it to games.pgn, if there are files.
static void autosave(void)
{
    int r = save_game("games.pgn", 1);
    if (r == 0)
    {
        console_print("saved games.pgn\n");
        message = "The game is added to games.pgn.";
    }
    else if (r != PLATFORM_E_NOFILES)
        file_error(r);
}

static void save_file(void)
{
    char name[FILES_NAME_MAX];
    f_typed[f_n_typed] = '\0';
    int r = files_name(f_typed, f_game ? ".pgn" : ".fen", name);
    if (r)
    {
        file_error(r);
        return;
    }
    if (!f_replace && files_exists(name))
    {
        f_replace = 1;
        file_message("It is there: Enter again replaces it.");
        return;
    }
    r = f_game ? save_game(name, 0) : files_save_fen(name);
    if (r)
    {
        file_error(r);
        return;
    }
    filing = 0;
    file_done("saved", "Saved ", name);
}

static void load_file(void)
{
    if (r_game || r_asked)
    {
        file_message("Not in remote play.");
        return;
    }
    files_pgn_t info;
    int pgn = files_kind(f_names[f_sel]) == FILES_PGN;
    int r = pgn ? files_load_pgn(f_names[f_sel], &info) : files_load_fen(f_names[f_sel]);
    if (r)
    {
        file_error(r);
        return;
    }
    char name[FILES_NAME_MAX];
    copy_name(name, f_names[f_sel]);
    play_set_up();
    file_done("loaded", "Loaded ", name);
    if (pgn && info.stop == FILES_E_MOVE)
    {
        // "Stopped at Qh5: not legal."
        fmt_str(fmt_str(fmt_str(msg_buf, "Stopped at "), info.word), ": not legal.");
        file_message(msg_buf);
    }
    else if (pgn && info.stop)
        file_error(info.stop);
}

// A key while the panel is open; k is in lower case.
static void files_key(int k)
{
    if (k != K_ENTER && k != ' ')
        f_replace = 0;
    switch (k)
    {
        case K_UP:
            if (f_sel > 0)
                --f_sel;
            break;
        case K_LEFT: case K_RIGHT:
            f_game = !f_game;
            break;
        case K_DOWN:
            if (f_sel + 1 < f_n)
                ++f_sel;
            break;
        case K_ESC:
            if (f_n_typed)
                f_n_typed = 0;
            else
                filing = 0;
            break;
        case K_BS:
            if (f_n_typed)
                --f_n_typed;
            break;
        case K_ENTER: case ' ':
            if (f_n_typed)
                save_file();
            else if (f_n)
                load_file();
            else
                message = "Type a name, to save the position.";
            break;
        default:
            if (((k >= 'a' && k <= 'z') || (k >= '0' && k <= '9') || k == '-' || k == '_')
                    && f_n_typed < NAME_TYPED)
                f_typed[f_n_typed++] = (char) k;
            else
                message = "A name has a-z, 0-9, - and _.";
            break;
    }
    if (f_sel < f_top)
        f_top = f_sel;
    if (f_sel >= f_top + FILE_ROWS)
        f_top = f_sel - FILE_ROWS + 1;
}

// Shows m, a move of the engine's position, as the hint: "Hint: Nf3
// (g1f3)", and after it, if it is not from a search, from.
static void show_hint(move_t m, const char *from)
{
    char san[ENGINE_SAN_MAX], coord[8];
    engine_move_to_san(m, san);
    engine_move_to_str(m, coord);
    char *p = fmt_str(fmt_str(msg_buf, "Hint: "), san);
    p = fmt_str(fmt_str(fmt_str(p, " ("), coord), ")");
    if (*from)
        fmt_str(fmt_str(p, ", "), from);
    message = msg_buf;
}

// The move of a short search at full strength, a third of the time of
// level 3, or less when little is left on the player's clock.
static move_t hint_search(void)
{
    engine_set_noise(0, game_seed);
    clock_tick();
    start_time = clock_ms(clock_side);
    hard_time = platform_move_time() / (platform_clock_second() / 1000) / 3;
    if (control)
    {
        uint32_t t = engine_time_share(ms_left(view.side), controls[control].inc * 1000, 0);
        if (t < hard_time)
            hard_time = t ? t : 1;
    }
    soft_time = hard_time / 2;
    hinting = 1;
    engine_limits_t limits = {0, 0, stop_search};
    move_t m = engine_search(&limits, on_info);
    hinting = 0;
    return m;
}

// ?: a hint for the player, from the tablebase, the book, or a search
// (see the top). The engine's board is at the player's position.
static void key_hint(void)
{
    move_t resume = hint_resume;
    hint_resume = 0;
    if (r_game)
    {
        message = "Not in remote play.";
        return;
    }
    if (!players_turn())
    {
        message = "It is not your move.";
        return;
    }
    message = "Looking for a hint...";
    draw_all();
    move_t m = 0;
    const char *from = "";
    if (ask_tablebase())
    {
        m = tablebase_move();
        from = m ? tablebase_text() : "";
        if (!m)
        {
            no_tablebase(); // Shown during the search
            draw_input();
        }
    }
    if (!m && book && !set_up)
    {
        m = engine_book_move();
        from = m ? "book" : "";
    }
    if (!m)
        m = hint_search();
    clock_tick();
    if (flagged)
        message = "";
    else if (m)
        show_hint(m, from);
    if (resume && !flagged)
        expected = resume; // The main loop ponders on it again
}

// N, T, and Q ask first if there is a game, or a position set up, to lose.
// Returns true if k did.
static int ask(int k, const char *question)
{
    if (game_result() != ENGINE_PLAYING || !(n_played || set_up))
        return 0;
    asking = k;
    message = question;
    return 1;
}

// Q: leaves a blank screen, for the monitor on the board, in its
// colors, white on black, as nice_screen_clear writes them. The end of
// the input keeps the screen instead, for the tests.
static void quit(void)
{
    nice_poke(FONT_BASE, 0);
    nice_screen_clear();
}

// N, or Y after its question: a new game, or in remote play, the offer
// of one.
static void key_new(void)
{
    if (net_open && remote_peer())
        key_new_remote();
    else
        new_game();
}

// T, or Y after its question: the next time control, and a new game.
static void key_time(void)
{
    r_game = 0;
    control = (control + 1) % N_CONTROLS;
    tablebase_default();
    new_game();
}

// + and -: the level, or under a time control, the strength, 1 to 5.
static void key_level(int k)
{
    static char said[32];
    int *n = control ? &strength : &level;
    int d = k == '+' ? *n < 5 : -(*n > 1);
    *n += d;
    if (d)
        tablebase_default();
    char *p = fmt_uint(fmt_str(said, control ? "Strength " : "Level "), (uint32_t) *n);
    fmt_str(p, d ? " of 5." : k == '+' ? " is the strongest." : " is the weakest.");
    message = said;
}

// Handles a key. Returns 0 to quit.
static int handle_key(int k)
{
    int asked = asking;
    asking = 0;
    message = "";
    if (k >= 'A' && k <= 'Z')
        k += 'a' - 'A';

    if (asked && k == 'y')
    {
        if (pondering)
        {
            asking = asked; // Y again after the search, from ahead
            ponder_stop = 1;
        }
        else if (asked == 'n')
            key_new();
        else if (asked == 't')
            key_time();
        else
        {
            quit();
            return 0;
        }
    }
    else if (asked && (k == 'n' || k == K_ESC))
        ;
    else if (editing)
        edit_key(k);
    else if (filing)
        files_key(k);
    else if (k >= K_UP && k <= K_LEFT)
        move_cursor(k);
    else if (k == K_ESC)
    {
        n_typed = 0;
        clear_selection();
    }
    else if (k == K_BS)
    {
        if (n_typed)
            --n_typed;
    }
    else if (k == K_ENTER || k == ' ')
    {
        if (n_typed >= 4)
            enter_typed();
        else if (n_typed)
            message = "Type a move such as e2e4.";
        else
            enter_square();
    }
    else if (fits_typed(k))
    {
        typed[n_typed++] = (char) k;
        clear_selection();
    }
    else if (n_typed)
        message = "Type a move such as e2e4.";
    else if (pondering && (k == 'u' || k == 's'
                           || k == 'l' || k == 'x' || k == 'z' || k == 'w' || (k == 'm' && r_game)))
        ponder_stop = 1; // After the search, from ahead
    else if (pondering && k == '?' && !r_game)
    {
        ponder_stop = 1; // As above, and then the ponder starts again
        hint_resume = expected;
    }
    else switch (k)
    {
        case 'q':
            if (ask(k, "Quit? Y or N"))
                break;
            quit();
            return 0;
        case 'u':
            if (r_game)
                key_undo_remote();
            else
                undo();
            break;
        case 'n':
            if (!ask(k, "New game? Y or N"))
                key_new();
            break;
        case 'r': flipped = !flipped; break;
        case 's':
            if (r_game)
            {
                message = "Not in remote play.";
                break;
            }
            human = -human;
            flipped = human < 0;
            clear_selection();
            break;
        case 't':
            if (r_game && game_result() == ENGINE_PLAYING)
            {
                message = "Not during a remote game.";
                break;
            }
            if (!ask(k, "New time control and game? Y or N"))
                key_time();
            break;
        case 'l': key_net(); break;
        case 'm':
            if (r_game)
                r_auto = !r_auto;
            break;
        case '=':
            if (r_game)
                key_draw();
            break;
        case 'x':
            if (r_game)
                key_resign();
            break;
        case '+':
        case '-': key_level(k); break;
        case 'o': book = !book; break;
        case 'p':
            ponder_on = !ponder_on;
            message = ponder_on ? "Ponder on." : "Ponder off.";
            break;
        case 'y':
            tablebase = !tablebase;
            message = tablebase ? "Tablebase on." : "Tablebase off.";
            break;
        case '?': key_hint(); break;
        case 'z': start_edit(); break;
        case 'w': open_files(); break;
        default: break;
    }
    return 1;
}

int main(void)
{
    human = 1;
    cur_file = 4;
    cur_rank = 1;
    live = platform_on_board();
    tablebase_default();
    engine_book_seed(platform_seed());
    font_init();
    clear_below();
    new_game();

    while (1)
    {
        clock_switch();
        draw_all();
        if (!editing && !filing && game_result() == ENGINE_PLAYING && engine_plays(view.side))
        {
            think();
            continue;
        }
        if (!editing && !filing && expected && ponder_on && game_result() == ENGINE_PLAYING)
        {
            ponder();
            continue;
        }
        int k = wait_key();
        if (k == K_NONE)
            continue;
        if (k == K_END || !handle_key(k))
            break;
    }
    if (net_open)
        remote_leave();
    set_cursor(0, 0, 0);
    char fen[ENGINE_FEN_MAX];
    engine_get_fen(fen);
    console_print("fen ");
    console_print(fen);
    console_putc('\n');
    return 0;
}
