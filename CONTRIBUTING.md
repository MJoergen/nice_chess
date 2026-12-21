# Contributing

This file is for anyone who changes the repository: how to build it and
run the tests.

## Building and testing

Needs Python 3.10+, clang with the wasm32 target, `wasm-ld`, `llvm-ar`,
a C compiler for the host, `git`, and `curl`. `make match-mchess2`
needs a C++ compiler too. `make rate` and `make dist` link the host
build without asserts statically, which needs glibc's static library:
`libc6-dev` has it on Debian and Ubuntu, `glibc-static` on Fedora.

    make             # list the targets
    make deps        # nice_cpu V4.0 and niceemu V4.0, and mchess2's test suites, into deps/
    make all         # build/nice/ for niceemu, build/mega65/ for the MEGA65, build/nexys/ for the Nexys4DDR, build/host/ for the host
    make test        # the tests, on the host and in niceemu
    make file-test   # in make test: the files, on the host, and under the monitor's ROM in niceemu
    make tablebase-test  # in make test: the lookup of the tablebase, on the host, and under the monitor's ROM in niceemu
    make tablebase-live  # two lookups at Lichess's tablebase itself, from niceemu under that ROM (needs the Internet)
    make perft-deep  # the perft suite to depth 5 on the host (about a minute)
    make remote-relay  # remote play on the host, through a relay that drops datagrams (30 seconds)
    make remote-gone   # remote play on the host, with the other board switched off in a game (30 seconds)
    make screen-game # a full game in the windowed front end, in niceemu (about a minute)
    make screen-uci  # the windowed front end as a UCI engine, by its keys, in niceemu (about 2 minutes)
    make match-random   # the host build against random moves
    make match-mini     # the minimal build in niceemu against random moves (about a minute)
    make match-mchess2  # the host build against mchess2 (about 15 minutes)
    make openings    # the openings of make rate, 8moves_v3.pgn, into deps/books/
    make rate        # a rating of each level against Stockfish's UCI_Elo levels (hours; see below)
    make size        # the size of the MEGA65 builds and of the Nexys4DDR's, against the 120K and 56K words the monitor leaves them
    make analyze PGNFILE=FILE  # Stockfish's scores of the games, and the patterns in the engine's play
    make profile     # the steps of each function in niceemu, on the 24 Bratko-Kopec positions (half a minute)
    make pieces      # draw the pieces again into src/ui/pieces.h, after a change to tools/mkpieces.py (needs Pillow)
    make dist        # the archive of a release, and SHA256SUMS, in build/dist/

To use local copies of nice_cpu and niceemu instead, pass `NICE_CPU=DIR`
and `NICEEMU=PATH` to make.

`make rate` needs cutechess-cli, Ordo, and Stockfish (`CUTECHESS`,
`ORDO`, `STOCKFISH`). Its openings are `BOOK`, a .pgn or .epd file:
by default `deps/books/8moves_v3.pgn`, from fishtest's books at a
pinned commit, which it fetches (`make openings`). It plays
`build/host/chess_fast`, the host build without asserts, at each level
of `LEVELS` (1 2 3 4 5), at a fixed number of nodes a move: `NODES`
(172000) is about 5 seconds a move on the MEGA65, the time of level 3,
and levels 1, 2, 4, and 5 get 1/9, 1/3, 3, and 9 times that, their
share of the time. Under NiceMonMEGA65 V4.0.1 the 5 seconds measured
176000 nodes, within the spread of the positions (LOG.md), so `NODES`
stays. Each level gets its noise too, with the UCI option
`Noise`. At the same nodes the host and NICE builds play the
same moves. The opponents are Stockfish at each UCI_Elo of `ELOS`
(1600 1800 2000 2200), at 60+0.6, `GAMES` (100) games for each level
against each, `CONCURRENCY` (4) at a time: 2000 games by default,
about 6 hours at `CONCURRENCY=8`.
`STRENGTHS` (empty by default), such as `1 2 3 4 5`, rates the
strengths of a time control too, with the UCI option `Strength`, at
3/2 of `NODES` a move: about 7.5 seconds on the MEGA65, the engine's
time for its first move at Blitz 3+2. `LEVELS=` rates no level.
`OPPONENTS` (empty by default), such as
`blunders=1266=/path/to/blunders`, adds other UCI engines, each
anchored at its rating on the CCRL 40/4 list; Stockfish's UCI_Elo goes
no lower than 1320. Such an engine plays on its clock, on a host
faster than CCRL's, so it can play above its rating (LOG.md).
Ordo rates the levels and the strengths in one pool, with each
Stockfish anchored at its UCI_Elo, which is on the CCRL 40/4 scale.
The rating is in `build/rate/ratings.txt`.

Every match writes its games, in PGN, to a file of its own in `games/`
(not in git; `PGNDIR=DIR` for another directory), named by the target
and the time it started, such as `games/rate-20261111-143000.pgn`:
`make rate`, `make match-random`, `make match-mini`,
`make match-mchess2`, `make screen-uci`, and the board's `board-match`,
`board-game`, `board-stockfish`, and `board-remote`. `board-stockfish`
puts Stockfish's score after each move, as a comment. For a match
run by hand, `tools/match.py`, `tools/screen_game.py`, and
`tools/board_remote.py` take `--pgn FILE`, and cutechess-cli
`-pgnout FILE`.

`make file-test`, in `make test`, runs `tests/filetest.c`, which
writes, reads, and lists files through `platform.h`, and the save and
load of both front ends: on the host, in `build/test/files/`, or a
directory that is not there; in niceemu under nice_cpu's stand-in for
a monitor, which has no files; and under NiceMonMEGA65's own ROM in
niceemu, on a fresh FAT32 card image (`tools/card.sh`), with the
folder `NICE/CHESS` or without it, whose files mtools reads back
afterwards. `tools/check_pgn.py` replays the PGN files written there
with python-chess, if it is installed (`pip install chess`), and is
skipped without it. `make pgn-games`, not in `make test`, loads the
first game of each PGN file of `games/` in the text front end, saves
it, and has python-chess compare the two. The last needs the ROM,
`build/rom_test.bin` of a checkout of NiceMonMEGA65 (`make
build/rom_test.bin` there; `NICEROM=FILE` names another), and
`mkfs.fat` and mtools (`dosfstools` and `mtools` on Debian and
Ubuntu); without them it is skipped, with a line that says why. CI has
no ROM, so it skips it.

`make tablebase-test`, in `make test`, runs `tools/tablebase_test.py`,
the lookup of Lichess's tablebase. On the host, the text front end
asks an HTTP server of the test, which gives good answers and bad ones.
Under NiceMonMEGA65's own ROM in niceemu, both front ends for the
MEGA65 ask a TLS server of the test, through the ROM's DHCP, DNS, and
TLS client, with the root of the test's certificates on the card. This
part needs the ROM, `mkfs.fat`, and mtools, as `make file-test` does,
of NiceMonMEGA65 V4.0.1 or later, and Python's `cryptography`; without
them it is skipped, as in CI. `make tablebase-live`, not in `make
test`, relays the connections to Lichess instead, so that the ROM
checks Lichess's certificates by its own roots.

`make test` also runs the tests of the tools, `tools/test_*.py`: of
`release.py`, of `analyze.py`, and `test_levels.py`, which compares the
copies of the tables of the levels and the strengths, in
`tools/rate.sh`, `tools/screen_uci.py`, and README.md, with the C
source.

The front ends show `VERSION`: the release tag on a tagged commit, and
what `git describe` says between tags. `build/gen/version.c` holds it.
`tools/runtest.sh` replaces it with `VERSION` in the output, so the
`*.expected` files do not depend on it.

GitHub Actions runs `make test`, `make perft-deep`, `make remote-relay`,
`make remote-gone`, `make screen-game`, `make screen-uci`,
`make match-random`, `make match-mini`, and `make size` on every push
([.github/workflows/test.yml](.github/workflows/test.yml)). The tests
on the board are in [README.md](README.md#the-board-from-a-host).

## Releases

[doc/RELEASE.md](doc/RELEASE.md) is how to make a release, with
`tools/release.py` and `make release-check`, which runs `make
board-test` and `make board-match` on the MEGA65. The push of a tag
starts [release.yml](.github/workflows/release.yml), which builds the
archive and creates the GitHub release.
[RELEASE_NOTES.md](RELEASE_NOTES.md) has what changed in each release.
