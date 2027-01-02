# nice_chess

[![CI](https://github.com/MJoergen/nice_chess/actions/workflows/test.yml/badge.svg)](https://github.com/MJoergen/nice_chess/actions/workflows/test.yml)

A simple chess engine for the NICE system

It runs on the MEGA65 with the board shown on
the screen, and moves entered by the keyboard. It is a port of the
[mchess2](https://github.com/MJoergen/mchess2) engine;
[doc/HISTORY.md](https://github.com/MJoergen/nice_chess/blob/main/doc/HISTORY.md)
tells how it was done.

![The windowed front end in niceemu, after the engine mated as black](doc/screenshot.png)

## Download

Each [release](https://github.com/MJoergen/nice_chess/releases) has
`nice_chess-TAG.tar.gz`, where TAG is the release, such as `V1.0`, and
`SHA256SUMS`. [RELEASE_NOTES.md](RELEASE_NOTES.md) says what changed
in each, and what it needs. The archive's directory has:

- `mega65/`: both front ends for the MEGA65:
  `nice_chess-TAG.bin`, the windowed front end, and
  `nice_chess-text-TAG.bin`, the text front end. Up to V1.1 they were
  `CHESS.BIN` and `CHESST.BIN`.
- `niceemu/`: both front ends for niceemu (In niceemu, below):
  `nice_chess-niceemu-TAG.bin` and `nice_chess-text-niceemu-TAG.bin`.
  They are built for niceemu alone, and do not run under the MEGA65's
  monitor.
- `nexys/nice_chess-nexys-TAG.bin`: the minimal build, for the
  Nexys4DDR under NiceMonMEGA65's monitor (On the Nexys4DDR, below).
- `linux-x86_64/nice_chess`: the text front end on the host, linked
  statically: the same commands at a terminal, and a UCI engine for a
  chess GUI.

The front ends show their version: the title of the window, the
banner of the text front end, and its UCI `id name`.

## On the MEGA65

`nice_chess-TAG.bin` runs on the MEGA65 under the monitor of
[NiceMonMEGA65](https://github.com/MJoergen/NiceMonMEGA65): V4.0 or
later, from the release V1.5 on. [RELEASE_NOTES.md](RELEASE_NOTES.md)
names the monitor of each release before. BASIC's `LOAD` loads it from
a FAT32 SD card, so the board needs no host.

On a PC, make the folder `NICE` in the root of the card and copy
`mega65/nice_chess-TAG.bin` from the release into it. Put the card in
the MEGA65 and type at BASIC's `READY.`, with the release's tag, such
as:

    LOAD "nice_chess-V1.5.bin"
    SYS 0x40000

`RUN "nice_chess-V1.5.bin"` does both. BASIC's `CD` sets the folder where the names start: after one, type a
`/` before the name, as in `RUN "/nice_chess-V1.5.bin"`, or `CD "/"`
first.

## On the Nexys4DDR

Under NiceMonMEGA65's monitor the Nexys4DDR gives a program 56K words,
too few for the front ends. `nice_chess-nexys-TAG.bin` is a minimal
build for it: the same engine, with a transposition table of 8192
entries and the opening book. It has no
screen and no clock. On the console it speaks a part of UCI: `uci`,
`isready`, `ucinewgame`, `position startpos|fen FEN [moves M...]`,
`go [nodes N]`, and `quit`. `go` plays a move of the book, or searches
20000 nodes, under a second. Where the game has ended, `go` replies
with `info string result` and the result, and `bestmove 0000`.

## Playing

The board is on the 80×32 screen, in the top 25 rows; the rows below
are blank. Move with the cursor keys and RETURN, or type a move such as
`e2e4` and RETURN. The moves of the game, and the engine's principal
variation, are shown in SAN, such as `Nf3` or `exd5`. A promotion by
the cursor keys is to a queen; for another piece, type the move, such
as `e7e8n`. Space is RETURN, INST/DEL erases a typed move, and ESC
drops a piece picked up or a typed move.

The other keys are on the screen:

- U: undo a move.
- S: switch sides.
- R: rotate the board.
- N: a new game. During a game it asks first: Y starts the new one, and
  any other key goes on with the game.
- \+ and −: the level, or under a time control, the strength.
- T: the next time control, and a new game. During a game it asks first,
  as N does.
- O: the opening book on or off.
- P: pondering on or off.
- Y: Lichess's tablebase on or off, at any level (The tablebase, below).
- ?: a hint, a good move for you (below).
- Z: set up a position (Setting up a position, below).
- W: save the position or the game, or load one (Positions and games in
  files, below).
- L: play another board over the network (Remote play, below).
- ESC: make the engine move now.
- Q: clear the screen and return to BASIC. During a game it asks first,
  as N does.

The game starts with no time control, at level 1, the weakest. There
are 5 levels; a level sets the time the engine takes for a move, and
below level 5, noise in its evaluation, as the strengths below do:

| Level | Time a move | Noise    | Elo (CCRL 40/4) |
|------:|------------:|---------:|----------------:|
| 1     | 0.6 s       | ±800 cp  | 790             |
| 2     | 1.7 s       | ±600 cp  | 1190            |
| 3     | 5 s         | ±320 cp  | 1630            |
| 4     | 15 s        | ±170 cp  | 1960            |
| 5     | 45 s        |          | 2240            |

The ratings are those `make rate` measured on 2026-11-12
([LOG.md](https://github.com/MJoergen/nice_chess/blob/main/LOG.md)),
each within about 40, and level 1 within about 100. Level 1 is the
least sure: it is far below the weakest of Stockfish's levels.

The book is on at first. The engine plays a move from the book at
once, at any level, and picks it at random by the moves' weights, so
the openings differ from game to game.

Each side has a clock. With no time control, it counts up the real
time the side has taken, and N sets both to 0.

T steps through the time controls, and starts a new game with each:

| Time control    | Base       | Increment a move |
|-----------------|-----------:|-----------------:|
| none            |            |                  |
| Blitz 3+2       | 3 minutes  | 2 s              |
| Rapid 15+10     | 15 minutes | 10 s             |
| Classical 90+30 | 90 minutes | 30 s             |

Under a time control, each clock counts down from the base, and gains
the increment after each of its side's moves. A side whose clock
reaches 0 loses, whatever the material on the board. The engine takes
a share of the time on its clock: a thirtieth of it, and three
quarters of the increment, but never more than half of it. U takes
back moves, not time. N starts the game again, with the same time
control.

Under a time control, + and − set the engine's strength, from 1 to 5:
1, the weakest, at first, and 5 the full strength. Below 5, the
engine adds noise to its evaluation of each position, so it misjudges
some, and it takes only a share of its time, so it sees fewer
tactics. It then moves early, and keeps the rest of its time:

| Strength | Noise    | Share of the time | Elo (CCRL 40/4) |
|---------:|---------:|------------------:|----------------:|
| 5        |          | all               | 2080            |
| 4        | ±90 cp   | 1/1.5             | 1950            |
| 3        | ±160 cp  | 1/2.2             | 1750            |
| 2        | ±360 cp  | 1/3               | 1450            |
| 1        | ±500 cp  | 1/3.8             | 1280            |

The ratings are those `make rate` measured at Blitz's time on the
board, on 2026-11-12 (LOG.md), each within about 40.

The noise of a position is the same within a game, and differs from
game to game.

The engine ponders: while you think, it searches the position after
the move it expects of you, the second move of its principal
variation. If you play that move, its search goes on, with the
engine's time counted from your move, so it sees deeper. If you play
another, it starts again. Pondering is on at first, at every level and
strength, and P turns it off. The ratings above were measured without
it; on the host, pondering was worth about 60 Elo at 10+0.1 (LOG.md).

`?` shows a hint, a good move for you, such as `Hint: Nf3 (g1f3)`. It
comes from the first of these that has one:

1. The tablebase, if it is on (below), with the result for you:
   `Hint: Kd2 (e1d2), win, DTZ 9`. This sends your position to
   lichess.org, as the engine's own lookups do.
2. The opening book, if it is on: `Hint: e4 (e2e4), book`. As the
   engine's moves of the book, it is picked at random.
3. A search of up to 1.7 seconds, at full strength at any level. A key
   ends it early.

The time it takes is on your clock. If the engine ponders, it stops for
the hint and starts again after it. There are no hints in remote play.

The engine avoids a draw at a small cost: a repetition, the 50-move
rule, or stalemate counts as a quarter of a pawn against it. It still
takes a draw when it is further behind than that.

Each move sounds as a wooden piece put on the board, on the MEGA65's
audio outputs and in niceemu's window. Castling
sounds as two pieces. A few short notes follow a check (two, rising), an
en passant capture (two, falling), and a promotion (four, rising). A move
that also gives check has the notes of the check. A short fanfare sounds
at the end of a game.

### The tablebase

With the tablebase on, the engine asks the
[tablebase of lichess.org](https://github.com/lichess-org/lila-tablebase)
for its move once at most 7 pieces are left, kings and pawns included,
and neither side may castle. The tablebase knows the best move of every
such position. The answer takes a second or two, and the engine plays
it without a search. In place of the search's score, the screen shows
the result for the engine, and the distance to the next capture or
move of a pawn, in plies: `Tablebase: win, DTZ 9`.

It needs:

- The monitor of NiceMonMEGA65 V4.0.1 or later, whose HTTPS it uses.
  Under V4.0 the engine plays without the tablebase.
- An IP address and a DNS server, from the network's DHCP server,
  and a network that reaches the Internet. The board gets them on its
  own after a reset, and `DHCP` in BASIC gets them too. Without them,
  the engine asks DHCP itself, once, before its first request.
- The time of day, from the real-time clock, or BASIC's `NTP` or
  `TIME`, as the server's certificates have dates.

Without an answer, the engine searches as always, a line such as
`No tablebase: the clock is not set` says why, and it does not ask
again for a minute. It does not ask with less than a minute on its
clock, and it does not ponder on a move after which it would ask.

Each request sends the position to lichess.org, and nothing about you
or the board beyond its address on the Internet.

The tablebase is on at first at level 5, or strength 5 under a time
control, and off below, as its perfect play would undo the weakness of
the level. Y turns it on or off at any level: off, as for a game where
such help is not allowed. The screen shows which it is. A new game
keeps your choice. A change of the level or the strength by + or −, or
of the time control by T, sets it as at first for the new level.

### Setting up a position

Z sets up a position, starting from the one on the board, and the keys
below the board change to those of the setup:

- The cursor keys move the cursor.
- K, Q, R, B, N, and P put a piece on the square under the cursor. C
  changes the color of the pieces they put: white at first, or black.
- INST/DEL or Space empties the square.
- X clears the board, and O sets up the opening position.
- S changes the side to move.
- RETURN, or Z again, plays from the position.
- ESC leaves the setup, and the game as it was.

The castling rights are those that the kings and rooks on their
squares allow. There is no en passant square, and the game starts at
move 1. A position that is not legal is refused, with the reason: each
side needs one king, no pawn may be on the first or last rank, a side
has at most 16 pieces, and the side not to move may not be in check.

The game from the position is a new game: you have the side to move,
and the engine the other. The clocks start again, with the same time
control, and the engine does not play from its opening book in that
game. U takes back moves to the position, not before it. N starts a
new game from the opening position. The clock stops during the setup,
and Z is off in remote play.

### Positions and games in files

The files are in the folder `NICE/CHESS` of the SD card: positions as
FEN, in files that end in `.fen`, and games as PGN, in files that end
in `.pgn`. Make the folder on the card with a PC, as the folders `NICE`
and `CHESS` in it. Without it, W says so, and does not open.

W opens the panel of the files, in place of the game's. It lists the
positions and the games, by name: the first 128, and a line above the
list says so if there are more.

- The cursor keys up and down choose a file, and RETURN loads it. The
  game from a position is a new game, as after a setup. A game loads
  with its moves, from the position of its FEN tag or the opening
  position, and goes on from its last move as a new game would: you
  have the side to move, the clocks start again, and the book is not
  used. U takes back its moves too.
- Typing a name, of up to 16 letters, digits, `-`, and `_`, and RETURN
  saves the position as that name and `.fen`.
- The cursor keys left and right change what RETURN saves: the
  position, or the game as that name and `.pgn`. The panel keeps the
  choice.
- A file that is there is replaced only after a second RETURN.
  INST/DEL erases a letter.
- ESC erases the name, or closes the panel.

The clock stops while the panel is open, and loading is off in remote
play. A file of FEN made on a PC can be loaded too: the first line of
the file that is not blank is its FEN.

A PGN file made elsewhere loads too, but only its first game, and of
that only the main line: comments, variations, and NAGs are skipped. A
move that is not legal ends the load, after the moves before it, and
the message says which. So does a game longer than the 448 plies the
engine's history holds. A file that has no tags, and does not start
with a legal move, has no game, and the game on the board stays. Of
`games.pgn`, the first game is the oldest.

At the end of each game, the game is added to the end of
`NICE/CHESS/games.pgn`. The panel's message says so, or why it was not.

A game's PGN has the Seven Tag Roster:
- Event is "Casual game", Site is "?", and Round is "-".
- Date is the date of the MEGA65's real-time clock.
- White and Black are "Player", the engine with its version and level
  or strength, or in remote play, the other board's address.

A game from a set-up or loaded position also has the tags SetUp and
FEN. A game under a time control has TimeControl, and the clock after
each move as `[%clk H:MM:SS]`. A game lost on time, or that the other
board left, has Termination.

## The text front end

`nice_chess-text-TAG.bin` is the text front end. It loads from the SD
card the same way as `nice_chess-TAG.bin`, but its terminal is the debug UART, or
`nc IP 4510` over Ethernet, so it needs a host.

Type `help` for the commands. A move is typed in coordinate notation,
such as `e2e4` or `e7e8q`, or in SAN, such as `Nf3`, `exd5`, or `O-O`.
The text front end writes moves in coordinate notation, as UCI does.

`save NAME` writes the position to the file `NAME.fen` of
`NICE/CHESS` on the card, and `load NAME` sets up the position of that
file, as `fen` does. `save NAME.pgn` writes the game as PGN: the moves
since the last `new` or `fen`, with the players "?" and no clocks.
`load NAME.pgn` loads the first game of the file, as W does, and says
how many plies it made. A name with an extension must end in `.fen` or
`.pgn`.

`go` makes the engine move: 5 seconds on the board. `go depth 4` or `go nodes 20000` are quicker. `book on` makes
`go` play from the opening book, where the position is in it, and
`book` lists its moves. `tablebase on` makes `go` ask Lichess's
tablebase, as the windowed front end does at level 5; it is off at
first.

## Remote play

Two boards on one network play a game against each other over UDP,
port 4511, each board one side. Both of the MEGA65's front ends play
remote games; on the Nexys4DDR, `build/nexys/chess_peer.bin` is a
player whose engine plays, and which answers any board that asks for
a game. It is not in a release's archive: `make all` builds it from a
checkout (Building, below). Each board needs an IP address first, from DHCP or
`IP "A.B.C.D"`. The protocol is in `src/ui/remote.h`.

In the text front end:

- `remote` looks for boards, and lists those that answer;
  `remote IP` connects to one, and `remote off` leaves. A board with
  another version of the protocol is named so, and not connected to.
- `new w` or `new b` asks the other board for a game, with this side
  white or black. The game starts when it accepts. A board that asks
  this one for a game starts one at once.
- In the game, `move M` (or just `M`) and `go` play this side, and
  wait for its turn. The other board's moves are printed as they come,
  with the board. Another line ends the wait, with the move not
  played: `stop`, or a command, which runs then.
- `gone` is printed when the other board has not answered for 30
  seconds, and `back` when it answers again. While it is gone, a move
  does not wait for the turn, and `new` gets no answer.
- `remote auto` lets the engine play this side, with the limits of
  `go` after it, such as `remote auto movetime 2000`; `remote auto off`
  stops it.
- `undo` asks to take back this side's last move, before the other
  board replies; `draw` offers a draw; `resign` resigns. `undo` and
  `draw` agree to the other board's request, and `no` refuses it.
  The Nexys4DDR's player refuses them.

The lines `game white|black`, `move M` for each move of the game, and
`result R REASON` are the log of the game, the same on both boards.
`UCI` mode has no remote games.

In the windowed front end, `L` opens the network and looks for boards,
and the first that answers is the other board, as the row above "Your
move" shows; `L` again chooses the next that answered, or leaves. A
board with another version of the protocol is passed over. `N`
asks the other board for a game, with this board playing the side you
have, under the time control of `T`. In the game, `M` lets the engine
play this side, or you again; `U` asks to take back your last move, or
agrees to the other board's asking; `=` offers a draw, or accepts one;
`X` resigns. `S` is off. The engine ponders on the other board's time.
Each board keeps both clocks itself.

## In niceemu

The front ends for niceemu run in the niceemu of nice_cpu's
[V4.2 release](https://github.com/MJoergen/nice_cpu/releases/tag/V4.2):
`niceemu-V4.2-x86_64-linux.tar.gz` runs the text front end, and the
window build, `niceemu-window-V4.2-x86_64-linux.tar.gz`, runs both.
From the archive:

    niceemu --step-time niceemu/nice_chess-text-niceemu-TAG.bin
    niceemu --window --step-time niceemu/nice_chess-niceemu-TAG.bin

In the window, the keys are those of the MEGA65: the arrows, Enter,
and Backspace for INST/DEL.

`--step-time` makes niceemu's clock count steps, one microsecond each,
rather than the host's time; the window runs as fast as the host can.
`go` then takes 300 million steps, about 7 seconds in the emulator,
and the clocks count steps at 54 million a second, the board's rate,
so they show the time the board would take. In niceemu the book's
seed is fixed, so its choice is the same every run.

`--step-time` is optional for playing. Without it, the engine takes
niceemu for a board: `go` takes 5 seconds of the host's time, the
clocks show the host's time, and the moves depend on the host's speed.
The tests and the tools run niceemu with it, so that the runs are
deterministic.

## On the host

`linux-x86_64/nice_chess` has the same commands as the text front end
at a terminal; there `go` takes 1 second. After `uci` it speaks UCI,
so a chess GUI can play it. Its option `OwnBook` turns the book on; it
is off at first. The board's text front end has the option `Tablebase`
too, off at first; the host's has it, but no HTTPS to use it with. Its option `Strength`, 1 to 5, is the strength of the
windowed front end; it is 5 at first. Its option `Noise`, 0 to 1000,
is the noise of a level in centipawns; it is 0 at first, and counts
only at strength 5. Its option `Contempt`, 0 to 100, is what a draw
costs the engine, in centipawns; it is 25 at first, and 0 scores a draw
as equal, as for an analysis. It ponders: `go ponder` thinks on
the opponent's time, on the reply that its `bestmove ... ponder M`
named.

## Building

From a checkout, `make deps all` fetches nice_cpu and niceemu into
`deps/` and builds the front ends into `build/nice/` (niceemu),
`build/mega65/` (the MEGA65), and the host.
[CONTRIBUTING.md](https://github.com/MJoergen/nice_chess/blob/main/CONTRIBUTING.md)
lists what that needs, and the tests:

    deps/niceemu-V4.2-x86_64-linux/niceemu --step-time build/nice/chess_text.bin

`build/mega65/chess_screen.bin` is `nice_chess-TAG.bin` of a release,
and `build/mega65/chess_text.bin` `nice_chess-text-TAG.bin`; both load
from the SD card under any name that ends in `.bin`. The monitor gives
a program 120K words of RAM. `build/nexys/chess_mini.bin` is
`nice_chess-nexys-TAG.bin`, and `build/nice/chess_mini.bin` and
`build/host/chess_mini` are the same build for niceemu and the host.
`build/nexys/chess_peer.bin` and `build/mega65/chess_peer.bin` are the
player of remote play, and `build/host/chess_peer` the host's; no
release has them.

## The board from a host

From a host, the builds are loaded over the board's Ethernet port or
its debug UART with NiceMonMEGA65's tools, from a checkout of it,
V4.0 or later, with its submodule nice_cpu (`git clone
--recurse-submodules`, or `git submodule update --init` in it), at
`NICEMON=DIR`, `../NiceMonMEGA65` by default, with `ETH=IP` or
`PORT=/dev/ttyUSBn`:

    make board-screen ETH=192.168.1.65   # the windowed front end, on the board's screen and keyboard
    make board-text ETH=192.168.1.65     # the text front end; then nc 192.168.1.65 4510 is its terminal
    make board-test ETH=192.168.1.65     # the tests of both front ends, on the board
    make board-game ETH=192.168.1.65     # a full game by the keys, through the link (a few minutes)
    make board-match ETH=192.168.1.65    # two UCI games against the host build (about 15 minutes)
    make board-stockfish ETH=192.168.1.65  # a game on the board's screen against Stockfish
    make board-remote ETH=192.168.1.65 ETH2=192.168.1.66  # remote play: the MEGA65 against the Nexys4DDR

`make board-stockfish` plays the windowed front end on the board
against Stockfish (`STOCKFISH`) at UCI_Elo `ELO` (1800) and `MOVETIME` ms
(1000) a move, by its keys, through `tools/screen_game.py`; the board's screen
shows the game as it is played. Stockfish is white, or black with
`BLACK=1`. The host prints each move, with the score of a second
Stockfish, at its full strength, from white's side.

`tools/board_uci.py --eth IP build/mega65/chess_text.bin` loads the
text front end into the board and is then a UCI engine on the host, so
cutechess-cli, a chess GUI, or lichess-bot can play the board against
other engines. Its docstring has a cutechess-cli example; there,
`dir=.` keeps the path of the .bin relative to the current directory.
The board's clock is real, and one board plays one game at a time.

`tools/screen_uci.py --eth IP build/mega65/chess_screen.bin` loads the
windowed front end into the board, and is a UCI engine that plays it
through its keys, so the board's screen shows the game. It types the
opponent's moves, reads the engine's from the console, and presses Esc
when the time of a move is up. Its option `Level` is the front end's
level, 5 at first. With `--text build/mega65/chess_text.bin`, the text
front end plays on if the windowed one cannot. With no link it plays
`build/nice/chess_screen.bin` in niceemu, as `make screen-uci` does.

`tools/lichess_engine.sh` runs `screen_uci.py` as lichess-bot runs an
engine: one command, with the link in `BOARD_ETH` or `BOARD_PORT`
(/dev/ttyUSB3 by default). `tools/lichess-bot.yml` is a template of
lichess-bot's `config.yml` for it; the API token goes in
`LICHESS_BOT_TOKEN`, not in a file in git.
[BOT.md](https://github.com/MJoergen/nice_chess/blob/main/BOT.md)
says how to set up and run the board as a lichess bot.

## Matches and ratings

`tools/match.py` plays two UCI engines against each other, and can run
the NICE build in niceemu, or on the board, as one of them.
`make rate` rates each of the 5 levels, and each strength, at the
board's speed against Stockfish's UCI_Elo levels, with cutechess-cli
and Ordo (CONTRIBUTING.md); the tables in Playing are its results.

## License

MIT, in [LICENSE](LICENSE).
