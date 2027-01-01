# History

How nice_chess came to be, after the fact. What is true now is in the
README and `src/README.md`; open items are
[GitHub issues](https://github.com/MJoergen/nice_chess/issues).
Investigations made along the way are in [LOG.md](../LOG.md).

## The plan

nice_chess is a port of [mchess2](https://github.com/MJoergen/mchess2),
a C++ chess engine for a PC (about 4300 lines, 2017), to the NICE CPU of
[nice_cpu](https://github.com/MJoergen/nice_cpu): first to its emulator
niceemu, then to the MEGA65 under the monitor of
[NiceMonMEGA65](https://github.com/MJoergen/NiceMonMEGA65). It was
planned in commit `b9627d1` (the plan is in git as
`doc/PORTING_PLAN.md`) and done in five phases, all on 2026-11-02.

The NICE toolchain compiles C through clang and wasm32 and has no C++
standard library, so the engine was rewritten in C. It started from
`runtime/libc/test/mchess.c` of nice_cpu V1.2, a one-file C version of
an earlier mchess by the same author, and took castling, en passant,
FEN, and the Zobrist keys from mchess2. It was split into a core
without I/O, which builds for NICE and the host alike, and two front
ends, one in text and one on the 80×25 screen.

At the start the MEGA65 gave a program 28K words, and `mchess.c` needed
about 10¹⁰ steps for one move at depth 5, so the plan put memory first
and speed second: one global move stack, `int32_t` everywhere, 32-bit
Zobrist keys, a small transposition table, and an evaluation kept up to
date in make and undo.

## Decisions

1. nice_cpu is pinned to a release, and the pin is raised by hand: V1.2
   at first, V1.6 for the font of #12, and V2.0 after V1.0, for
   `nice_screen_clear` in the monitor's colors (nice_cpu#148). V2.0
   adds 2681 words to the text front end, for the float conversions of
   its `printf`, and changes no output. V2.2 after V1.1, for
   `--memory-bytes` (nice_cpu#165), with which the minimal build for
   the Nexys4DDR (#28) reserves only the memory it uses. V2.2 changes
   no output, and adds 40 words to the text front end. V3.3 after
   V1.2, for NiceMonMEGA65 V3.3, whose core runs it; it changes no
   output, and the text front end has 12% less code. From nice_cpu
   V1.3 on, niceemu's microsecond counter counts the host's time, so
   the tests and tools run it with `--step-time`, where it counts
   steps as before.
2. No copy of mchess2 in this repository. mchess2 is archived, and the
   test suites are fetched from it at commit `65e8855`.
3. More RAM on the MEGA65 was requested from NiceMonMEGA65
   ([NiceMonMEGA65#68](https://github.com/MJoergen/NiceMonMEGA65/issues/68)).
   Its release V1.2.1 gave the MEGA65 128K words, and a program
   under the monitor the words `0x8000` to `0x1EFFF`, 92K, before Phase 4,
   so the size work planned for 28K words was never needed.
4. Coordinate notation (`e2e4`) only. SAN was postponed, as it costs
   code on the board (#5).

## Phases

**Phase 0** (`26a6260`): the Makefile, which fetches nice_cpu and niceemu
at V1.2, and CI. `mchess.c`, unchanged, ran `perft 3` in niceemu.

**Phase 1** (`08c34ca`): the core in `src/engine/`, with castling, en
passant, under-promotion, FEN, 32-bit Zobrist keys, and the game result.
The perft suite, 126 positions, matched on the host to depth 5 and in
niceemu to depth 3. The program was 30860 words, 2188 over the 28K, of
which `printf` was 3727. The quiescence search of `mchess.c`, without
move ordering, took more than 2·10⁹ steps for `go 1` on Kiwipete, and
its mobility evaluation 79% of the steps of a search (LOG.md).

**Phase 2** (`4045538`): MVV-LVA ordering and an evaluation by material
and piece-square tables first, then alpha-beta by iterative deepening
with quiescence, a check extension, a transposition table of 2048
entries, killer moves, and draws inside the tree; the text front end,
and UCI. `go depth 5` from the opening went from 10¹⁰ steps to 46
million. The host build beat random moves 20 of 20 and mchess2 20 of 20
(mchess2 at `65e8855` searches only to level 2); in niceemu the NICE
build played itself to mate in 150 plies.

**Phase 3** (`709717a`): the windowed front end, `src/ui/screen.c`,
with moves by the cursor or typed, the search's info, a move list, and
Esc to make the engine move now. `make screen-game` replays a full game
of 75 moves by its keys in CI. Without `printf` it was 31224 words.

**Phase 4** (`a2b6eb3`): the MEGA65 R6, with NiceMonMEGA65 V1.2.1.
Both front ends fit the 92K words with about 59K to spare, `printf`
included, so they were built as they were, at `0x8000` for the
monitor. The engine runs about 54 million steps a second there (1.85
cycles per instruction, not the 1.43 of nice_cpu's benchmark), so a move
takes 5 seconds and reaches depth 5 from the opening. The tests pass on
the board over Ethernet and the debug UART. The engine, black at level
3, mated the host build in 56 moves in a game played by its keys over
the link (the README's screenshot at the time), and in UCI on the board it
scored 1.5 of 2 against the host build at 5000 nodes a move.

What was left over became issues #2 to #12.

## After the phases

The work from 2026-11-03 to the first release, by subject. The
measurements are in LOG.md, by date.

**The rating** (`e227034`, `ec3089a`, 2026-11-03 and 2026-11-04):
`make rate` plays the host build without asserts at the board's number
of nodes a move against Stockfish's UCI_Elo levels, with cutechess-cli
and Ordo, so that the engine is rated as it plays on the MEGA65,
without the board; `tools/board_uci.py` makes the board itself a UCI
engine of the host. At 83000 nodes a move, the board's 5 seconds then,
600 games gave 1817 ± 30 Elo on the CCRL 40/4 scale, about 1800. On
2026-11-09, 2000 games rated each of the 5 levels (`LEVELS`), as the
seeds of one gauntlet at their shares of the nodes: 1607 to 2054 Elo,
1847 at level 3.

**The search** (`641a6e1` to `8f724d8`, 2026-11-04): the NICE builds
went to `-O 2` (#7), and the transposition table to 16384 entries,
128 KB in a third page of linear memory, once the 92K words allowed it
(#6); then a principal variation search (#4), null-move pruning, a
history table with late move reductions, `for_side` in place of the
products by the side, and lists of each side's pieces in place of a
scan of the board. The text front end hears `stop` during a search
(#9). Each change was measured in niceemu steps, and the search changes
in 2000 games against the build before: null move +71 Elo, history and
LMR +51, PVS +16. Last, the NICE builds dropped wasm's bounds checks,
with the host build's asserts and `CHECK_STATE` as the check in their
place: about 4% fewer steps and 3800 words fewer. From the opening, the
default time of a move reaches depth 7, where Phase 4 reached depth 5;
the board searches about 93000 nodes in its 5 seconds, against 83000.
On 2026-11-05 the board won both games of `make board-match` against
the host build at 5000 nodes a move, over the debug UART.

**The opening book** (`3839229` to `5ba0138`, 2026-11-04): 122 lines
in `src/engine/book.txt`, each with Stockfish's score at its end, make
a table of 403 positions by the engine's own Zobrist keys, which
`tools/mkbook.c` builds on the host. The windowed front end plays from
it at first, and O turns it off; the text front end has `book on`, and
UCI the option `OwnBook`.

**The front ends** (2026-11-04 to 2026-11-08): a clock for each side
in the window (#8, `12ea6d2`), which in niceemu counts steps as the
board's time; the pieces as glyphs in the font RAM (#12, `55970b7`),
which took nice_cpu V1.6, for the font in its emulator's window, and
NiceMonMEGA65 V1.6, for the font RAM on the board; and Q leaves the
screen in the monitor's colors (`eede674`). `make board-stockfish`
plays the board's screen against Stockfish through its keys
(`cf0becb`).

**The release** (`cf94e8b`, 2026-11-06): doc/RELEASE.md, the steps of
a release, and `tools/release.py`, which scripts them: the preflight,
the check on the board and its stamp, the wait for CI, the tag with the
section of RELEASE_NOTES.md as its message, and the workflow that
builds the archive and the GitHub release. The archive has the MEGA65
builds under 8.3 names, as NiceMonMEGA65 V1.9 loads them from the SD
card (`8b4af80`). On 2026-11-09 the check for V1.0 found
that board.py had not followed NiceMonMEGA65 V1.9, whose
`tools/nicelink.py` became `tools/boardlink.py`, and that board_screen
compared the engine's timed moves, which the board's real clock and
niceemu's steps decide differently (`d721171`). With both fixed, the
board passed `make board-test` and won both games of `make board-match`,
under NiceMonMEGA65 V1.9 over the debug UART.

## From V1.0 to V1.1

The work from 2026-11-09 to 2026-11-13, by subject. The measurements
are in LOG.md, by date.

**nice_cpu V2.0** (`89af1a4`, `7a77285`): the pin was raised, and the
NICE builds use two of nicebuild.py's options, `--trust-alignment` and
`--byte-windows` (#21): 16% fewer steps and about 8000 words fewer. The
byte windows need niceemu V2.0 and NiceMonMEGA65 V2.0.

**The engine** (2026-11-10 to 2026-11-13): PeSTO's tables in place of
the hand-set ones (`73dade0`), +142 Elo at equal nodes. `gen_moves`
rewritten for the steps it takes (#21, `501033b`), from 1771 steps a
call to 479; with the options above, the board searches about 172000
nodes in 5 seconds, against 93000. A mop-up term against a bare king
(#20, `e611da8`), and towards the bishop's corner with bishop and
knight (#24, `1e4af5f`). 62 more lines in the book (`f98f270`), from
`tools/analyze.py`'s look at 100 games against Stockfish 2000.
Tried and not kept: a bonus for passed pawns, a penalty for the king's
shelter, and late move reductions without the moves near the king
(#3); each was worth 10 Elo or less, or lost.

**The windowed front end** (2026-11-09 to 2026-11-13): time controls
(#18, `c38a459`); strengths 1 to 5 under them, by noise and a share
of the time (#19, `42be9e1`, `14f70c1`); pondering (#17, `31deae1`,
`6e2dd64`), which the text front end has in UCI too (`4ccf90d`); and
noise at levels 1 to 4 (`724eb49`), so that the levels span about 790
to 2240 Elo, rated against Stockfish by `make rate` on 2026-11-12. It
starts at level 1 (`30cdf21`).

**The board as a lichess bot** (#26, 2026-11-12 and 2026-11-13):
`tools/lichess_engine.sh` and a template of lichess-bot's config
(`0b4fa44`), BOT.md (`1be89f7`), and `tools/screen_uci.py`
(`eee6a74`), which plays the windowed front end through its keys as a
UCI engine. On the board it won a game at 120+2 against the host build,
as lichess-bot drives an engine.

**The review** (2026-11-13): a review of the branch before V1.1 gave
12 findings. Undo did not clear the move the engine expected
(`a34023f`), and a search with no limit did not end at `quit` or at the
end of the input (`4a30fdf`); both are fixed, with tests.

## From V1.1 to V1.2

The work from 2026-11-16 to 2026-11-22, by subject. The measurements
are in LOG.md, by date.

**The files of a release** (#30, `4f74c12`, `4cb55c1`): the builds in
the archive are named by the repository and the tag, such as
`nice_chess-V1.2.bin`, in place of `CHESS.BIN` and `CHESST.BIN`.

**nice_cpu V2.2** (`d1951b0`): the pin was raised for `--memory-bytes`,
which the minimal build needs. The builds change by a few words, and
the steps by 0.003%.

**The Nexys4DDR** (#28, 2026-11-16 to 2026-11-21): a minimal build,
`src/ui/mini.c`, at `-O z` with a transposition table of 256 entries
and the book, which speaks a part of UCI on the console (`4b2096a`).
It searches 20000 nodes a move, under a second. NiceMonMEGA65 V2.4
gives the Nexys4DDR 26K words, and the MEGA65 90K (`317dfbc`).

**Remote play** (#27, 2026-11-16 to 2026-11-17): two boards play a
game against each other over UDP, through the monitor's UDP entries.
The protocol and the host's UDP (`476996d`), the peer, whose engine
plays, on both boards (`1c6d74d`), the text front end's `remote`
commands (`1cc5358`), the windowed front end's keys L, N, M, U, =, and
X (`d412933`), and `make board-remote` (`6f1e1e5`). The R3 against the
Nexys4DDR's peer played to checkmate with the same moves in both logs.

**Loading from BASIC** (#29, `7a22292`): from NiceMonMEGA65 V2.2.1 on,
the monitor's prompt is BASIC, and the README and `tools/board.py`
load and run by `LOAD` and `SYS`, and halt by `HALT`.

**The review** (2026-11-21): a review of the branch before V1.2 gave
11 findings. The Nexys4DDR's peer had no room for its NICE stack, and
now has a wasm stack of 4 KB (`f8c61f0`). A move left the other
board's request to take back standing (`b10025d`), a board that
vanished while it was to move was never gone (`34edb9b`), M during a
ponder played a move after it (`cb31727`), the HELLO! of a second
board was dropped (`0a8ebb1`), L to the next board kept what was asked
of the one before (`f01cef9`), the minimal build did not end a line
at CR (`f6e5978`) and took `go nodes 0` as a search with no limit
(`aa34eaf`), and a board of another version of the protocol was
played (`f87e714`). Each is fixed, with tests where the host can run
them.

**After the review** (2026-11-22): the peer kept the first board that
played it, and now lets go of it after the game (#31, `1930eb8`); and
the host's front ends took a whole core while the network was open,
and now wait in `poll` (#32, `3e3fe44`).

## From V1.2 to V1.3

The work from 2026-12-10 to 2026-12-12, by subject. The measurements
are in LOG.md, by date.

**nice_cpu V3.3** (`9df4b5c`): the pin was raised from V2.2, for
NiceMonMEGA65 V3.3, whose core runs it. From V3.0 on, a jump or a call
to an address is one word: the text front end has 12% less code, and a
search takes 0.2% fewer steps, with the same moves.

**NiceMonMEGA65 V3.3** (`ae88307`): the board builds are for it, and
the older monitors are no longer supported. A jump of one word halts
the core of a monitor before V3.0, and the builds were checked under
V3.3 alone. The board tools use its `tools/nicemon.py` and
`tools/lib/`, where `tools/load.py`. The monitor gives a program 88K
words on the MEGA65 and 24K on the Nexys4DDR, where 90K and 26K, and
`LOAD` writes no word in the last 1K of them, so `make size` checks
the end of the image too. The Nexys4DDR's peer keeps a history of 400
plies, where 512, so that its image ends below that limit: its game
goes to 336 plies.

**The boards** (2026-12-10 to 2026-12-11): under NiceMonMEGA65 V3.3,
`make board-test`, `board-match`, and `board-remote` passed on the R6,
and the minimal build's test on the Nexys4DDR. 5 seconds a move are
about 175000 nodes, where 172000, so the levels' tables stay.

**The review** (2026-12-12): a review of the branch before V1.3 gave 7
findings. The board tools did not look for the submodule nice_cpu of
the NiceMonMEGA65 checkout, which they import from, and now do, and
`release.py preflight` with them. Two comments of the Makefile still
gave the Nexys4DDR 26K words, and the limit of 336 plies was only in
the Makefile and LOG.md. The README names the monitor of V1.3, and
RELEASE_NOTES.md that of each release before.

**The review of the documents** (2026-12-12): a second review before
V1.3, of the documents against the code, gave 8 findings. Six places
named nice_cpu's `SYSTEM.md`, which has been `DEVICES.md` since
2026-11-13. Step 3 of doc/RELEASE.md ran fewer targets than CI. The
README's screenshot was of V1.1, before the row of pondering; it is
now the end of a game in niceemu at level 2, built as V1.3, which the
engine won as black in 54 moves. A comment of the Makefile gave the
debug UART 2000000 baud, where it has 230400 from NiceMonMEGA65 V1.9
on. A jump of one word halts the core of a monitor before V3.0, not of
every older one. CLAUDE.md names the Nexys4DDR, remote play, and the
monitor's version.

## From V1.3 to V1.4

**The rows below the board** (#33, `865ef6d`, 2026-12-13): the screen
has 32 rows from nice_cpu V3.2 and NiceMonMEGA65 V3.2 on, and the
monitor runs a program with BASIC's text still on it. The windowed
front end wrote rows 0 to 24 only, so the text in rows 25 to 31 stayed
during the game. It now blanks them once, at its start. The test
`mega65_screen_full` starts it on a screen full of text, and the board
tools read all 32 rows.

**NiceMonMEGA65 V3.3.1** (2026-12-13): it changes nothing that the
builds or the board tools use, so V3.3 or later stays what they need,
and the pin of nice_cpu stays V3.3, which its core runs. The README
says how to load after BASIC's new `CD`.

**The boards** (2026-12-13): under NiceMonMEGA65 V3.3.1, `make
release-check` passed on the R6, the minimal build's test on the
Nexys4DDR, and `make board-remote` between the two: 119 plies, won by
the R6 by checkmate.

## From V1.4 to V1.5

The work of 2026-12-20. The measurements are in LOG.md.

**nice_cpu V4.0** (`3d4f5c8`): the pin was raised from V3.3, for
NiceMonMEGA65 V4.0 and V4.0.1, whose cores run it. A program under a
monitor is built at `0x40000`, where `0x8000`. From V3.5 on, an
instruction with a small constant is one word: the text front end has
17% less code, and a search takes 0.35% fewer steps, with the same
moves.

**NiceMonMEGA65 V4.0** (`3cf2561`): the board builds are for it, and
the older monitors are no longer supported: a monitor of V4.0 does
not call a program at `0x8000`, and an older one does not call one at
`0x40000`. The monitor gives a program 120K words on the MEGA65 and
56K on the Nexys4DDR, where 88K and 24K, and `make size` checks the
new limits. The Nexys4DDR's peer keeps a history of 512 plies again,
where 400, and its game goes to 448 plies.

**The boards** (2026-12-20): under NiceMonMEGA65 V4.0.1, `make
release-check` passed on the R6, the minimal build's test on the
Nexys4DDR, and `make board-remote` between the two. 5 seconds a move
are about 176000 nodes, where 175000, so the levels' tables stay.

## From V1.5 to V1.6

The work of 2026-12-20 to 2026-12-28. The measurements are in LOG.md.

**Moves in SAN** (#35, #5, `3ac0079`, `10c7398`): the engine writes and
reads SAN, which PGN needs. The windowed front end shows it in the list
of moves and the principal variation, and the text front end takes it.
What the text front end writes stayed in coordinate notation, as UCI
has it. The MEGA65's builds got four pages of linear memory, where
three. The list of a game that starts with black to move was wrong, and
was mended (#38, `8be5211`).

**Positions and games in files** (#35): Z sets up a position
(`574fea9`), and W opens a panel of the files of `NICE/CHESS`, for
positions as FEN (`1f5f6a5`) and games as PGN (`3f84ded`, `a0c01a0`).
The monitor's file entries do the work on the card. `make file-test`
runs them under the monitor's own ROM in niceemu. A review found that
a PGN file without a game replaced the game on the board (#37,
`1ba6a3a`), and that the panel listed 32 files and did not say so (#39,
`0272ea6`).

**The tablebase** (#36, `cf19c27`): with at most 7 pieces left, the
MEGA65's builds ask Lichess's tablebase for the move, through the
HTTPS of NiceMonMEGA65 V4.0.1. On the R6 a lookup took about 2.4
seconds. A load over the debug link forgets the DNS server, so the
program now asks DHCP itself, once (`c37ce22`).

**The Nexys4DDR** (#34): with the monitor's 56K words, the minimal
build and the peer got a transposition table of 8192 entries, where
256 (`573c36b`), worth 83 +/- 44 Elo at equal nodes, and `-O 2`, where
`-O z` (`67a88e0`), 23% fewer steps. The peer's wasm stack is 8 KB
again (`3f4ce4b`).

**The boards** (2026-12-28): under V4.0.1-10-g23efb68, a build of
NiceMonMEGA65 after V4.0.1, `make release-check` passed on the R6, the
minimal build's test on the Nexys4DDR, and `make board-remote` between
the two.

## From V1.6 to V1.7

The work from 2026-12-30 on. The measurements are in LOG.md.

**Contempt** (`2ebfc8d`): a draw costs the engine 25 centipawns, where
0, as in `chess.bas` of NiceMonMEGA65. In 1000 games against a
contempt of 0, the draws were 16.2%, where 20.8%, with no loss of
strength that the match shows.

**The windowed front end**: the colors of `chess.bas` (`d419382`), a
sound for each move (`ecf7003`) and a fanfare at the end of a game
(`352cdf3`), the tablebase on or off at any level (`03d2e2c`), and a
hint for the player (`1c8f126`). Playing it on the R6 led to more: sounds
for check, castling, promotion, and en passant (`3abf412`), a question
before N, T, and Q end a game, and messages for P, `+`, and `-`
(`6b31067`).

**Fewer legality tests** (`39d4ebe`): the question was whether some
functions should be in NICE assembly. The steps were spread over too
many of them, so the C was changed instead: most moves are found legal
without `is_attacked`, and `undo_move` takes the sums from the history.
That is 13.6% fewer steps for the same search. On the R6, 5 seconds a
move are about 200000 nodes, where 176000, and `NODES` of `make rate`
is 200000 (`241a6ee`).

**Delta pruning** (2027-01-01): tried in quiescence, and not kept, as
it lost a match of 2000 games by 12 +/- 13 Elo. The ideas left are in
#40.

**The boards** (2027-01-01): under NiceMonMEGA65 V4.1, `make
release-check` passed on the R6, the minimal build's test on the
Nexys4DDR, and `make board-remote` between the two.
