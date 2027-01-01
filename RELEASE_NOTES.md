# Release notes

The releases of nice_chess, newest first. Each section lists the changes
since the one before that a player or a user of the builds can see.
[doc/HISTORY.md](https://github.com/MJoergen/nice_chess/blob/main/doc/HISTORY.md)
has the full story, and
[doc/RELEASE.md](https://github.com/MJoergen/nice_chess/blob/main/doc/RELEASE.md)
how a release is made.

A release is named `Vmajor.minor`, and its files are
`nice_chess-Vmajor.minor.tar.gz` and `SHA256SUMS`
([README.md](README.md#download)). Each section names the nice_cpu tag
the release is built with, and the NiceMonMEGA65 release it was
checked on.

## V1.7 (not released)

New colors, a sound for each move, the tablebase at any level, and an
engine that avoids draws.

**What it needs**

- The same as V1.6. The sound needs nothing more: a machine without a
  sample player plays without it.

**The windowed front end**

- The colors are those of `chess.bas`, of NiceMonMEGA65's examples:
  light yellow on black, a darker board, and both sides' pieces filled,
  white's in light yellow and black's in black.
- Each move sounds as a wooden piece put on the board, castling
  as two, and a check, an en passant capture, and a promotion with a few
  short notes of their own after it. The end of a game sounds as a short
  fanfare.
- Y turns the tablebase on or off at any level, where it was asked at
  level 5 alone. It is on at first at level 5, or strength 5 under a
  time control, and off below. A new game keeps the choice, and a new
  level, strength, or time control sets it as at first. The row of
  pondering shows it.
- ? shows a hint, a good move for you: from the tablebase, if it is on,
  else from the opening book, else from a short search at full strength.
- N, T, and Q ask before they end a game, and Y says yes.
- P says if pondering is on or off, as Y does for the tablebase, and
  + and − say the new level or strength.

**The engine**

- It avoids a draw at a small cost: a draw counts as 25 centipawns
  against it. The new UCI option `Contempt`, 0 to 100, changes that,
  and 0 is as in V1.6.
- It searches the same moves in 13.6% fewer steps. On the board, 5
  seconds a move are about 200000 nodes, where 176000.

## V1.6 (2026-12-28)

Positions and games in files, a setup of a position, the moves in
SAN, and the move from Lichess's tablebase in the endgame. The engine
searches as in V1.5, but on the Nexys4DDR with a larger transposition
table.

**What it needs**

- The same as V1.5: the MEGA65 builds and the Nexys4DDR's need the
  monitor of NiceMonMEGA65 V4.0 or later, and the builds for niceemu
  the niceemu of nice_cpu V4.0. From the SD card:
  `RUN "nice_chess-V1.6.bin"`.
- The files need the folder `NICE/CHESS` on the card, made with a PC:
  the monitor makes no folders.
- The tablebase needs NiceMonMEGA65 V4.0.1 or later (below).

**Moves in SAN** (#35, #5)

- The windowed front end shows the moves of the game and the principal
  variation in SAN, such as `Nf3` and `O-O`. A move is still typed in
  coordinate notation, such as `e2e4`, as N, B, R, Q, and K are keys of
  their own.
- The text front end takes a move in SAN too, after `move` or alone.
  What it writes stays in coordinate notation, as UCI has it.
- A game that starts with black to move shows `1. ...` and black's
  move in the list (#38).

**Setting up a position** (#35)

- Z in the windowed front end sets up a position, from the one on the
  board: K, Q, R, B, N, and P put a piece, C changes its color, INST/DEL
  or Space empties a square, X clears the board, O sets up the opening
  position, and S changes the side to move. RETURN, or Z again, plays
  from it; ESC leaves the game as it was.
- The castling rights are those that the kings and rooks on their
  squares allow. A position that is not legal is refused, with the
  reason.
- The game from the position is a new game: you have the side to move,
  the clocks start again, and the book is not used. U takes back moves
  to the position, not before it.

**Positions and games in files** (#35)

- W in the windowed front end opens a panel of the `.fen` and `.pgn`
  files of `NICE/CHESS`: the first 128 by name, with a line that says
  so if there are more (#39). RETURN loads the chosen file. A typed name
  saves the position as `NAME.fen`, or, with Left and Right, the game as
  `NAME.pgn`. A file that is there is replaced only after a second
  RETURN.
- Each game that ends is added to `NICE/CHESS/games.pgn`.
- A saved game has the Seven Tag Roster, with the date of the
  real-time clock, SetUp and FEN for a game from a set-up or loaded
  position, TimeControl and the clock after each move under a time
  control, and Termination for a game lost on time or left.
- A PGN file loads its first game, the main line, with its moves, so
  that U takes them back. Comments, variations, NAGs, and a byte order
  mark are skipped. A move that is not legal ends the load after the
  moves before it, and the message names it. A file with no game, such
  as one of prose, leaves the game on the board as it was (#37).
- The text front end has `save NAME` and `load NAME`: a position, or
  with `.pgn` a game.
- Without `NICE/CHESS` on the card, both front ends say so, and W does
  not open.
- The help below the board has four rows, so the list of moves has 8
  rows, where 9.

**The tablebase** (#36)

- At level 5, or strength 5 under a time control, the MEGA65 builds ask
  the tablebase of lichess.org for the move once at most 7 pieces are
  left and neither side may castle, and play it without a search.
  The windowed front end shows `Tablebase: win, DTZ 9` in place
  of the search's line, and does not ponder on a move after which it
  would ask. Y turns the tablebase off, and on again; it is on at
  first.
- The text front end has `tablebase on|off`, and the UCI option
  `Tablebase`, both off at first, for full strength only.
- It needs NiceMonMEGA65 V4.0.1 or later, whose HTTPS it uses, a
  network that reaches the Internet, and the time of day. The board
  gets its address and its DNS server from DHCP; without them, the
  program asks DHCP itself, once. Under V4.0 the engine searches as
  before.
- A lookup takes about 2.4 seconds on the MEGA65 R6. Without an
  answer the engine searches, the front end says why, and it does not
  ask again for a minute. It does not ask with less than a minute on
  its clock.
- Each request sends the position to lichess.org.

**The builds**

- The MEGA65 builds have four pages of linear memory, where three. The
  windowed front end needs 96493 words of the 122842 that the monitor
  gives a program, and the text front end 92397.
- The Nexys4DDR's builds, the minimal build and the peer, have a
  transposition table of 8192 entries, where 256, in the room of the
  monitor's 56K words (#34). Against the old build, at the same 20000
  nodes a move, it scored 61.8% in 200 games, about 83 Elo. The peer's
  wasm stack is 8 KB again, where 4 KB, as the minimal build's. Both
  are optimized for speed (`-O 2`), as the MEGA65's are, where for
  size: a move of 20000 nodes takes about 0.6 seconds, where 0.8. They
  need 40682 and 43260 words of the 57306, and the peer searches to the
  63 plies that the engine allows, where 41.

**From a checkout**

- `make file-test`, in `make test`, tests the files on the host, and
  under NiceMonMEGA65's own ROM in niceemu, on a FAT32 card image. That
  part needs the ROM (`NICEROM`), `mkfs.fat`, and mtools, and is
  skipped without them.
- `make pgn-games` loads and saves the first game of each file of
  `games/`, and compares them with python-chess.
- `make tablebase-test`, in `make test`, tests the lookup on the host
  and under NiceMonMEGA65's ROM in niceemu, and `make tablebase-live`
  at Lichess itself.

Built with nice_cpu V4.0. Checked on a MEGA65 R6 under NiceMonMEGA65
V4.0.1, in a build after it, V4.0.1-10-g23efb68: the files, the
tablebase, `make board-test`, which passed, and `make board-match`, in
which the board won one game by checkmate and drew the other by the
50-move rule, with no illegal move. The minimal build's test passed on
a Nexys4DDR, and `make board-remote` between the two (LOG.md).

## V1.5 (2026-12-20)

The builds for NiceMonMEGA65 V4.0, with nice_cpu V4.0. The engine and
the front ends play as in V1.4.

**What it needs**

- The MEGA65 builds and the Nexys4DDR's need the monitor of
  NiceMonMEGA65 V4.0 or later, where V1.4 needed V3.3. They are built
  with nice_cpu V4.0, at `0x40000`, where the monitor of V4.0 calls a
  program: V1.4's files, at `0x8000`, do not run under it, and V1.5's
  do not run under an older monitor. The builds were checked under
  V4.0.1. From the SD card: `RUN "nice_chess-V1.5.bin"`, or
  `LOAD "nice_chess-V1.5.bin"` and `SYS 0x40000`, where `SYS 0x8000`.
- The builds for niceemu run in the niceemu of nice_cpu V4.0, the
  window build for the windowed front end. A niceemu before V3.5 halts
  at their first instruction with a small constant in one word.
- The host build is for x86_64 Linux, linked statically.

**The builds**

- An instruction with a small constant is one word, from nice_cpu V3.5
  on: the text front end has 17% less code, and a search of 200000
  nodes takes 0.35% fewer steps, with the same move, score, and line.
- On the board, 5 seconds a move are about 176000 nodes, where 175000.

**From a checkout**

- The board targets, `make board-test` and the others, need a checkout
  of NiceMonMEGA65 V4.0 or later, with its submodule nice_cpu.
- `make size` checks the builds against 120K words on the MEGA65 and
  56K on the Nexys4DDR, where 88K and 24K, the RAM that the monitor of
  V4.0 gives a program.
- The Nexys4DDR's player of remote play takes a game to 448 plies, as
  the front ends do, where 336.

Built with nice_cpu V4.0, and checked on a MEGA65 R6 under
NiceMonMEGA65 V4.0.1: `make board-test` passed, and in
`make board-match` the board won one game by checkmate and drew the
other by the 50-move rule, with no illegal move. The minimal build's
test passed on a Nexys4DDR under V4.0.1, and `make board-remote`
between the two.

## V1.4 (2026-12-13)

A fix of the windowed front end on the MEGA65. The engine and the
text front end play as in V1.3.

**What it needs**

- The same as V1.3: the MEGA65 builds and the Nexys4DDR's need the
  monitor of NiceMonMEGA65 V3.3 or later, and the builds for niceemu
  the niceemu of nice_cpu V3.3. From the SD card, as before:
  `RUN "nice_chess-V1.4.bin"`. Under V3.3.1, after a `CD` of BASIC,
  `RUN "/nice_chess-V1.4.bin"`.

**The windowed front end**

- The rows below the board are blank. The screen has 32 rows from
  NiceMonMEGA65 V3.2 on, and the board and the panel take the top 25:
  in V1.3, BASIC's text stayed in the 7 rows below during the game
  ([#33](https://github.com/MJoergen/nice_chess/issues/33)).

**From a checkout**

- `tools/board.py` reads and prints all 32 rows of the screen, and
  `tools/screenshot.py` draws them, where 25. A dump for
  `screenshot.py` has 2560 words of the screen, where 2000.

Built with nice_cpu V3.3, and checked on a MEGA65 R6 under
NiceMonMEGA65 V3.3.1: `make board-test` passed, and in
`make board-match` the board won both games, by checkmate, with no
illegal move. The minimal build's test passed on a Nexys4DDR under
V3.3.1.

## V1.3 (2026-12-12)

The builds for NiceMonMEGA65 V3.3, with nice_cpu V3.3. The engine and
the front ends play as in V1.2.

**What it needs**

- The MEGA65 builds and the Nexys4DDR's need the monitor of
  NiceMonMEGA65 V3.3 or later, where V1.2 needed V2.0. They are built
  with nice_cpu V3.3, which the core of that monitor runs: a jump or a
  call is one word, which halts the core of a monitor before V3.0.
  The builds were checked under V3.3 alone. From the SD card, as
  before: `RUN "nice_chess-V1.3.bin"`.
- Remote play needs an IP address on each board, by DHCP or
  `IP "A.B.C.D"`, as before.
- The minimal build for the Nexys4DDR fits the 24K words that the
  monitor gives a program there from NiceMonMEGA65 V3.1 on, where 26K,
  and was checked under V3.3. V1.2's `nice_chess-nexys-V1.2.bin` does
  not load whole under NiceMonMEGA65 V3.1 or later.
- The builds for niceemu run in the niceemu of nice_cpu V3.3, the
  window build for the windowed front end. A niceemu before V3.0 halts
  at their first jump or call of one word.
- The host build is for x86_64 Linux, linked statically.

**The builds**

- A jump or a call to an address is one word, from nice_cpu V3.0 on:
  the text front end has 12% less code, and a search of 200000 nodes
  takes 0.2% fewer steps, with the same move, score, and line.
- On the board, 5 seconds a move are about 175000 nodes, where 172000.

**From a checkout**

- The Nexys4DDR's player of remote play takes a game to 336 plies, 168
  moves, where 448, so that it loads in the 24K words. It takes a move
  past them as illegal, which ends the game with an error.
- The board targets, `make board-test` and the others, need a checkout
  of NiceMonMEGA65 V3.3 or later, with its submodule nice_cpu.
- `make size` checks the builds against 88K words on the MEGA65 and
  24K on the Nexys4DDR, where 90K and 26K, and that each image ends
  below the words that `LOAD` writes.

Built with nice_cpu V3.3, and checked on a MEGA65 R6 under
NiceMonMEGA65 V3.3: `make board-test` passed, and in
`make board-match` the board won both games, by checkmate, with no
illegal move.

## V1.2 (2026-11-22)

Remote play between two boards, a minimal build for the Nexys4DDR,
and new names for the files of the archive.

**What it needs**

- The MEGA65 builds need the monitor of NiceMonMEGA65 V2.0 or later,
  as before. From V2.2.1 on, BASIC loads and runs them from the SD
  card: `RUN "nice_chess-V1.2.bin"`. Up to V2.2:
  `load nice_chess-V1.2.bin`, then `r`.
- Remote play needs a monitor with the UDP entries, and an IP address
  on each board, by DHCP or `IP "A.B.C.D"`.
- The minimal build for the Nexys4DDR fits the 26K words that the
  monitor gives a program there from NiceMonMEGA65 V2.3.1 on, and was
  checked under V2.4.
- The builds for niceemu need niceemu of nice_cpu V2.0 or later, the
  window build for the windowed front end.
- The host build is for x86_64 Linux, linked statically.

**The files**

- The builds are named by the tag: `mega65/nice_chess-V1.2.bin` and
  `mega65/nice_chess-text-V1.2.bin`, where they were `CHESS.BIN` and
  `CHESST.BIN`, and `niceemu/nice_chess-niceemu-V1.2.bin` and
  `niceemu/nice_chess-text-niceemu-V1.2.bin`.
- `nexys/nice_chess-nexys-V1.2.bin` is new: the minimal build for the
  Nexys4DDR.

**Remote play**

- Two boards on one network play a game against each other over UDP,
  port 4511, each board one side ([README.md](README.md#remote-play)).
- The text front end: `remote` looks for boards, `remote IP` connects
  to one, `new w` or `new b` asks for a game, and `remote auto` lets
  the engine play this side. `undo`, `draw`, and `resign` are asked of
  the other board, and `gone` is printed when it has not answered for
  30 seconds.
- The windowed front end: L looks for boards, and L again chooses the
  next; N asks for a game; M lets the engine play this side; U, =, and X ask to
  take back, offer a draw, and resign.
- A board with another version of the protocol is not played.
- The host's text front end plays remote games too, and waits for the
  network without taking a core.

**The Nexys4DDR**

- `nice_chess-nexys-V1.2.bin`: the same engine, built for size, with a
  transposition table of 256 entries and the book. It has no screen
  and no clock, and speaks a part of UCI on the console. `go` plays a
  move of the book, or searches 20000 nodes, under a second.

Built with nice_cpu V2.2, and checked on a MEGA65 R6 under
NiceMonMEGA65 V2.4.1: `make board-test` passed, and in
`make board-match` the board drew one game, by the 50-move rule, and
won the other, with no illegal move.

## V1.1 (2026-11-13)

A stronger engine, time controls, strengths, and pondering.

**What it needs**

- The MEGA65 builds need the monitor of NiceMonMEGA65 V2.0 or later,
  as they reach the memory through the byte windows, which the monitor
  has from V2.0 on. From the SD card, as before: `load CHESS.BIN`, then
  `r`.
- The builds for niceemu need niceemu of nice_cpu V2.0 or later, the
  window build for the windowed front end.
- The host build is for x86_64 Linux, linked statically.

**The engine**

- PeSTO's material and piece-square tables, for the middle game and
  the end game: about 140 Elo over V1.0's at the same nodes.
- A faster move generator, and the builds with nice_cpu V2.0's
  `--trust-alignment` and `--byte-windows`: the board searches about
  172000 nodes in 5 seconds, against 93000, and reaches depth 8 from
  the opening.
- A mop-up term against a bare king: the engine mates with king and
  rook, or king and queen, and more often with bishop and knight.
- The opening book has 184 lines and 620 positions, against 122 and
  403: answers to the moves Stockfish played out of it.
- Noise in the evaluation, to play weaker: the levels below 5, and the
  strengths below.

**The windowed front end**

- It starts at level 1, the weakest. Levels 1 to 5 now span about 790
  to 2240 Elo on the CCRL 40/4 scale, by `make rate` on 2026-11-12.
- Time controls, by T: none, Blitz 3+2, Rapid 15+10, and Classical
  90+30. A side whose clock reaches 0 loses.
- Under a time control, + and − set a strength, 1 to 5: about 1280 to
  2080 Elo at Blitz.
- Pondering, on at first, and P turns it off.
- Q clears the screen before it returns to the monitor.

**The text front end**

- In UCI: pondering (`go ponder`, `ponderhit`), and the options
  `Strength`, 1 to 5, and `Noise`, 0 to 1000.
- A search with no limit, `go infinite` or `go ponder`, ends at `quit`
  and at the end of the input.

**The board as a lichess bot**

- `tools/screen_uci.py` plays the windowed front end on the board as a
  UCI engine, through its keys, so the board's screen shows the game.
  `tools/lichess_engine.sh` runs it for lichess-bot, with the template
  `tools/lichess-bot.yml`.
  [BOT.md](https://github.com/MJoergen/nice_chess/blob/main/BOT.md)
  says how.

Built with nice_cpu V2.0, and checked on a MEGA65 R3 under
NiceMonMEGA65 V2.0.1: `make board-test` passed, and in
`make board-match` the board drew one game, by the 50-move rule, and
won the other, with no illegal move.

## V1.0 (2026-11-09)

The first release.

**What it needs**

- The MEGA65 builds run under the monitor of NiceMonMEGA65 V1.2.1 or
  later, which gives a program 92K words. The windowed front end draws
  its pieces in the font RAM, which NiceMonMEGA65 has from V1.6 on.
  Under an earlier monitor its squares show no pieces.
- From NiceMonMEGA65 V1.9 on, the monitor loads the MEGA65 builds from
  the folder `NICE` of a FAT32 SD card: `load CHESS.BIN`, then `r`.
- The builds for niceemu need niceemu of nice_cpu V1.6 or later, the
  window build for the windowed front end.
- The host build is for x86_64 Linux, linked statically.

**The engine**

- A port of mchess2: move generation checked by perft, an evaluation by
  material and piece-square tables, and a search by iterative deepening
  with a principal variation search, null-move pruning, late move
  reductions, quiescence, a transposition table, and a history table.
- An opening book of 403 positions.
- On the MEGA65 it takes 5 seconds a move at level 3, and reaches depth
  7 from the opening. At the board's speed, `make rate` gave levels 1
  to 5 about 1600, 1770, 1850, 1980, and 2050 Elo on the CCRL 40/4
  scale on 2026-11-09.

**The front ends**

- The text front end: commands on the console, and UCI after `uci`,
  with the option `OwnBook`.
- The windowed front end, on the 80×25 screen: moves by the arrow keys
  or typed, undo, switch sides, rotate, new game, the level, the book,
  and a clock for each side.
- Both show the version: the banner, the UCI `id name`, and the title
  of the window.
- The archive has the MEGA65 builds as `mega65/CHESS.BIN`, the windowed
  front end, and `mega65/CHESST.BIN`, the text front end.

Built with nice_cpu V1.6, and checked on the MEGA65 under NiceMonMEGA65
V1.9: `make board-test` passed, and the board won both games of
`make board-match`.
