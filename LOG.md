# Log

Investigations made during the development (doc/HISTORY.md), newest first.

## 2027-01-02: nice_cpu V4.2

The pin went from V4.0 to V4.2, for its translator, which folds an add
of a constant into the operand of a byte window (nice_cpu#264, and the
entry of 2026-12-31). The text front end has the same wasm under both,
so only the translation differs. The two were compared at `03321a7`.

- The search is the same: the 50 positions of the entry of 2027-01-01,
  at `go nodes 200000` in niceemu, give the same `info` and `bestmove`
  lines, but for the times.
- Steps: 5.1% fewer. Over the 47 searches of more than 20 million
  steps, V4.2 takes 0.9488 of the steps of V4.0 at the median, from
  0.944 to 0.953, and 0.9487 of their sum.
- Size, the code and runtime in words:

  | Build | V4.0 | V4.2 | |
  |---|---:|---:|---:|
  | Text front end, MEGA65 | 27096 | 26362 | -734 |
  | Windowed front end, MEGA65 | 32544 | 31346 | -1198 |
  | Minimal build, Nexys4DDR | 11030 | 10616 | -414 |
  | Peer, Nexys4DDR | 13884 | 13396 | -488 |

  By `make size` the windowed front end needs 97268 words of 122842,
  and the peer 43980 of 57306.
- On the R6, the text front end of both, one after the other, timed as
  on 2027-01-01: the 50 positions with `go movetime 5000`, paired with
  niceemu's steps, over the 47 searches of more than 370 ms. niceemu
  finds the board's move in all 47, for both.

  | | min | 25% | median | 75% | max | median, V4.0 |
  |---|---:|---:|---:|---:|---:|---:|
  | Nodes a second | 24081 | 38748 | 41802 | 43588 | 52592 | 40105 |
  | Steps a node, niceemu | 973 | 1179 | 1251 | 1366 | 2278 | 1316 |
  | Steps a second, paired | 48.8M | 51.3M | 52.2M | 52.9M | 54.9M | 52.6M |

  Position by position, V4.2 has 1.0425 times the nodes a second of
  V4.0 at the median, 0.9491 times the steps a node, and 0.9893 times
  the steps a second. In 22 searches the last line of both is of the
  same depth and nodes: V4.0 took 1.042 times the time to it, from
  1.039 to 1.047. The board ran a test version of NiceMonMEGA65 on
  nice_cpu V4.2 (`NiceMon V4.1-24-g218965b-dirty`), with the tools of
  `V4.1.1-18-g7291d51`. The build of V4.0 has the figures of 2027-01-01
  under it.
- 2000 games by cutechess-cli, from 1000 openings of 8moves_v3.pgn,
  each with both colors, the host build against itself at equal steps:
  210800 nodes a move for V4.2 against 200000 for V4.0. +765 -746 =489,
  50.5%, 3 +/- 13 Elo, LOS 68.8%. The mean depth of a move was 8.86,
  and 8.83.

So the board gains 4.2% of nodes, not the 5.1% of the steps: it makes
1.1% fewer steps a second in the code of V4.2. Either the `ADD`s left
out took less time than the mean step, or the operands with the
constant take more; which was not looked into. The steps of niceemu
overstate such a gain, and the match gave V4.2 more nodes than the
board does, which is 208500. By 112 Elo for 3 times the nodes, 4.2% is
about 4 Elo, less than 2000 games show.

5 seconds a move is about 209000 nodes, where 200500, and `NODES` of
`make rate` is now 209000. The ratings in README.md are of 172000, and
were not measured again.

The timed searches of the windowed front end search more nodes in the
same steps. That of tests/screen.expected shows 26624 nodes, where
24576, at the same depth, score, and move. The engine plays another
move at black's 8th of `make screen-game`, so its game is recorded
again: white mates at move 42, where 29. No other expected file
changed. `make file-test` and `make tablebase-test` pass under the ROM
of NiceMonMEGA65 `V4.1.1-18-g7291d51`. The windowed front end and the
Nexys4DDR's builds of V4.2 were not run on a board.

## 2027-01-01: Delta pruning, not kept

`quiescence` searches every capture. Delta pruning left out a capture
if the evaluation, the value of the piece taken, and a margin of 200
centipawns did not reach alpha. Promotions stayed, and there was no
pruning in check, or at a phase of 6 or less, where a capture may gain
the mop-up term, which is more than the margin.

- The 24 positions of `make profile` at `go depth 9`, on the host:
  23971889 nodes, where 32873184, 27% fewer.
- A node costs more, as the nodes left out are cheap ones: at `go nodes
  200000` in niceemu, 17% more steps at the median of 22 positions, and
  19% in total. So by equal steps the gain was about 14% on those
  positions.
- 2000 games by cutechess-cli, from 1000 openings of 8moves_v3.pgn,
  each with both colors, at equal steps: 170000 nodes a move with the
  pruning against 200000 without (`241a6ee`). +728 -798 =474, 48.2%,
  -12 +/- 13 Elo, LOS 3.7%. The mean depth of a move was 8.8 with it,
  and 8.9 without.

So it lost captures that mattered, and gained no depth in games: most
of the positions of `make profile` are tactical, and have more captures
to leave out. It was taken out again. Other margins were not tried. The
other ideas for the search are in #40.

## 2027-01-01: The nodes of 5 seconds on the board, after the legality tests

The entry below, timed on the R6 (`39d4ebe`, nice_cpu V4.0), as on
2026-12-20: the same 50 positions, each after `new` with `go movetime
5000`, over Ethernet, in three runs of tools/board.py, paired with
niceemu's steps for `go nodes N` of the board's N, over the 47 searches
of more than 370 ms. niceemu finds the board's move in all 47.

| | min | 25% | median | 75% | max | median, 2026-12-20 |
|---|---:|---:|---:|---:|---:|---:|
| Nodes a second | 23010 | 37073 | 40105 | 41904 | 50404 | 35196 |
| Steps a node, niceemu | 1022 | 1239 | 1316 | 1440 | 2412 | 1520 |
| Steps a second, paired | 49.3M | 51.9M | 52.6M | 53.5M | 55.5M | 53.8M |

So 5 seconds a move is about 200000 nodes, 14% more than the 176000 of
2026-12-20, from 13.5% fewer steps a node and 2% fewer steps a second.
Why there are fewer steps a second was not looked into. The clocks keep
their 54 million steps a second.

`NODES` of `make rate` is now 200000, where 172000, and the levels and
the strengths get their shares of it. Their ratings in README.md are of
172000, and were not measured again.

## 2026-12-31: Fewer legality tests, and hand-written assembly

Is there a gain in writing functions in NICE assembly? The steps of
`make profile` were spread: `is_attacked` 19.3%, `gen_moves` 18.4%,
`make_move` 17.0%, `undo_move` 11.9%, `search` 10.3%, `score_moves`
8.9%, `quiescence` 7.6%. If assembly saved 19% in each, as it did in
`gen_moves` (#21), that would be 18% of the steps, about 20 Elo, for a
second copy of most of the engine. So three changes of the C were
measured instead, on the workload of `make profile`, each with the same
`info` and `bestmove` lines but for the times. The words are those the
MEGA65's windowed front end needs, from 97473.

| Change | Steps | | Words |
|---|---|---|---|
| None | 95.72M | | |
| 1. Fewer calls of `is_attacked` | 85.23M | -11.0% | +445 |
| 2. `psqt` and `phase` in the history | 92.99M | -2.9% | -86 |
| 3. `is_attacked` unrolled, a copy for each side | 91.36M | -4.6% | +286 |
| 1 and 2 | 82.74M | -13.6% | +363 |
| 1, 2, and 3 | 82.30M | -14.0% | +649 |

1 and 2 are kept. With 1, few calls of `is_attacked` are left, so 3
gives 0.5% more, too little for its 286 words.

- `move_was_legal` takes whether the side was in check before the move.
  If it was not, and the king did not move, and the move is not en
  passant, only the line from the king through the square left can
  attack the king. `line_dir` has the direction of that line.
- `move_gave_check` finds a check from the last move alone: by the
  piece that moved, or by a slider behind it. `search` and `quiescence`
  use it. With `CHECK_STATE`, both are compared with `is_attacked`.
- `undo_move` takes the sums from the history, and does not compute
  them again. An entry of the history is 5 words, where 4.

At about 112 Elo for 3 times the nodes, 1 and 2 are worth about 15 Elo.
That is an estimate: no match was played, and the board was not timed.

The timed searches of the windowed front end search more nodes in the
same steps, so five of its expected screens changed, and the engine
plays other moves in screen_undo and screen_black. The keys of
screen_ponder still give a ponder hit, misses, and the end of a ponder
by a key. The game of `make screen-game` is recorded again: white mates
at move 29.

The translator does not fold a negative constant offset into the
operand of a byte window: `p[-9]` takes an `ADD` more than `p[9]`. That
is nice_cpu#264. A prototype of the fold takes 5.7% off the steps
before these changes, and 4.5% after them, to 79.05M.

## 2026-12-30: Contempt

A draw in the search was worth 0. It is now worth -25 centipawns for
the side to move at the root, as in chess.bas, and 25 for the other
(`engine_set_contempt`).

- The host build at 10000 nodes a move, by cutechess-cli, 1000 games
  from 500 openings of 8moves_v3.pgn, each with both colors: contempt
  25 against 0 is +427 -411 =162, 5.6 Elo, within the error of about 20.
  With 0 against 0, on the same openings, it is +396 -396 =208. So
  the draws are 16.2% instead of 20.8%, at no loss that the match shows.
- The matesuite and the search suite give the same results as before.
- The transposition table keeps its entries when the side at the root
  changes. An entry from a draw deeper in the tree then has the value
  of the other side. Keys of their own for each side would avoid that,
  but the two sides of a game in one process then share no entries: the
  matesuite at 1000 nodes mated in 5 of 9 positions, where 9, and in 6 of
  9 with contempt 0. Where the engine plays one side, as in the front
  ends, both are the same, so the table is shared.

## 2026-12-28: -O 2 for the Nexys4DDR's builds (#34)

The minimal build and the peer were optimized for size (`-O z`), for
the 24K words of the Nexys4DDR before NiceMonMEGA65 V4.0. They are now
`-O 2`, as the MEGA65's builds; MINIFLAGS differs from NICEFLAGS only
in the table, the memory, and `--memory-bytes auto`.

- `make size`: the code and the runtime of the minimal build are
  10670 words, where 7896, and the peer's 13508, where 9370. They need
  40682 and 43260 words of the 57306, and fit by 16624 and 14046. The
  peak NICE stack on `tests/size_mini.input` is 398 words, where 314.
- Steps in niceemu, for the 31 moves of the entry of the table, below:
  1045498983 against 1363241864, 23.3% fewer, 33.7 million a move,
  about 0.63 seconds on the board, where 0.82. The moves are the
  same, as the search counts nodes.
- On the Nexys4DDR: `tests/mini.input` gives the replies of
  `tests/mini.expected`, and the 31 moves are those of niceemu, in
  22.0 seconds with the load and board.py's 1 second, where 29.9.
  `make board-remote ETH=192.168.1.67 ETH2=192.168.1.66`: 79 plies to
  1-0 by mate, in 99 seconds, the same moves in both logs.
- `make match-mini`: 2 of 2 against random moves.

## 2026-12-28: The Nexys4DDR's builds of #34 on the board

The minimal build and the peer of `3f4ce4b`, with 8192 entries and two
pages of linear memory, on the Nexys4DDR under NiceMonMEGA65 V4.0.1
(the tools of `V4.0.1-10-g23efb68`).

- `tests/mini.input` through tools/board.py: the replies of
  `tests/mini.expected`.
- The 31 moves of the game of `tests/remote.expected` (2026-12-28,
  above), sent one after the other: the moves of niceemu, in 29.9
  seconds with the load and the 1 second that board.py waits at the
  end. niceemu's 1363242683 steps are 25.3 seconds at 53.8 million a
  second.
- `make board-remote ETH=192.168.1.67 ETH2=192.168.1.66`, the R6's
  text front end against the peer: 94 plies to a draw by repetition,
  in 134 seconds, the same moves in both logs.

## 2026-12-28: The peer's wasm stack of 8 KB again (#34)

The Nexys4DDR's peer had a wasm stack of 4 KB, where the minimal
build has 8 KB, to give 1024 words to the NICE stack in the 24K words
(2026-11-21). It allowed 41 plies of search, where the engine allows
63. The peer is now built with MINIFLAGS, as the minimal build.

- `make size`: the peer needs 39116 words of the 57306, where 38092,
  and fits by 18190. Its program ends at 38802 words, so about 18500
  are there for the NICE stack: the 63 plies at 25 words a ply need
  1575. The table of 8192 entries alone had given them that room.
- The wasm stack holds the book's move lists, 3104 bytes at most, and
  a search to 63 plies about 1120 bytes. In 4 KB they had 992 bytes
  to spare, in 8 KB 5088. An overflow of it is not caught on NICE.

## 2026-12-28: A transposition table of 8192 entries on the Nexys4DDR (#34)

The minimal build and the peer had `TT_BITS=8`, 256 entries, for the
24K words that the Nexys4DDR gave a program before NiceMonMEGA65 V4.0.
They now have `TT_BITS=13` (`MINITT` in the Makefile), 8192 entries,
64 KB, and two pages of linear memory, where one.

- `make size`: the minimal build needs 37852 words of the 57306, where
  22128, and the peer 38092, where 22358. About 19200 are left in
  each, for the peer's wasm stack of 8 KB and `-O 2`. `TT_BITS=14`
  would leave about 2700. The peak of the NICE stack on
  `tests/size_mini.input` is 314 words, where 472, as the search
  takes another path.
- A match of the host builds, new against old, at 20000 nodes a move:
  cutechess-cli, 100 openings of `8moves_v3.pgn`, each with both
  colors. 103 wins, 56 losses, 41 draws: 61.8%, 83 +/- 44 Elo,
  LOS 100%.
- mchess2's search suite (548 positions, each from a cleared table):
  299 solved against 301 at 20000 nodes, and 343 against 333 at
  60000. With a cleared table at each position, 256 entries are
  nearly enough for 20000 nodes; in a game the larger table keeps the
  entries of the moves before.
- Steps in niceemu, for 31 moves of the game of `tests/remote.expected`
  sent one after the other (positions after 10 to 70 plies, `go`, so
  20000 nodes): 1363242683 against 1402863393, 2.8% fewer, 44.0
  million a move, about 0.82 seconds on the board.
- The games of `tests/remote.expected` and `tests/remote_text.expected`
  follow other moves from move 36 and move 46, and end as before, 1-0
  and 0-1, by mate.

## 2026-12-28: the tablebase on the MEGA65 R6 (#36)

The lookup of 2026-12-21 on the board: the R6, whose monitor shows
`NiceMon V4.0.1-10-g23efb68-dirty`, on the LAN, with the text front
end of `cf19c27`.

- A load over the debug link (`board.py`, and so every `board-*`
  target) starts the core, and the cold start forgets the DNS server
  of DHCP, though the station keeps its address. So the first lookup
  printed `info string no tablebase: no DNS server`, the front end
  searched, and it asked no more for a minute, as it should.
- With `DHCP` typed to BASIC first, and the program run from BASIC
  over TFTP (`RUN "CHESST.BIN", "IP:6969"`, `nicemon.py tftpd`), the
  monitor kept the DNS server, and the clock was set. A start from the
  card after the board's own DHCP is the same.
- Six positions of 3 to 7 pieces, with the tablebase on: each got its
  move from Lichess, win, loss, and draw. A lookup took 2.35 to 2.41 s,
  from the previous `bestmove` to the next: the DNS query, the TCP
  connection, the TLS handshake, and the reply, as a new connection
  each time. That is below `TABLEBASE_MIN_MOVE`, 3 s. The same
  position of 7 pieces with the tablebase off was searched, as before.
- A game in the windowed front end at level 5, by the same TFTP start,
  against Stockfish at `UCI_Elo` 2200 and 1 s a move: the engine, black,
  mated at move 57 in 32 minutes, with 10 pieces left, so the game had
  no lookup.
- Then the HTTPS code of `nice.c` asked DHCP itself, once, when the
  DNS lookup found no IP address or no DNS server. The same six
  positions, loaded over the debug link with no `DHCP` first: each got
  its move from Lichess, in 2.36 to 2.40 s, the first, with the DHCP,
  too. DHCP asked for the board's address, so the debug link kept its
  connection.
- The windowed front end, `chess_screen.bin` of `c37ce22`, loaded over
  the debug link: level 5, Z for white's king on e1 and pawn on e2
  against black's king on e8, and S for the engine to play white. It
  played `e1d2` 2.36 s after the S, and after `e8d8`, `d2d3` 2.36 s
  later, both from the tablebase, and the screen showed `Tablebase:
  win, DTZ 7` in place of the search's line. In the 20 s after
  `d2d3` it did not ponder, as its next move would be a lookup. In
  niceemu, without HTTPS, the same keys gave a search, `e1f2`.

## 2026-12-21: Lichess's tablebase, over HTTPS (#36)

What issue #36 asked to check first, and what the lookup costs. No
board was used: the MEGA65 R6 was not available.

- The certificates: `tablebase.lichess.ovh` sends a chain of ECDSA,
  Let's Encrypt's YE2, Root YE, and ISRG Root X2, which is one of the
  roots of the ROM of V4.0.1, so no file in `NICE/ROOTS` is needed. The
  server takes TLS 1.3 with ChaCha20-Poly1305 and X25519, the ROM's.
- niceemu has no TLS of its own, but runs the ROM's client.
  `make tablebase-live` relays its connections to Lichess: both front
  ends got the move, and the ROM took the chain, under the ROM of the
  tag V4.0.1 and that of the branch dev-V4.0.2. Under the ROM of V4.0,
  which has no TLS, both front ends search as before.
- The request is of HTTP/1.0: the reply has no chunks then. A reply is
  some 220 bytes a move, and is read up to the first move.
- `make size`: the windowed front end needs 96451 words of 122842,
  where 94447 before, and the text front end 92355, where 90573. The
  other builds do not have it.
- The TLS area, `0x5C800` to `0x5DBFF`, is below the 1K words at the
  top of the stack, and a deep search's stack may reach into it. The
  client clears its state when it opens a connection, and no search
  runs during a lookup. The test `mega65_tablebase_twice` has a search
  between two lookups.
- The lookup is only for full strength: the levels and the strengths
  below 5 are rated with their noise, and a perfect endgame would not
  fit them.
- Not measured: the time of a lookup on the board, and in a game.
  NiceMonMEGA65 has 1.2 to 2.6 s for the handshake with other ECDSA
  hosts on the R6.

## 2026-12-20: Four pages of linear memory, for the moves in SAN

The windowed front end keeps the moves of the game in SAN, 8 bytes
each for 512 moves, and the principal variations of its search and
its ponder, for #35. With three pages, 196608 bytes, its linear memory
was 3384 bytes short (199992 needed). The NICE builds now have four
pages, 262144 bytes, which leaves room for the later stages of #35
(the PGN of a game, the file panel).

- `make size`: the MEGA65's windowed front end needs 86121 words of
  122842, where 69153; the text front end 85861, where 68793. The
  Nexys4DDR's builds do not use NICEFLAGS, and are as before.
- The `.bin` file does not hold the memory: the text front end's has
  22752 lines, against 22518 with three pages, so the load from the
  card takes about as long. The image budget counts the address of the
  end, which the code after the memory (about 600 words) moves with
  it.
- The windowed front end's SAN of the PV is made in the search's
  callback, at the root. The fixed tests (`tests/screen*.keys`) show
  the same depths, scores, and nodes as before.

## 2026-12-20: nice_cpu V4.0, and NiceMonMEGA65 V4.0.1

NiceMonMEGA65 V4.0 runs a program at `0x40000`, where `0x8000`, with
nice_cpu V4.0; V4.0.1 adds HTTPS, and pins the same nice_cpu.

- The pin (`3d4f5c8`): nice_cpu V3.3 to V4.0. From V3.5 on, an
  instruction with a small constant is one word. The text front end
  for the MEGA65 has 19440 words of code and runtime, where 23546:
  17% less. `go nodes 200000` from Kiwipete took 275317511 steps in
  niceemu, where 276281281: 0.35% fewer, with the same move, score,
  and principal variation.
- The memory of a program (`3cf2561`): `0x40000` to `0x5DFFF`, 120K
  words, on the MEGA65, and `0x40000` to `0x4DFFF`, 56K, on the
  Nexys4DDR. `LOAD` writes no word from `0x5DC00` and `0x4DC00` up,
  nor, on the MEGA65, in the TLS area of the client, `0x5C800` to
  `0x5DBFF`. The 36 words of the monitor's routines and the 2 of
  `SYS` are as before (monitor/README.md of V4.0.1). By `make size`:

  | Build | Needs | Budget | Image end | Its limit |
  |---|---:|---:|---:|---:|
  | Text front end | 68783 | 122842 | 68584 | 116736 |
  | Windowed front end | 69147 | 122842 | 68776 | 116736 |
  | Minimal build | 21904 | 57306 | 21432 | 56320 |
  | Peer, Nexys4DDR | 22340 | 57306 | 21868 | 56320 |

  The peer's history of 400 plies, for the old limit `0xDC00`, is back
  to 512, and a game with it goes to 448 plies, as in the front ends.
- The tools of V4.0.1: `tools/lib/load.py` types `SYS 0x40000`, which
  tools/board.py takes from it, and its functions are called as
  before. The checkout was a clone of the tag V4.0.1, with its
  submodule at nice_cpu V4.0; the main checkout was on a branch after
  it.
- On the boards, both under V4.0.1, over Ethernet: `make
  release-check` passed on the R6. In its match, at 5000 nodes a move
  for the host, the first game was a draw by the 50-move rule, and the
  board won the second by checkmate, with no illegal move.
  `tests/mini.input` passed on the Nexys4DDR, and `make board-remote`
  between the two: 125 plies, won by the R6 by checkmate, in 171
  seconds.
- The nodes of 5 seconds on the R6, as on 2026-12-10: the same 50
  positions, in three runs of tools/board.py, paired with niceemu's
  steps for `go nodes N` of the board's N, over the 47 searches of
  more than 370 ms:

  | | min | 25% | median | 75% | max |
  |---|---:|---:|---:|---:|---:|
  | Nodes a second | 20683 | 32756 | 35196 | 36811 | 43361 |
  | Steps a node, niceemu | 1190 | 1435 | 1520 | 1666 | 2723 |
  | Steps a second, paired | 50.4M | 53.0M | 53.8M | 54.5M | 56.3M |

  So 5 seconds a move is about 176000 nodes, 0.6% more than the
  175000 of 2026-12-10, within the spread of the positions: `NODES`,
  the levels' tables, and the 54 million steps a second stay.

## 2026-12-13: NiceMonMEGA65 V3.3.1

Does V3.3.1 ask for a change here? Its source was compared with V3.3's,
for what the builds and the board tools use. No build was changed.

- The core: nice_cpu V3.3 (`2b471bd`), as in V3.3, so `NICE_CPU_TAG`
  stays.
- The memory of a program: 88K words on the MEGA65 and 24K on the
  Nexys4DDR, `LOAD`'s limits `0x1DC00` and `0xDC00`, and the 36 words
  of stack, as before, so the budgets of `make size` stay.
- The dispatch table is 1.11, where 1.10: entries 44 and 45, the
  current folder, are new, at its end. The UDP entries, 16 to 19, which
  `src/platform/net.nasm` calls, are the same.
- The tools: `tools/nicemon.py` and `tools/lib/` are the same files.
- BASIC: `LOAD` and `RUN` start in the folder that `CD` set, `NICE`
  until then. The README says so. The board tools load over the debug
  link, not from the card.
- On the boards, with the tools of the tag V3.3.1: `make
  release-check` passes on the R6, where the board wins both games
  against the host at 5000 nodes. `tests/mini.input` passes on the
  Nexys4DDR, and `make board-remote` between the two: 119 plies, won by
  the R6 by checkmate, in 165 seconds.

## 2026-12-12: The review of nicemon-v3.3

A review of the branch before V1.3 gave 7 findings. What was measured
for them:

- The board tools need the submodule nice_cpu of the NiceMonMEGA65
  checkout: its `tools/lib/boardlink.py` imports `nicelink` from
  `nice_cpu/debugger/`, and `lib/load.py` `nicebin`. With a copy of
  its `tools/` alone, `release.py preflight` said the checkout was
  there, and tools/board.py ended in `ModuleNotFoundError: No module
  named 'nicelink'`. Now tools/board.py names
  `nice_cpu/debugger/nicelink.py` and `git submodule update --init`,
  and preflight has a line for the submodule, which fails there.
- The room of the Nexys4DDR's peer, from `make size`: its image ends
  52 words below `0xDC00`, and it fits its budget by 566. So 1038
  words are there for the NICE stack, 41 plies of `search` at 25 words
  a ply, where 1161 words and 46 plies on 2026-11-21. The 63 plies
  that the engine allows, 1575 words, did not fit then either. These
  are of a clean tree, whose version is `V1.2-5-g2e6ff0a`; with
  `-dirty` after it the image is 4 words longer.
- The peer's 336 plies: the MEGA65's front ends go to 448, so white's
  move at ply 336 is illegal to the Nexys4DDR's peer when the MEGA65
  plays white: the peer prints `error illegal move`, and sends BYE.
  When the peer plays white, it prints `result * too long`, and sends
  nothing. The longest game of the remote tests has 124 plies.

## 2026-12-10: nice_cpu V3.3, and NiceMonMEGA65 V3.3

The pin went from V2.2 to V3.3, and the board builds are for
NiceMonMEGA65 V3.3 alone; older monitors are no longer supported.

- Size: `JMP`, `JMPR`, and `CALL` with an address are one word from
  nice_cpu V3.0 on. The text front end for niceemu has 23270 words of
  code and runtime, where it had 26473 at V2.2: 12% less. V3.3's
  `.ALIGN 2` padding is in that figure.
- Speed: `go nodes 200000` from the position of Kiwipete took
  276195757 steps, where the same source built with V2.2 took
  276758527: 0.20% fewer, as a call is one step, where two. The move,
  score, and principal variation are the same.
- The monitor's RAM: from NiceMonMEGA65 V3.1 on, BASIC's own RAM is
  4K words, so a program at `0x8000` has 2K words less, to `0x1DFFF`
  on the MEGA65 and `0xDFFF` on the Nexys4DDR, with the stack from
  there down. `LOAD` writes no word in the stack's first 1K words, so
  an image must end below `0x1DC00` or `0xDC00`; a word above is
  skipped, not refused. The monitor's routines take at most 36 words
  of stack, and `SYS` 2 (monitor/README.md). `make size` checks both
  limits now (`size.py --image-budget`):

  | Build | Needs | Budget | Image | Image budget |
  |---|---:|---:|---:|---:|
  | MEGA65, text | 72897 | 90074 | 72698 | 89088 |
  | MEGA65, windowed | 73211 | 90074 | 72840 | 89088 |
  | Nexys4DDR, minimal | 23690 | 24538 | 23218 | 23552 |
  | Nexys4DDR, peer | 23972 | 24538 | 23500 | 23552 |

  At V2.2, the minimal build's image was 24218 words and the peer's
  25455, both past `0xDC00`: V1.2's Nexys4DDR files do not load whole
  under NiceMonMEGA65 V3.1 or later. At V3.3 the peer's was still
  23948, as its last 720 words are the runtime placed after the
  memory. Its history has 400 plies now, where 512, which saves 448
  words: a game goes to 336 plies, 168 moves, and the peer takes a
  move past them as illegal.
- The tools: NiceMonMEGA65 V3.1 dropped `tools/load.py` and the other
  old names. `make board-text` and `board-screen` run
  `tools/nicemon.py load --monitor`, and tools/board.py imports
  `lib.load` and `lib.boardlink` from its `tools/`.
- `make test`, `perft-deep`, `remote-relay`, `remote-gone`,
  `screen-game`, `screen-uci`, and `match-random` pass, and no
  `*.expected` file changes. `make board-test` passes on the MEGA65
  R6 under NiceMonMEGA65 V3.3, over Ethernet, and so does `make
  board-remote` against the Nexys4DDR's peer: 119 plies, a draw by
  repetition, in 170 seconds. `make board-match` passes: the board
  wins both games, by checkmate, against the host at 5000 nodes. The
  minimal build passes `tests/mini.input` on the Nexys4DDR
  (`runtest.sh` with `board` and `BOARDLINK="--eth IP"`).
- The nodes of 5 seconds on the board, as on 2026-11-11: every 11th
  position of mchess2's search suite, 50, each after `ucinewgame` with
  `go movetime 5000`, on the R6 under NiceMonMEGA65 V3.3, over
  Ethernet, in three runs of tools/board.py of under 1800 bytes. From
  the last info line of each search that ran more than 370 ms (47),
  paired with niceemu's steps for `go nodes N` of the same position to
  the board's N, which searches the same tree:

  | | min | 25% | median | 75% | max |
  |---|---:|---:|---:|---:|---:|
  | Nodes a second | 20616 | 32531 | 34999 | 36743 | 43089 |
  | Steps a node, niceemu | 1194 | 1437 | 1524 | 1675 | 2730 |
  | Steps a second, paired | 50.2M | 52.8M | 53.7M | 54.5M | 56.3M |

  So 5 seconds a move is about 175000 nodes, 1.9% more than the
  172000 of 2026-11-11, from 0.3% fewer steps a node and 1.1% more
  steps a second. That is within the spread of the positions, so
  `NODES`, the levels' tables, and the 54 million steps a second of
  the clocks stay as they are.

## 2026-11-22: The peer's next board (#31), and the wait on the host (#32)

- The peer kept the first board that sent it a NEW, and dropped the
  messages of every other board after that. It now lets go of the
  board once the game has ended and its last message has its ACK, at
  BYE, and when the board is gone. `tools/peer_boards.py` plays X, Y,
  and X again against it: before the change Y's NEW had no answer,
  after it all three get their game. The Nexys4DDR's peer fits by 654
  words (`make size`), 37 less than before.
- The CPU time of the host's front ends, with the network open and
  nothing to do, before and after `platform_wait` (a `poll` of the
  socket, and of the console until its input ends, for 5 ms at most):

  | Program | Before | After |
  |---|---:|---:|
  | `chess_text`, 5 s after `remote` | 4.99 s | 0.01 s |
  | `chess_peer`, 5 s | 5.00 s | 0.00 s |
  | `make remote-gone`, 30 s | about 30 s | 0.15 s |

  The tests pass the same, `make remote-relay` and `make remote-gone`
  too. The wait takes 10 words of the Nexys4DDR's peer, which fits
  by 644.

## 2026-11-21: The fixes after the review of dev-V1.2

A review of the branch gave 11 findings. What was measured for those
that changed how a program behaves, and one more that the checks on
the boards found. The boards: a MEGA65 R6 at 192.168.1.67, under
NiceMonMEGA65 V2.4-17-gaa15de1, and the Nexys4DDR at 192.168.1.66,
under V2.4, and the host at 192.168.1.3.

- The Nexys4DDR's peer, and its NICE stack. `make size` checked the
  peer without a run, so with no NICE stack: 26351 words of the 26579,
  "fits (+228)". In the build at `-O z`, `search` keeps 25 words on
  the NICE stack for each ply (6 registers, 18 words of its own, and
  the return address), and `quiescence` 11, to 63 plies. The peak of
  the minimal build, in niceemu, at 20000 nodes a search:

  | Position | Peak NICE stack, words |
  |---|---:|
  | `tests/mini.input` | 277 |
  | Kiwipete | 327 |
  | `8/8/8/4k3/8/8/8/K7 w`, the kings alone | 345 |
  | `8/8/8/4k3/8/4K3/4P3/8 w` | 381 |
  | `8/k7/p1p1p1p1/P1P1P1P1/8/8/8/K7 w` | 395 |
  | `4k3/8/8/p1p1p1p1/P1P1P1P1/8/8/4K3 w` | 445 |
  | `8/8/3k4/p1p1p1p1/P1P1P1P1/3K4/8/8 w` | 470 |

  The last but one at 200000 nodes reaches 620. So the peer did not
  fit. On the wasm stack the most is the book's move lists, 3104 bytes
  (`engine_book_move` 2048, `engine_book_moves` 1040, `main` 16), the
  776 words that `make size` shows; a search keeps 16 bytes a ply
  there, and `engine_search` 96, 1120 bytes at 63 plies. The peer for
  the Nexys4DDR now has a wasm stack of 4 KB, which gives 1024 words
  back. `make size` counts the minimal build's peaks for it, on
  `tests/size_mini.input`, a move of the book and the last position of
  the table. After all the fixes below the peer needs 25888 words, and
  fits by 691: 1161 words are there for the NICE stack, 46 plies of
  `search`. The 63 plies that the engine allows, 1575 words, do not
  fit; the minimal build, with 2349 words, has them.
  `make board-remote ETH=192.168.1.67 ETH2=192.168.1.66`, the R6's text
  front end against this peer: 107 plies to checkmate in 148 seconds,
  and with all the fixes 153 plies in 217 seconds, the same moves in
  both logs.
- A move after the other board's UNDO? left the request standing, in
  both front ends. Two text front ends on the host: A plays e2e4 and
  asks to take it back, B plays e7e5 and then types `undo`. Before, A
  printed nothing of it, and kept
  `rnbqkbnr/pppp1ppp/8/4p3/4P3/8/PPPP1PPP/RNBQKBNR w`: B then takes
  back its own e7e5, and sends UNDO!, which A ignores. Now B's `undo`
  asks A, and A prints so. On the R6, the windowed
  front end as B against the host as A: before, U made the host print
  nothing; now the host prints that 192.168.1.67 asks to take back its
  move, and the board "Asked to take back."
- A board that vanished while it was to move was never gone, as
  `remote_gone` looked only at this side's messages. `remote.c` now
  sends a silent board a HELLO? after 5 seconds, and it is gone after
  30 seconds of nothing. `make remote-gone`: of two text front ends in
  a game, B is killed while A waits for its turn; A prints `gone` 30
  seconds later, gives up the wait, and ends at the end of its input.
  Before, it printed no `gone` in 45 seconds, and did not end in 15
  more, with its input ended. The host's text front end
  against the Nexys4DDR's peer: no line of hello or gone in two
  silences of 12 seconds, and `gone` 30 seconds after the last message
  when the peer had quit. The peer is 124 words more for it.
- M during a ponder, in the windowed front end, on the R6 against the
  host's text front end, with the book off: M, the engine's e2e4, with
  d7d5 expected, M again during the ponder, and d7d5 from the host.
  Before, the board played b1c3 by itself, 0.6 seconds later. Now it
  plays nothing, and shows "White to move".
- Not a finding: of two boards that answered L together, the R6 found
  one, the host, and L again left the network. `remote_poll` read on
  after its first message, and dropped the HELLO! of the Nexys4DDR,
  which comes once. It now stops at the first message. L then shows
  192.168.1.66, L again 192.168.1.3, and L again leaves. The peer is
  77 words less.
- L to the next board, on the R6 with both boards found and the first,
  the host, then ended: N, and L. Before, the row read "Asked
  192.168.1.66 for a game", with no NEW sent there. Now it reads "Board
  192.168.1.66: N game, L next", and N starts a game with it.
- A line that ends at CR: `tests/mini.input` with its lines ended at
  CR and at CR LF by turns got 7 of the 20 lines of
  `tests/mini.expected` from the minimal build before, and gets all
  now. On the Nexys4DDR the peer ended at `quit` and a CR. The minimal
  build for the Nexys4DDR is 19 words more, and the peer 20.
- `go nodes 0`: the minimal build before did not end on
  `position fen 8/P6k/8/8/8/8/8/K7 w - - 0 1` and `go nodes 0`, in 10
  seconds on the host. Now it replies `bestmove a7a8q`, at its 20000
  nodes.
- The first HELLO? to the Nexys4DDR's peer, sent when its name had
  come, got no answer; one 1.5 seconds later did. The peer printed its
  name before it opened its network. It prints it after now, and
  `make board-remote`'s log has the Nexys4DDR's hello. On the host,
  with a B that starts half a second late, host_remote_text failed
  before, and passes with remote_test.py waiting for B's name.
- The version of the protocol: the R6's windowed front end, sent
  `HELLO! 2 full` from the host, kept "Looking for boards", with the
  message "A board of another version."; sent `HELLO! 1 full`, it
  listed the host.

`make test`, with host_remote_talk and host_mini_cr new in it, `make
remote-relay`, `make remote-gone`, and `make size` pass.

## 2026-11-17: make board-remote (#27)

`make board-remote ETH=192.168.1.65 ETH2=192.168.1.66`: the R3's text
front end, white, by `remote auto movetime 2000`, against the
Nexys4DDR's peer, black, at 20000 nodes: 153 plies to checkmate by
white, in 217 seconds. The logs agreed, and the host's referee found
every move legal.

## 2026-11-17: The windowed front end in remote play (#27)

The R3's windowed front end (`build/mega65/chess_screen.bin`, level 1,
book on, ponder on) against the Nexys4DDR's peer (20000 nodes), by the
keys L, N, and M, with a pause after each: 72 plies to checkmate by
the Nexys4DDR, as black, in 41 seconds, the same moves in both logs.
The screen showed the other board's address as black's player.

The first run stopped after N: A and D, the keys first chosen for the
engine and the draw, are files of a typed move, so A began a move
instead. They are M and = now.

## 2026-11-17: The text front end in remote play (#27)

The text front end's `remote` commands, on the R3 (192.168.1.65,
`build/mega65/chess_text.bin`, `remote auto movetime 2000`, white)
against the Nexys4DDR's peer (192.168.1.66, 20000 nodes, black): 107
plies to checkmate by white, in 2 minutes 38 seconds, with no error
and no gone, and the same moves in both logs. On the host, a person's
moves, a draw and an undo that the peer refused, and a resignation
went as the log of the peer shows.

## 2026-11-16: Remote play between the boards (#27)

`src/ui/peer.c`, the player whose engine plays, with `src/ui/remote.c`,
built for both boards with the monitor's UDP entries (`-D NICE_NET`),
both under NiceMonMEGA65 V2.2: the R3 at 192.168.1.65, the Nexys4DDR
at 192.168.1.66.

- Size: the Nexys4DDR's build needs 26223 words of its 28627, before
  the NICE stack, about 280 words: 12137 words of code before the
  memory, 2232 more than the minimal build. About 2100 words are left.
- The Nexys4DDR against the host's peer, over the LAN, at 5000 nodes a
  move: the host sent HELLO? and NEW, and the game went to checkmate,
  with the same moves in both logs.
- The R3 (white, 20000 nodes) against the Nexys4DDR (black, 5000
  nodes): 113 plies to checkmate by white, in under a minute, with
  no error and no gone, and the same moves in both logs.
- The board tools of a NiceMonMEGA65 checkout on dev-V2.2.1 type
  `SYS 0x8000`, which the V2.2 monitor does not know (#29); a checkout
  at tag V2.2 ran them.

## 2026-11-16: The minimal build for the Nexys4DDR

The build of #28, `build/nexys/chess_mini.bin`: `src/ui/mini.c` and
`src/ui/miniuci.c`, at `-O z`, `TT_BITS=8`, with the book, one page of
memory of which `--memory-bytes auto` reserves up to `__heap_base`.

- Size, by `make size`: 9907 words of code before the memory, and 565
  of the runtime after it, 10472 in all. The memory reserved is 13736
  words of the page's 16384: the wasm stack 2048, the data 2178, and
  the zero-initialized data 9510. The peak NICE stack on
  `tests/mini.input` is 277 words, and the peak wasm stack 776. So the
  build needs 24485 of the 28627 words of its budget, and 4142 are
  left, against about 1100 that the UDP peer of #27 needs.
- Speed: `go`, 20000 nodes, took 31381609 steps from the position of
  Kiwipete, 29418859 from a Ruy Lopez after 12 moves, and 42481724
  from position 3 of the perft suite: 0.5 to 0.8 seconds at 54
  million steps a second. The text front end at `-O 2`, with
  `TT_BITS=14`, took 24755606 steps from Kiwipete, with the same move;
  the minimal build takes 27% more.
- `make match-mini`: the build in niceemu won both games against
  random moves, each move checked by the host build as the referee,
  in 41 seconds.
- The host build, niceemu's, and the Nexys4DDR's under the stand-in
  monitor give the same replies to `tests/mini.input`.

## 2026-11-16: nice_cpu V2.2

The pin went from V2.0 to V2.2, for `--memory-bytes` (nice_cpu#165),
before the minimal build of #28.

- Size, by `make size`: the text front end has 21095 words of code,
  40 more than at V2.0, and 2421 of data, 4 more. The windowed front
  end has 20797 and 4001, 12 and 4 more. The peak stacks do not change.
- Speed: `go nodes 200000` from the position of Kiwipete took
  276832391 steps, 7390 more than at V2.0, with the same move, score,
  and principal variation. That is 0.003%.
- V2.2's `nicebuild.py` joins the float library of the FPU, which
  NiceMonMEGA65 does not have. The text front end built with
  `--no-fpu` is the same, word for word, so no float library is
  joined, and the MEGA65 builds take no `--no-fpu`.
- `make test`, `perft-deep`, `screen-game`, `screen-uci`, and
  `match-random` pass, and no `*.expected` file changes.

## 2026-11-13: The fixes after the review of dev-V1.1

A review of the branch gave 12 findings. What was measured for those
that changed how a program behaves:

- The windowed front end, the move the engine expects: `undo` did not
  clear it, and `ponder` makes it without a check. With P off, a move,
  U, and P on, the engine pondered a move of a position that was no
  longer on the board. The keys `o p e2e4 f1b5 u p g1f3` in niceemu
  ended with three bishops a side,
  `rnbqkbnr/pppbpppp/8/1B6/4p3/5N2/PPPP1PPP/RNBQKB1R`: the move expected
  after f1b5 c8d7, b5d7, was made with no bishop on b5 and none on d7.
  `undo` now clears it. `tests/screen_undo.keys` is those keys.
- The text front end, a search with no limit: `go ponder` or
  `go infinite` and then `quit` did not end, as the search hears only
  stop, ponderhit, and isready, and reads no more once another line
  waits. Nor did it end at the end of the input. The host build ran
  until it was killed, in each of the three cases. Such a search now
  ends at the next read, 1024 nodes on, when another line waits or the
  input has ended. A search with a limit is as before:
  `go movetime 300` and then `quit` takes its 300 ms, and `go depth 5`
  at the end of the input reaches depth 5. `tests/search.input` has
  `go ponder` and `quit`, and `tests/search_end.input` `go infinite` at
  the end of the input. On the board, the bestmove came 17 ms after a
  `quit` during `go ponder`, and 30 ms after another line, `debug on`,
  during `go infinite`. As before, it came 10 ms after `stop`, a
  `ponderhit` started the clock of the search, and `go movetime 2000`
  with `quit` behind it took 2.03 seconds. `make board-test` passes.
- The windowed front end's main loop took the position from the engine
  each time round, with its legal moves, though `play`, `new_game`, and
  `undo` had done so. 200 cursor keys in niceemu: 12.31M steps before
  and 7.68M after, so a key takes 37,000 steps in place of 60,000, 0.7
  ms on the board in place of 1.1.
- `tools/match.py`'s referee asked the text front end for the FEN and
  the legal moves again for each move, and made the move's SAN with no
  PGN to write. 20 games of random moves, with no PGN: 0.54 seconds
  before and 0.17 after, with the same result. The PGN of 6 games at
  800 nodes is the same as before.
- `tools/analyze.py` took a move with no comment for a move of the
  book, and cutechess-cli gives the moves of its openings the comment
  `book`. In 6 games of the rating of 2026-11-12, each side had 72
  moves in the opening before, 48 of them of the opening file, and 24
  after; the engine's mean loss there was 34.8 centipawns before and
  77.5 after, and the report's part on the book was not printed
  before. A Stockfish that ended left `analyze.py` waiting for its
  lines for ever; it is an error now.

## 2026-11-13: The mop-up term with pawns, and with more pieces

The review asked two things of the mop-up term (eval.c, `mop_up`).
With a bishop, a knight, and pawns against the bare king it gives the
bonus of the corner, as with bishop and knight alone, up to 520 cp:
does that keep the engine from its pawn? And the term is off above a
phase of 4, such as with queen and knight, or two rooks and a knight:
does the engine mate there?

Both were measured with `tests/matesuite.c`, on random legal
positions, half of them with black as the stronger side: the engine at
a number of nodes against the bare king at 2000, and the count of the
mates within 50 moves.

Bishop, knight, and one pawn, 112 positions:

| Nodes | The corner's bonus, as it is | The other bonus, when there is a pawn |
|---:|---:|---:|
| 1000 | 109 of 112 | 102 of 112 |
| 3000 | 109 of 112 | 100 of 112 |
| 10000 | 111 of 112 | 109 of 112 |
| 30000 | 111 of 112 | 111 of 112 |

More pieces than a phase of 4, 48 positions, 6 each of queen and
knight, two rooks and a knight, queen and rook, two queens, queen and
bishop, two rooks and a bishop, queen and two knights, and rook,
bishop, and two knights:

| Nodes | No term, as it is | Longest | The term from a phase of 2 | Longest |
|---:|---:|---:|---:|---:|
| 1000 | 48 of 48 | 26 | 48 of 48 | 37 |
| 3000 | 48 of 48 | 17 | 48 of 48 | 44 |
| 10000 | 48 of 48 | 17 | 48 of 48 | 13 |
| 30000 | 48 of 48 | 12 | 48 of 48 | 10 |

The term is kept as it is. With a pawn the corner's bonus mates more
often than the other one, 440 of 448 games against 422. With more
pieces the search mates without the term, in all 192 games, and with
it the mates at 1000 and 3000 nodes are longer; the term there would
also cost its test in each evaluation of a middle game. The comments
in eval.c said otherwise, "at least a rook or two minor pieces" and
"has only those", and now say what the code does.

## 2026-11-13: The windowed front end as lichess-bot's engine

`tools/lichess_engine.sh` ran the text front end, through
`tools/board_uci.py`, so the MEGA65's screen showed nothing of a game.
`tools/screen_uci.py` is a UCI engine that plays the windowed front end
by its keys instead, and `lichess_engine.sh` now runs it. The front end
is as it was: all of it is in the keys that a player has.

The time of a move. The front end has its own time controls, three of
them, and its own flag, which would not be lichess's. So it plays with
none, at level 5, which takes up to 45 seconds a move, and the script
presses Esc when the time of the move, from go's clock, is up. On the
board, during `go infinite`, `stop` gave the `bestmove` after 81 ms,
and `isready` its answer after 6 ms.

A position by its moves. The keys make the moves of one side, and the
engine answers each at once. For the other side's move, the script
presses S while the engine thinks: the engine moves, then moves for
the other side too, both hurried by Esc, and U takes the two moves
back, with the side to move now the keys'. A game of 20 plies was set
up in 2.9 seconds on the board, with the book on, and one of 7 plies
ended with the right FEN. In niceemu, 12 positions of 2 to 12 random
plies, 7 of them with the book, all ended with python-chess's
position.

The first version turned pondering off for this, with P, and on again
at the end. Its second game in niceemu ended with g6h5, a capture on
h5, where nothing stood. `undo` does not clear `expected`, the move
the engine expects, so after the engine's moves, U, and P, the front
end ponders on a move of another position, on its own board, as the
code review of the branch had found. With pondering left on, the
search of each pondering clears `expected` before the U, and the
positions above were right.

The end of a game. When the program ends, the monitor writes
"Returned 00000000" and its prompt over the board, and the pieces show
as letters, in the ROM's font. So on quit the script leaves the front
end running, and the screen keeps the last position.

One game on the board, over the debug UART, as lichess-bot plays one:
`tools/lichess_engine.sh` under python-chess 1.11.2, with `OwnBook`,
at 120+2 with 2 seconds of overhead off the clock, as black against
`build/host/chess_fast` at 20000 nodes a move, which waited 0 to 4
seconds before each move. The board won in 40 moves
(games/board-screen-uci-20261113.pgn); the game was ended as resigned
after four scores of -700 cp or less of the host's engine. No move
took more than 0.09 seconds over its time, 5.56 seconds at the most,
and the board had 49 of its 120 seconds left. The ping at the end
took 6 ms and the quit 15 ms.

The load of the windowed front end takes 9.6 seconds over the debug
UART, at the start of each game. A position by its FEN went to the
text front end, loaded in its place, which answered after 10.1
seconds, and the next go after 1.1.

`make screen-uci` plays two games in niceemu, at level 1, against the
host build at 2000 nodes a move, from an opening of two plies, with no
text front end: 93 seconds. The Ethernet port stopped answering during
the day, so the runs on the board were over /dev/ttyUSB1.

## 2026-11-13: The board hears its input during a search

BOT.md, `tools/lichess-bot.yml`, and `tools/board_uci.py` said that
the board does not read its input while it searches, and gave that as
the reason for `ponder: false`. The sentence is of ec3089a, of
2026-11-04, hours before the search began to read the console (#9,
5c84cc1). Pondering in UCI (#17) was measured on the host only.

`build/mega65/chess_text.bin` of 1be89f7 on the board, over Ethernet,
through `tools/board_uci.py`. The times are on the PC, from the write
of the line to the read of the answer:

| Search | Line, 3 to 4 seconds in | Answer | After |
|---|---|---|---:|
| `go infinite` | `isready` | `readyok` | 28 ms |
| `go infinite` | `stop` | `bestmove` | 35 ms |
| `go ponder wtime 60000 btime 60000` | `ponderhit` | `bestmove` | 2056 ms |
| `go ponder wtime 60000 btime 60000` | `stop` | `bestmove` | 8 ms |
| `go ponder wtime 60000 btime 60000` | `quit` | none | |

So the board hears `stop`, `ponderhit`, and `isready` during a search,
as the host does. After the `ponderhit` the search went on for the
time of a move: a `go` with the same clocks, in another position, took
1617 ms.

The `quit` was not heard: `poll_input` leaves a line that is not one
of the three for the main loop, and then reads no more, so a `stop`
sent after it was not read either. `board_uci.py` gave up after its 10
seconds, and the program searched on, at depth 10 after 96 seconds,
until the debug link's `hold` and `go` put the board back at the
monitor's prompt.

One game followed, through python-chess 1.11.2, as lichess-bot
(65f88bc) drives an engine: `tools/lichess_engine.sh`, which then ran
`board_uci.py`, with `OwnBook`, and `play` with `ponder=True`, at
120+2 with 2 seconds of overhead
off the clock. The opponent was `build/host/chess_fast` at 20000 nodes
a move, which waited 0 to 4 seconds before each move. The board won
in 27 moves (games/board-ponder-pychess-20261113.pgn); the game was
ended as resigned after four scores of 700 cp or more. Of its 22
`go ponder`, 12 ended with `ponderhit` and 10 with `stop`, each
followed by its `bestmove`. Its moves out of the book took up to 5.6
seconds, and it had 83 of its 120 seconds left at the end.

lichess-bot ends a game with python-chess's `ping` and `quit`. While
the engine ponders, the ping sends `stop` before its `isready`, so the
`quit` comes after the `bestmove`: on the board the ping took 30 ms
and the quit 16 ms, 4 seconds into a ponder search, and the board was
at the monitor's prompt after them. So lichess-bot can have the board
ponder: `ponder: false` is a choice, not a need. The `quit` that is
not heard is one with no `stop` before it, as from the end of
`board_uci.py`'s stdin.

## 2026-11-12: A rating of each strength, after #21

`make rate LEVELS= STRENGTHS="1 2 3 4 5" ELOS="1320 1600 1900 2200"
GAMES=200 CONCURRENCY=10`, with the engine of 724eb49: each strength
at its share of 258000 nodes a move, Blitz 3+2's first move on the
board, with its noise, against Stockfish 16 at UCI_Elo 1320, 1600,
1900, and 2200, at 60+0.6. 200 games for each strength against each
Stockfish, from 8moves_v3.pgn, each opening with both colors: 4000
games, 800 a strength. It took 9 hours 10 minutes, from 05:14, 10
games at a time on 20 cores. There were no losses on time and no
illegal moves.

| Strength | Noise | Share | sf1320 | sf1600 | sf1900 | sf2200 | All | Ordo | 2026-11-10 |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 5 | | all | 95.0% | 86.2% | 66.8% | 53.5% | 75.4% | 2082 ± 32 | 1852 |
| 4 | ±90 | 1/1.5 | 93.5% | 78.2% | 54.5% | 36.8% | 65.8% | 1950 ± 33 | 1729 |
| 3 | ±160 | 1/2.2 | 86.0% | 58.8% | 38.5% | 18.0% | 50.3% | 1752 ± 32 | 1576 |
| 2 | ±360 | 1/3 | 63.2% | 27.2% | 14.2% | 2.2% | 26.8% | 1448 ± 33 | 1280 |
| 1 | ±500 | 1/3.8 | 41.5% | 14.5% | 5.5% | 2.2% | 15.9% | 1284 ± 37 | 1136 |

Every strength is 150 to 230 above the rating of 2026-11-10, at
139500 nodes a move with the old tables: PeSTO's tables, #21, and the
nodes of 172000 for 5 seconds. Full strength gained the most. The
steps from strength 1 up are 165, 304, 198, and 132: 798 Elo from 1
to 5, against 717 before. The step from 2 to 3 is still about twice
the others.

## 2026-11-12: A rating of each level, with noise

`make rate ELOS="1320 1600 1900 2200" GAMES=200 CONCURRENCY=10`, with
the build of 724eb49: `build/host/chess_fast` at 1/9, 1/3, 1, 3, and 9
times 172000 nodes a move, with the noise of each level (±800, ±600,
±320, ±170, and 0 cp), against Stockfish 16 at UCI_Elo 1320, 1600,
1900, and 2200, at 60+0.6. 200 games for each level against each
Stockfish, from 8moves_v3.pgn, each opening with both colors: 4000
games, 800 a level. cutechess-cli 1.5.1, Ordo 1.2.6. It took 9 hours
10 minutes, from 2026-11-11 19:47, 10 games at a time on 20 cores.
There were no losses on time and no illegal moves.

| Level | Nodes a move | Noise | sf1320 | sf1600 | sf1900 | sf2200 | All | Ordo | Target |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 19111 | ±800 | 4.0% | 1.2% | 0.0% | 0.2% | 1.4% | 789 ± 99 | 900 |
| 2 | 57333 | ±600 | 28.0% | 10.0% | 3.5% | 0.5% | 10.5% | 1185 ± 44 | 1240 |
| 3 | 172000 | ±320 | 79.5% | 47.0% | 26.0% | 9.2% | 40.4% | 1633 ± 33 | 1585 |
| 4 | 516000 | ±170 | 92.8% | 76.2% | 61.8% | 35.0% | 66.4% | 1964 ± 33 | 1930 |
| 5 | 1548000 | 0 | 98.2% | 90.5% | 82.8% | 68.2% | 84.9% | 2240 ± 37 | 2270 |

Ordo rated the levels in one pool, with each Stockfish anchored at its
UCI_Elo. Each rating is within about 110 of the estimate of
2026-11-11, and levels 2 to 5 within 60. The steps from level 1 up are
396, 448, 331, and 276: 1451 Elo from 1 to 5, against the 1370 aimed
at, and less even than the 340 a step of the estimate. The step from
3 to 2 is the widest, and from 5 to 4 the narrowest.

Level 1 is the least sure. It scored 11 points in 800 games, 8 of
them against Stockfish 1320, more than 500 above it; the ± 99 of
Ordo does not count the error of the anchor so far below its lowest
UCI_Elo.

## 2026-11-11: Noise at the lower levels

The levels of the windowed front end set only the time of a move, and
level 1 was too strong: about 1600 on 2026-11-09, and more since,
with PeSTO's tables (about +150 at full strength) and #21 (1.61 times
the nodes, about +60). The aim: about 900 at level 1, and even steps
up to level 5. The change is the least that does it: each level keeps
its time, and gets noise in the evaluation, as the strengths do.

The noise was estimated from the ratings above, not measured:

- The levels without noise, at the nodes of 172000 a move for level 3:
  about 1820, 1980, 2060, 2190, and 2270 (the ratings of 2026-11-09,
  plus about 150 for the tables, plus about 60 for 1.85 times the
  nodes, at about 112 Elo for 3 times).
- The cost of the noise, from the strengths of the PeSTO run: with
  their share of the nodes taken out (about 60 Elo for 1/1.5, 120 for
  1/2.2, 170 for 1/3, and 215 for 1/3.8, by the levels' 112 for 3
  times), ±90 cp costs about 105 Elo, ±160 about 235, ±360 about 535,
  and ±500 about 610; ±600 at 1/3.8 of the nodes, in the scan of
  2026-11-10 with the old tables, about 720.
- The targets, 900 to 2270 in 4 steps of about 340: 900, 1240, 1585,
  1930, and 2270.

| Level | Nodes | Without noise | Target | Cost | Noise |
|------:|------:|--------------:|-------:|-----:|------:|
| 1 | 19111 | 1820 | 900 | 920 | ±800 |
| 2 | 57333 | 1980 | 1240 | 740 | ±600 |
| 3 | 172000 | 2060 | 1585 | 475 | ±320 |
| 4 | 516000 | 2190 | 1930 | 260 | ±170 |
| 5 | 1548000 | 2270 | 2270 | 0 | 0 |

Level 1 is the least sure: ±800 is beyond all the data, and 900 is
more than 400 below the lowest UCI_Elo of Stockfish, 1320, the lowest
anchor. Each estimate has an error of 100 or more.

The engine has engine_set_noise for this: full strength, with noise.
The text front end has the UCI option Noise, 0 to 1000, so that
`make rate` plays each level with its noise. In `make screen-game`,
the host engine at 2000 nodes now mates level 1 at move 39, where
level 1 mated it at move 37 before. `tests/screen_ponder.keys` plays
g1f3 and b1c3 the other way round, so that its game still has a ponder
hit, with the noise of level 1.

## 2026-11-11: The nodes of 5 seconds on the board, after #21

Measured as on 2026-11-04: every 11th position of mchess2's search
suite, 50, each with `go movetime 5000`, on the MEGA65 R6 under
NiceMonMEGA65 V2.0, over the serial port, with the build of 501033b
(`--trust-alignment --byte-windows` and the new `gen_moves`). From the
last info line of each search that ran more than 370 ms (47):

| | min | 25% | median | 75% | max |
|---|---:|---:|---:|---:|---:|
| Nodes a second | 20335 | 32102 | 34353 | 36238 | 42450 |
| Steps a node, niceemu | 1198 | 1436 | 1528 | 1679 | 2731 |
| Steps a second, paired | 49.6M | 51.8M | 53.1M | 53.8M | 55.5M |

So 5 seconds a move is about 172000 nodes, against 93000 on
2026-11-04. The same positions in niceemu, with `go movetime 270000`,
end at the same depth as on the board in 43 of the 47.

Of the gain, #21 is a factor of 1.61: the build just before it
(901d55b) takes 2466 steps a node at the median on these positions.
The rest came before: at 2466 steps a node, the board searched about
21500 nodes a second, 107000 in 5 seconds, so the 93000 was already
low. The board runs 53.1M steps a second, against 51.9M on
2026-11-04: the cycle more of a byte read through a byte window does
not show.

`make rate`'s `NODES` is now 172000, and the strengths' 3/2 of it is
258000 a move. The ratings above, at 93000 and 139500 nodes, are of
fewer nodes than the board now searches.

The monitor's input buffer is 2048 bytes, and during a search the text
front end reads at most a line ahead, so a run of all 50 positions
stopped with board.py's "the program's input buffer is full". They
went to the board in three runs of tools/board.py instead, of under
1800 bytes each.

## 2026-11-11: gen_moves in 479 steps a call (#21)

`gen_moves` took 40% of the steps of `make profile`, at 1771 steps a
call. 87% of the calls are captures-only, from `quiescence`: such a
call took 1718 steps to find 2.4 moves, so most of the work was
squares that give no move. The new `movegen.c` is the C version of
#21:

- Four copies of the loop over the pieces, by side and by mode: one
  `always_inline` function takes the side and `quiet` as constants.
- A `switch` on the piece, with each direction written out, so every
  offset is a constant.
- "A piece of the other side" as one unsigned compare: as unsigned
  numbers black's pieces are above `IV`, and white's are 1 to 6.
- A fast path for pawns. A pawn that promotes, or one that may capture
  en passant, takes `pawn_slow`, the code of before.
- In the captures-only rays, the capture is added by `add_capture`,
  not inlined, so the loop of a ray keeps nothing of the move.

The moves come in the same order, so the search does not change. It
relies on what `fen.c` and `make_move` keep true: a side's piece list
holds its king, no pawn is on the first or the eighth rank, and an en
passant square is on the rank of the side to move.

On the workload of `make profile`, `gen_moves` takes 479 steps a call,
and `add_capture` 15; the program takes 96.28M steps, from 135.72M
(−29.1%), with the same `info` and `bestmove` lines. With the flags of
the entry below, that is −40.5% from 161.93M. The MEGA65 builds need
about 2640 words more (text 70256, screen 70392).

Not done (the figures are #21's):

- `gen_moves` in hand-written assembly: 386 steps a call, 4.6% fewer
  steps for the program than the C, for a second generator to keep in
  step with the first and 2435 words more.
- A capture helper that takes the two squares as numbers (625 steps a
  call), every capture through a helper (531 to 538), and
  `__builtin_expect` (the same code).
- The math unit's CLZ, CTZ and POPCNT: they need bitboards.

In #21's measure of 500 steps a call, about 124 are the loop over the pieces, 3 of
them a piece the range check of the `switch`. 42% of the function's
cycles are the flushes of taken jumps, and black's pawns take 5 steps
a square to white's 3, because the translator does not fold a negative
constant offset into the address. Those are matters for nicewasm.

The timed searches of the windowed front end search more nodes in the
same steps: `tests/screen.expected` has more nodes, and in
`tests/screen_clock.expected` and `tests/screen_ponder.expected` the
engine plays other moves. With a trace of the front end, the keys of
screen_ponder still give a ponder hit (at move 2, not 1), misses, and
the end of a ponder by a key. The game of `make screen-game` is
recorded again: black mates at move 37.

## 2026-11-11: --trust-alignment and --byte-windows (#21)

Two options of nicebuild.py in nice_cpu V2.0, which the build did not
use:

- `--trust-alignment` leaves out the alignment test of every access of
  4 bytes. clang's alignment hints are exact, so the test never fails;
  a misaligned access would read or write the wrong word, with no
  trap. Nothing in `src/` casts a pointer to a wider type.
- `--byte-windows` reaches the memory through the byte windows of
  nice_cpu's SYSTEM.md §9. niceemu has them from V2.0 on, and
  NiceMonMEGA65 from V2.0 on (NiceMonMEGA65#90), so the MEGA65 builds
  need that monitor. On the board, a read of a byte or a halfword
  through a window takes a cycle more than a read of a word.

With both, on the workload of `make profile` (the 24 Bratko-Kopec
positions at 3000 nodes), the steps go from 161.93M to 135.72M
(−16.2%), with the same `info` and `bestmove` lines. On
`tests/search.input` they go from 202.5M to 161.9M (−20.1%). The
MEGA65 builds need 9277 words fewer (text, 76892 to 67615) and 7665
fewer (screen, 75413 to 67748).

The fixed-node tests do not change. The timed searches of the
windowed front end search more nodes in the same steps: the figures
of `tests/screen.expected` and `tests/screen_ponder.expected` changed,
not the moves, and the game of `make screen-game` is another one,
recorded again with the defaults of `tools/screen_game.py`. Black
mates at move 56.

## 2026-11-11: Mop-up with bishop and knight (#24)

With a bishop and a knight the mate is only in a corner of the
bishop's colour. `tests/matesuite_bn.input` has 4 positions of KBNK,
the bare king in the centre and in the wrong corner, played as in the
entry below at 1000, 3000, 10000, 20000, 30000, 60000, and 93000
nodes: 28 games. With the mop-up term of e611da8 only, the engine
mated in 7 of them within 50 moves.

The term was given, for KBNK, a bonus by the bare king's Manhattan
distance from the nearer corner of the bishop's colour. Weights were
tried (host, about 40 settings): the corner 10 to 200 cp a step,
squared or not; the kings' distance 4 to 40 cp a step, Manhattan or
Chebyshev; the distance from the centre 0 or 10 cp a step; and the
knight's distance from the bare king. All mated in 14 to 23 of the
28 games, with the failures in different positions and at different
nodes from one setting to the next. The games that failed reached the
50-move limit with the bare king near an edge but not mated: at these
nodes the search reaches about depth 6, and the mate takes a long
exact plan.

A larger transposition table did not help: with 2^12 to 2^20 entries
(2^14 is used, 32K words) the counts went up and down by about 3 with
no trend. A search of up to 93000 nodes stores at most that many
positions, so a larger table does not make it deeper. On the MEGA65
the next size, 2^15, needs 32K more words, and 17K are free.

Kept: 40 cp a step of the corner distance (0 to 7) and 20 cp a step of
the kings' Manhattan distance, without the centre: 23 of 28. It costs
146 words, and 0.02% of the steps of `make profile`.

## 2026-11-11: Mop-up against a bare king (#20)

The engine did not always mate with king and rook against king: the
tables pull both kings to the centre, and a mate with a rook can be
deeper than the search. A 3- or 4-piece table was weighed and not
used: KRK by distance to mate is about 82K entries even with the
board's 8 symmetries, more than the 19K words left, and a table of
win or draw only does not say how to make progress.

The term (eval.c, `mop_up`): when one side has only its king and the
phase is 2 to 4, 10 cp for each step of the bare king's Manhattan
distance from the centre, and 4 cp for each step that the kings are
nearer than 14. `tests/matesuite.c` plays 9 positions of KRK and KQK,
the engine at a number of nodes against the engine at 2000, and counts
the mates within 50 moves:

| Nodes | Mated, before | Longest | Mated, with the term | Longest |
|---:|---:|---:|---:|---:|
| 1000 | 3 of 9 | 31 | 9 of 9 | 29 |
| 3000 | 4 of 9 | 18 | 9 of 9 | 23 |
| 10000 | 7 of 9 | 48 | 9 of 9 | 17 |
| 18000 | 7 of 9 | 19 | 9 of 9 | 16 |
| 20000 | 6 of 9 | 28 | 9 of 9 | 18 |
| 25000 | 9 of 9 | 50 | 9 of 9 | 15 |
| 30000 | 7 of 9 | 34 | 9 of 9 | 16 |
| 40000 | 8 of 9 | 50 | 9 of 9 | 15 |
| 60000 | 7 of 9 | 22 | 9 of 9 | 13 |
| 93000 | 9 of 9 | 39 | 9 of 9 | 14 |

Its cost (`make profile`): 161.04M to 161.86M steps, 0.5%. evaluate
went from 28.0 to 33.2 steps a call; mop_up, not inlined, is called
in 4518 of the 67079 calls, from the rook and pawn endings, at 104
steps. Inlined, evaluate took 55.6 steps a call. The MEGA65 builds
grew by about 280 words.

## 2026-11-11: A penalty for the king's shelter (#3)

The games against Stockfish 2000 (the entry below) were looked at
again, for the king. In 2868 positions with the engine to move out of
the book, the opponent's queen on the board, and both scores within 4
pawns, the engine's own score was compared with Stockfish's. The
engine thinks itself about 0.4 pawns better than Stockfish does on
average, more so when its own king is attacked than when the
opponent's is:

| Pieces attacking the king's zone | Own king | Opponent's king |
|---|---|---|
| 0 | +32 cp | +38 cp |
| 1 | +56 | +63 |
| 2 | +99 | +63 |
| 3 | +159 | +83 |

| Files at the king without a pawn of its side | Own king | Opponent's king |
|---|---|---|
| 0 | +41 cp | +59 cp |
| 1 | +76 | +44 |
| 2 | +202 | +57 |

A least-squares fit gave about 50 cp a file without a pawn: +55 at its
own king, -49 at the opponent's. About 9 of the 17 blunders were
attacks on its own king. It castles earlier than its opponent: its
king was in the centre at move 16 in 17 of 85 games, Stockfish 2000's
in 44.

The term: in the middle game only, for each of the king's file and
the files beside it, 10 cp if its side's pawn is two ranks ahead of
the king and not one, and 40 cp if neither rank has one; scaled by a
percentage. It was tried and not kept.

Computed in evaluate, from six squares a king, it cost 142 steps a
call, 6.1% more steps a node (`make profile`, 161.0M to 170.8M). Kept
up to date in make_move instead (computed again only when a king
moves, or a pawn moves or is taken on one of the six squares, and
restored by undo_move from the history) it cost 3.8% (167.2M), most of
it the tests and the copy in make and undo, not the computation.

Against the current build, 2000 games each, at 93000 nodes a move for
both:

| Weight | Elo |
|---|---|
| 25% | +9.2 ± 12.6 |
| 35% | +9.7 ± 12.6 |
| 50% | +18.4 ± 13.0 |
| 100% | -3.8 ± 13.1 |
| 150% | -30.3 ± 13.3 |

And with the term's nodes cut by its cost in steps, so that both
sides take the same time on the board:

| Weight | Nodes, against 93000 | Elo |
|---|---|---|
| 50%, in evaluate | 87650 | -8.2 ± 12.9 |
| 35%, in make_move | 89600 | -1.2 ± 12.9 |
| 50%, in make_move | 89600 | -1.4 ± 12.9 |
| 70%, in make_move | 89600 | -9.7 ± 12.8 |

The shelter is worth about 10 Elo at equal nodes, at half the weight
of the fit, and its steps take that back. The weight from the fit is
too large: the gap between the engine's scores and Stockfish's is
partly the depth of the search, not the evaluation. The attacks it
misses are quiet moves found deeper in the search, so the search
was tried next.

Late move reductions without the moves near the king: a late quiet
move to a square within 1 or 2 squares of the opponent's king was
searched at the full depth. It costs no steps (160.9M against 161.0M),
and at 93000 nodes each, 2000 games, it scored +2.4 ± 12.8 (1 square)
and -7.3 ± 12.8 (2 squares): the nodes spent on those moves are taken
from the rest of the tree. It was not kept.

At 93000 nodes a move, these changes for the king are each worth about
10 Elo or less, the error of a 2000-game match. The work stopped here.

## 2026-11-11: Where the engine loses, against Stockfish 2000

cutechess-cli played build/host/chess_fast as on the board, at 93000
nodes a move with OwnBook on, against Stockfish 16 at UCI_Elo 2000 and
60+0.6, 100 games from the start position, each engine white in half,
without adjudication (games/nice-vs-sf2000-20261111-070937.pgn). The
engine scored 53 wins, 7 draws, and 40 losses: 56.5%, +45 ± 67 Elo.

`make analyze` (tools/analyze.py) had Stockfish at full strength score
each of the 10783 positions for 1 second, 18 at a time, in about 10
minutes. A move's loss is the drop in the mover's expected score, by
lichess's curve: a blunder from 0.30. The opening is moves 1 to 12;
the endgame, the positions with a phase of 8 or less after it.

The moves out of the book, per 100 moves, with the mean centipawns
lost:

| Phase      | Side      | Moves | cp lost | Mistakes | Blunders |
|------------|-----------|------:|--------:|---------:|---------:|
| opening    | engine    | 990   | 24.8    | 0.7      | 0.2      |
| opening    | Stockfish | 1200  | 22.9    | 0.3      | 0.2      |
| middlegame | engine    | 2472  | 33.9    | 0.9      | 0.5      |
| middlegame | Stockfish | 2465  | 38.9    | 1.0      | 0.4      |
| endgame    | engine    | 1885  | 17.0    | 0.4      | 0.1      |
| endgame    | Stockfish | 1885  | 17.7    | 0.4      | 0.3      |

The middle game decides the games. Of the 40 losses, 32 fell below an
expected score of 0.2 for good in the middle game, 7 in the endgame,
and 1 in the opening; of the expected score given away in them, 59%
was in the middle game, 22% in the opening, and 20% in the endgame.
Most losses are a slide over several moves, not one blunder: there
were 17 blunders in the 100 games, 13 of them in the middle game. The
engine searches least deep there, a median of 6 plies, against 7 in
the opening and 8 in the endgame.

The engine saw none of its 17 blunders: after each, its own score was
1.5 pawns or more above Stockfish's. Stockfish's reply was a capture
in 5. The others were quiet moves, most of them an attack on the
engine's king: g4-g5 against the knight that guarded the castled king,
with the queen on h6 (game 96, where the engine thought itself 6.4
pawns ahead); Ng5xf7 (game 72); Qe4 against the king in the centre
after ...Qxc3 (game 50). The evaluation has no term for king safety,
and the attacks are deeper than the search.

The endgame is not a weakness against this opponent. 76 games reached
one: of those that began winning for the engine (expected score 0.75
or more) it scored 97% (36 games), of the balanced ones 58% (12), of
the losing ones 7% (28). Its endgame moves lost as much as
Stockfish's.

The book is not skewed, but short: the engine left it after a median
of 2 moves, and 13 games had no book move. Where it left the book,
Stockfish's score was a median of +0.14 for the engine and never below
-0.45 (as black, in the Sicilian, King's Indian, Slav, and Catalan).
After move 12 the engine's expected score was a median of 0.51.

## 2026-11-11: A bonus for passed pawns (#3)

A pawn with no pawn of the other side ahead of it on its own file or
the files beside it, and none of its own ahead of it on its file, got
a bonus by its rank, in the middle game and the end game: Stockfish's
classical PassedRank, scaled to PeSTO's pawn (82 and 94), 6, 11, 10,
40, 109, and 180 in the middle game and 13, 15, 19, 33, 80, and 117 in
the end game, from the second rank to the seventh. The bonus was not
kept: PeSTO's tables stay as they are.

The code: make and undo kept a Zobrist key of the pawns alone, and
the files of each side's pawns on each rank, as bits; the bonus was
kept in a table of 256 entries by that key, of 8 bytes each. A table
of 1024 entries did not fit the windowed front end's linear memory of
196608 bytes. The bonus agreed with its definition, square by square,
on 188331 positions from the search suite and random moves after them.

Its cost, by `make profile` (the 24 Bratko-Kopec positions at 3000
nodes): 169.8M steps against 161.0M, 5.5% more a node. evaluate took
85 steps a call against 28, make_move 280 against 242, undo_move 202
against 168. The table missed 16% of the calls, and 12% to 17% at
93000 nodes: captures and pushes in the search make new pawn
structures all the time. A miss first cost about 1400 steps, with the
pawns found in the piece lists; with the pawns kept by rank in make
and undo, about 200.

cutechess-cli played build/host/chess_fast with the bonus against
itself without, 2000 games a pairing at 93000 nodes a move, from the
openings of 8moves_v3.pgn, each with both colors, with cutechess-cli's
adjudication of make rate (games/*-vs-base-20261111-*.pgn):

| Bonus                  | Score          | Elo           |
|------------------------|----------------|---------------|
| 150%                   | 608-954-438    | -60.7 ± 13.6  |
| 100%                   | 683-829-488    | -25.4 ± 13.3  |
| 50%                    | 762-720-518    | +7.3 ± 13.1   |
| 25%                    | 667-717-616    | -8.7 ± 12.7   |
| End game only, 100%    | 731-739-530    | -1.4 ± 13.0   |
| End game only, 50%     | 739-711-550    | +4.9 ± 13.0   |

A small bonus gains nothing that 2000 games show, and a large one
loses. PeSTO's pawn tables were tuned on game results, so they already
pay what a pawn on a rank is worth on average, and a passed pawn is
mostly an advanced one; the bonus counts it twice. The matches give
both sides the same nodes, so the 5.5% more steps of the board would
cost about 5 Elo more.

## 2026-11-10: Pondering at the board's speed (#17)

The host's engine was held to the board's speed for this: a build of
build/host/chess_fast (with the PeSTO tables) whose platform_pollc,
which the search calls every 1024 nodes, sleeps until 1024 nodes at
18600 a second have passed. It searched 94208 nodes in 5 seconds,
against about 93000 on the board. The build was not committed. Every
game was at Blitz 3+2, from the openings of 8moves_v3.pgn, each with
both colors, under cutechess-cli; no game was lost on time.

Pondering against no pondering, 400 games: 169 wins, 111 losses, and
120 draws, +50.7 ± 28.7 Elo, as on the host at 10+0.1 (+59.6).

Each against Stockfish 1800 and 2200 (UCI_Elo, at 3+2 too), 100 games
a pairing:

| Engine    | SF 1800 | SF 2200 | Elo        |
|-----------|--------:|--------:|-----------:|
| Ponder    | 54%     | 44%     | 1988 ± 56  |
| No ponder | 66%     | 44%     | 2062 ± 55  |

Ordo, with the two Stockfish anchored. The difference, -75, is within
its error, about ±78: no gain from pondering showed against Stockfish.

The rate of hits explains most of it. In 6 games at 20+0.2 each, the
engine's expected reply was played 145 times of 180 against itself,
and 95 times of 298 against Stockfish 1800. So self-play overstates
pondering, and against Stockfish it is likely worth 15 to 20 Elo, too
little for 400 games to show. Against a player, its worth depends on
how often the engine guesses the reply.

## 2026-11-10: The PeSTO tables

The evaluation's material and piece-square tables were those of
Michniewski's "Simplified Evaluation Function", set by hand, with one
table for both phases but for the king, and a bonus by rank for
end-game pawns. PeSTO's (Ronald Friederich, from Rofchade) were
tuned on game results, for the same evaluation: material and tables,
in the middle game and the end game, blended by the same phase. They
were taken unchanged from chessprogramming.org.

cutechess-cli played build/host/chess_fast with PeSTO's tables against
itself with the old ones, 2000 games at 93000 nodes a move (5 seconds
on the board), from the openings of 8moves_v3.pgn, each with both
colors, 10 games at a time on 20 cores. PeSTO's scored 1236 wins, 460
losses, and 304 draws: +142.3 ± 15.0 Elo.

The search suite at 10000 nodes solved 272 of 548, against 247; most
of the gain is in sbd, the positional suite, 92 of 134 against 68.
The tables are int16_t now, as some entries are over 127: the text
front end is 22 words larger, the windowed one 7 words smaller.

The strengths, with the same table of noise and share, were rated
again as on 2026-11-10: `make rate` with `STRENGTHS="1 2 3 4 5"`,
139500 nodes a move, against Stockfish 1320, 1600, and 2000, Blunders
0.1.0, and Belofte 2.1.9, at 60+0.6, 100 games a pairing (2500 games),
10 at a time. Blunders crashed in 6 games, which count as losses for
it. The scores of the strengths:

| Strength | Belofte | Blunders | SF 1320 | SF 1600 | SF 2000 |
|---------:|--------:|---------:|--------:|--------:|--------:|
| 5        | 98%     | 93%      | 92%     | 79%     | 61%     |
| 4        | 89%     | 76%      | 81%     | 71%     | 50%     |
| 3        | 70%     | 53%      | 84%     | 46%     | 26%     |
| 2        | 23%     | 12%      | 44%     | 13%     | 8%      |
| 1        | 6%      | 3%       | 38%     | 10%     | 5%      |

Rated with Stockfish's anchors alone, as before:

| Strength | Elo  | Error | Step | Old tables | Gain |
|---------:|-----:|------:|-----:|-----------:|-----:|
| 5        | 2005 | 48    |      | 1852       | +152 |
| 4        | 1840 | 42    | 165  | 1729       | +111 |
| 3        | 1651 | 38    | 189  | 1576       | +75  |
| 2        | 1300 | 42    | 352  | 1280       | +20  |
| 1        | 1182 | 49    | 118  | 1136       | +46  |

Full strength gained about as much against Stockfish as against the
old tables. The gain shrinks with the strength, as the noise covers
more of the evaluation: 823 Elo from 5 to 1, against 717. Strength 5
now scores 61% against Stockfish 2000, the highest anchor, so its
rating is the least sure. The step from 3 to 2 is still the widest.

## 2026-11-10: Pondering in UCI (#17)

cutechess-cli played build/host/chess_fast with `ponder` against itself
without, 400 games at 10+0.1 from the openings of 8moves_v3.pgn, each
with both colors, 8 games at a time on 20 cores, so that each engine
had a core of its own. Pondering scored 168 wins, 100 losses, and 132
draws: +59.6 ± 28.1 Elo. No game was lost on time.

## 2026-11-10: The strengths against Stockfish (#19)

`make rate` with `STRENGTHS="1 2 3 4 5"` plays each strength at
139500 nodes a move, Blitz 3+2's first move on the board, against
Stockfish at UCI_Elo, at 60+0.6, 100 games a pairing.

With the table of 2026-11-09, against Stockfish 1400, 1600, 1800, and
2000 (2000 games), the strengths were 1814, 1783, 1692, 1646, and
1637 (±40): 177 Elo from 5 to 1, about a third of the 537 of the round
robin. Strengths 2 and 1 were about equal.

Strength 1 (1/3.8 of the nodes) with more noise, against Stockfish
1320 and 1600, 120 games each:

| Noise | Elo        |
|------:|-----------:|
| 150   | 1478 ±66   |
| 250   | 1436 ±65   |
| 400   | 1331 ±72   |
| 600   | 1024 ±116  |

The new table, ±90, ±160, ±360, and ±500 for strengths 4 to 1, aimed
at 150 Elo a step. Its run, 2500 games, against Stockfish 1320, 1600,
and 2000, and two engines of the CCRL 40/4 list below Stockfish's
lowest UCI_Elo, Blunders 0.1.0 (1266) and Belofte 2.1.9 (1153), at
60+0.6 too. The scores of the strengths:

| Strength | Belofte | Blunders | SF 1320 | SF 1600 | SF 2000 |
|---------:|--------:|---------:|--------:|--------:|--------:|
| 5        | 92%     | 80%      | 91%     | 69%     | 42%     |
| 4        | 88%     | 65%      | 78%     | 60%     | 32%     |
| 3        | 67%     | 38%      | 73%     | 44%     | 23%     |
| 2        | 15%     | 10%      | 49%     | 16%     | 8%      |
| 1        | 8%      | 5%       | 30%     | 7%      | 3%      |

The two sets of anchors disagree. With Stockfish's alone, Blunders
rates 1637 and Belofte 1479 (±44), about 350 above their CCRL ratings:
they play on their clocks, on a host much faster than CCRL's, while
the engine plays a fixed number of nodes, and Stockfish's UCI_Elo is
fitted at 60+0.6. So the ratings are those with Stockfish's anchors:

| Strength | Elo  | Error | Step |
|---------:|-----:|------:|-----:|
| 5        | 1852 | 41    |      |
| 4        | 1729 | 38    | 124  |
| 3        | 1576 | 38    | 153  |
| 2        | 1280 | 42    | 296  |
| 1        | 1136 | 53    | 144  |

717 Elo from 5 to 1. The step from 3 to 2 is twice the others; the
table was kept.

## 2026-11-09: The strengths below full (#19)

A strength below full adds noise to the evaluation, and searches a
share of the time or the nodes. The aim: about 500 Elo from strength 5
to strength 1, in even steps. Every game was on the host
(build/host/chess_fast), with cutechess-cli, at 140000 nodes a move for
full strength: about what Blitz 3+2 gives the engine on the board, 7.5
seconds at about 18600 nodes a second. The openings were those of
8moves_v3.pgn, each with both colors, and Ordo rated the players.

First, a fixed node cap and noise, each alone, against full strength,
60 games each (about ±90 Elo):

| Noise | Node cap | Elo |
|------:|---------:|----:|
| 20    |          | +6   |
| 40    |          | -18  |
| 80    |          | -209 |
| 150   |          | -185 |
|       | 60000    | -142 |
|       | 30000    | -355 |
|       | 15000    | -488 |
|       | 7000     | -715 |
|       | 3000     | -838 |

The nodes do most of it, about 200 Elo for each halving. A fixed cap
would then be a larger handicap at a slower time control, as full
strength gets more nodes there: about 700000 a move at Rapid, and 3
million at Classical. So a strength divides the budget, time or
nodes, instead, which costs about the same at any time control.

Pairs of noise and share against full strength, 100 games each (about
±70 Elo), gave -117 for 40 and 1/2, -243 for 60 and 1/3, -350 for 80
and 1/3, and -500 for 100 and 1/5. In a round robin of all five,
those steps came out wider, 705 Elo from 5 to 1. The milder table, in
a round robin of 2600 games, 1040 for each strength:

| Strength | Noise | Share | Elo  |
|---------:|------:|------:|-----:|
| 5        | 0     | 1     | 0    |
| 4        | 25    | 1/1.5 | -141 |
| 3        | 45    | 1/2.2 | -270 |
| 2        | 60    | 1/3   | -406 |
| 1        | 75    | 1/3.8 | -537 |

These are Elo among the engine's own strengths; against other players,
such as Stockfish in `make rate`, the steps are likely smaller.

## 2026-11-09: What the bytes of CHESS.BIN are

CHESS.BIN, the windowed front end built for the MEGA65 (nice_cpu V1.6,
`-O 2`), is 471870 bytes. It is the text `.bin` format of the
toolchain: a line `AAAAAAAA DDDDDDDD` of 18 bytes for each word that
is not 0. So the file is 26215 words, about 105 KB as 32-bit words.
The words that are 0, such as the 43988 free words of the linear
memory, are not in the file.

Each line was counted against the symbol before its address, from
`build/mega65/chess_screen.sym`. A static function is counted with the
exported function before it, which is in the same file.

| Part | Words | KB of the file | Share |
|---|---|---|---|
| Engine code | 13944 | 245 | 53% |
| - search.c | 4962 | 87 | 19% |
| - fen.c (FEN, and moves as text) | 2859 | 50 | 11% |
| - makemove.c | 1757 | 31 | 7% |
| - board.c | 1690 | 30 | 6% |
| - movegen.c | 1244 | 22 | 5% |
| - book.c | 586 | 10 | 2% |
| - tt.c, eval.c, game.c | 846 | 15 | 3% |
| Front end code (screen.c) | 7936 | 140 | 30% |
| Data segments | 3116 | 55 | 12% |
| - the glyphs of the pieces (pieces.h) | 1728 | 30 | 7% |
| - the table of the book (535 entries) | 1070 | 19 | 4% |
| - the tables of eval.c, strings, other constants | 318 | 6 | 1% |
| Runtime, libc, and nice.c | about 1240 | about 22 | 5% |

The code is 83% of the file. The translator makes several NICE
instructions of each wasm instruction: `main` of screen.c is 2528
words, and `draw_all` 2794. perft.c is not in the file, as the
windowed front end does not call it. CHESST.BIN, the text front end,
is 453312 bytes, with the same engine.

The size of the file does not limit the board; the image in words
does. `make size` gives 72251 words for this build, against the budget
of 94176. Only a binary format, in the monitor's loader, would make
the file much smaller.

## 2026-11-09: A rating of each level

`make rate`, now of each of the 5 levels (`LEVELS`), with its defaults
and `CONCURRENCY=8`: `build/host/chess_fast` at 1/9, 1/3, 1, 3, and 9
times 93000 nodes a move, the levels' shares of the board's 5 seconds,
against Stockfish 16 at UCI_Elo 1600, 1800, 2000, and 2200, at 60+0.6.
100 games for each level against each Stockfish, from 8moves_v3.pgn,
each opening with both colors: 2000 games, 400 a level, in one
gauntlet with the levels as its seeds. cutechess-cli 1.5.1, Ordo
1.2.6. It took 6 hours 14 minutes, from 2026-11-08 19:40.

| Level | Nodes a move | Depth | sf1600 | sf1800 | sf2000 | sf2200 | All | Ordo |
|---|---|---|---|---|---|---|---|---|
| 1 | 10333 | 4 | 36% | 25% | 18% | 12% | 23% | 1607 ± 44 |
| 2 | 31000 | 5 | 54% | 42% | 34% | 20% | 37% | 1769 ± 39 |
| 3 | 93000 | 6 | 66% | 44% | 44% | 25% | 45% | 1847 ± 40 |
| 4 | 279000 | 7 | 76% | 64% | 54% | 42% | 59% | 1980 ± 39 |
| 5 | 837000 | 8 | 82% | 73% | 60% | 46% | 66% | 2054 ± 40 |

Ordo rated the levels in one pool, with each Stockfish anchored at
its UCI_Elo, on the CCRL 40/4 scale. The depth is the median over the
moves of the games, from the comments of the PGN. 77 games, 3.9%,
were draws. There were no losses on time and no illegal moves. On the
host a move took 3 ms at level 1 and 200 ms at level 5.

Level 3 is 1847 ± 40, against 1817 ± 30 on 2026-11-04 at 83000 nodes,
before null move, history and LMR, PVS, and the table of 16384
entries: within the errors of both.

Each level has 3 times the nodes of the one below, and the steps
between them are 162, 78, 134, and 74 Elo: 112 on average, but more
uneven than the ± 40 of each explains. The Stockfish levels are not
200 apart against this engine: without anchors (cutechess-cli's own
table, with the pool at 0), sf1600, sf1800, sf2000, and sf2200 are at
−89, 3, 55, and 155, so 200 of UCI_Elo is about 80 Elo against these
levels, and the levels span 321 Elo there (−210 to 111), against 447
anchored. The anchoring puts each level on the UCI_Elo scale, as the
rating of 2026-11-04 was, but the distance between two levels is less
certain than their errors say. The levels are about 1600, 1770, 1850,
1980, and 2050, each within 50 to 100.

## 2026-11-04: The NICE builds without bounds checks

With `--no-bounds-checks` (nicewasm, through nicebuild.py), an access
to the linear memory has no compare and branch against its end; an
access out of bounds then reads or writes whatever NICE memory the
address reaches, where it trapped with code 2. `--trust-alignment`,
which would also drop the test of the alignment, is not in nice_cpu
V1.2. `--no-trap-report` was left out: it saves about 280 words and
no steps, and a trap of another kind still reports itself.

Steps in niceemu V1.2, the text front end at `-O 2`, against the
build before (piece lists). The nodes are the same:

| Run | Bounds checks | `--no-bounds-checks` |
|---|---|---|
| 24 Bratko-Kopec positions, `go nodes 3000` | 168.65M | 162.25M (−3.8%) |
| 24 Bratko-Kopec positions, `go depth 5` | 1985.0M | 1910.1M (−3.8%) |
| `go depth 6` from the opening | 30.02M | 28.66M (−4.5%) |
| Kiwipete `go depth 5` | 262.49M | 252.77M (−3.7%) |
| Kiwipete `perft 3` | 76.20M | 70.06M (−8.1%) |

The MEGA65 builds need 73520 and 72181 words, 3873 and 3829 fewer. As
a check that the engine makes no access out of bounds, the host build
with `-fsanitize=address,undefined` and `-DCHECK_STATE` ran the text,
search, and book tests, the perft suite to depth 4, the search suite
at 10000 nodes, and the 24 positions at depth 5, with no report.

With the three changes of today (`for_side`, the piece lists, and
this), the 24 positions at 3000 nodes take 16.0% fewer steps than
after the history table and LMR (193.16M to 162.25M, from about 2680
to 2250 steps a node), so the board searches about 19% more nodes
in the same time.

In `tests/screen.keys` level 1 now plays d2d4, which it finds within
depth 6 in its time, where it played e2e4 at depth 6.
`tests/screen_game.keys` is a new game, recorded again by
`tools/screen_game.py`; the engine at level 1 wins it.

`make board-match` on the MEGA65 R6 (2026-11-05, over the serial port,
`PORT=/dev/ttyUSB3`), the board at its 5 seconds a move against the
host build at 5000 nodes a move, from e2e4 e7e5: the board won both
games by checkmate, with black and with white. Two games against so
weak an opponent show that the build plays on the board at its clock,
not what the speed gives; `match.py` takes one board engine, so the
builds before and after cannot play each other on one board.

## 2026-11-04: Piece lists

`gen_moves` costs about 2870 steps a call, of which the scan of the 78
squares from a1 to h8 for the side's pieces is about 750. Counted on
the host, of its calls 72% (`go depth 6` from the opening) and 89%
(Kiwipete, `go depth 5`) are those of the quiescence search, for the
captures. A capture cuts 24% and 99.7% of the nodes that are cut; a
killer cuts most of the rest (72% from the opening). So generating
the captures and the quiet moves of a node in two stages would save
little: the quiescence search already generates only captures, and
it walks the same squares and rays as a full generation. A list of
the squares of each side's pieces saves the scan in every call.

`pos.pieces[2][16]` holds the squares, `pos.count` the places in use,
and `pos.index[120]` the place of the piece on each square. A first
version moved the last piece of a list into the place of a captured
one, which undo put back from a place saved in the history: 7
accesses to the lists in each of make and undo for a capture, and the
perft took 6% more steps than before. Each access to an array by a
computed index takes 6 to 8 instructions in the translated code (the
address, the shift to a word index, the bounds check). Now a captured
piece keeps its place, with square 0, which holds `IV`, so that
`gen_moves` passes over it in the `default` of its switch, with no
test of its own; a capture takes 3 accesses, and the count does not
change in a search. Each move also updates the place of the piece that
moves, in make and in undo.

Steps in niceemu V1.2, the text front end at `-O 2`, against the
build before (`for_side`). The 24 Bratko-Kopec positions at 3000
nodes each search the same number of nodes in both, which makes it
the measure of the steps a node:

| Run | Before | Piece lists |
|---|---|---|
| 24 Bratko-Kopec positions, `go nodes 3000` | 193.16M | 168.65M (−12.7%) |
| 24 Bratko-Kopec positions, `go depth 5` | 2149.1M | 1985.0M (−7.6%) |
| `go depth 6` from the opening | 53.76M, 13378 nodes | 30.02M, 8907 nodes |
| Kiwipete `go depth 5` | 297.67M, 128147 nodes | 262.49M, 123094 nodes |
| Kiwipete `perft 3` | 72.87M | 76.20M (+4.6%) |

Perft makes every move that it generates, so it pays the updates of
make and undo more often than the search does. The moves are generated
in the order of the lists, not of the squares, so the search visits
other nodes: the search suite at 10000 nodes solves 247 of 548, from
249 (sbd 68, from 70). In `tests/search.input` the mate in 2 of
`2rr3k/...` is found at depth 5, where it was found at depth 3: its
first move, the quiet g3g6, now comes late at depth 3 and is reduced
by LMR. The MEGA65 builds need 752 and 795 words more. A FEN with more
than 16 pieces of a side is now invalid.

## 2026-11-04: Where the steps go, and the multiplications by the side

A trace (`niceemu -t`) of the text front end at `-O 2`, with the steps
counted by function through the `.sym` file, after the history table
and LMR (01eec53):

| Function | `go depth 6` from the opening, 55.2M steps | Kiwipete `go depth 5`, 304.4M steps |
|---|---|---|
| `gen_moves` | 59.1% | 41.6% |
| `is_attacked` | 9.7% | 14.3% |
| `make_move` and `undo_move` | 8.2% | 18.4% |
| `score_moves` | 8.7% | 6.6% |
| `search` and `quiescence` | 10.1% | 14.2% |
| `W.cload4` and `W.load4` (the runtime's loads) | 2.2% | 2.7% |
| everything else | 2.0% | 2.2% |

The evaluation is now 0.5% to 1.1%; in Phase 1 the move generation
of its mobility took most of the steps. The ray loop of `gen_moves`
takes about 45 instructions a square: the bounds checks and the shifts
of wasm's memory model, locals kept on the stack, a boolean made and
tested again, and the products `target*s`, which the translator makes
on the math unit, as it does any product by a variable, and by -6 and
-10.

`for_side(p, side)` (internal.h) gives `p*side` by an XOR and a
subtraction, and takes the place of those products in `gen_moves`,
`has_pieces`, `is_attacked` (`e*WK`), and the square of an en passant
capture in `make_move` and `undo_move`. A product on the math unit
takes 3 instructions, two stores and a load, so each saves one:

| Run | Before | `for_side` |
|---|---|---|
| `go depth 6` from the opening | 55.22M | 53.76M (−2.6%) |
| Kiwipete `go depth 5` | 304.40M | 297.67M (−2.2%) |
| Kiwipete `perft 3` | 73.30M | 72.87M (−0.6%) |

The nodes and the moves are the same. In `psqt_delta`, it stopped
clang from inlining the function into `make_move` and `undo_move`, and
perft took 7% more steps, so that product stays. The MEGA65 builds
need 6 words more. In `tests/screen.keys` level 1 plays e2e4 at depth
6 again, which it now reaches within its time.

## 2026-11-04: A history table, and late move reductions

The quiet moves after the killers are tried by their history, where
they were in the order generated: a table by piece and target square,
to which a quiet move that cuts a node adds depth * depth. All are
halved when one reaches 65536, and cleared at each search, as the
killers are. A late move reduction searches a quiet move one ply
shallower (`LMR_R`) when it comes after the first three moves of a
node (`LMR_MIN_MOVES`), at depth 3 or more (`LMR_MIN_DEPTH`), out of
check, is not a killer, and does not give check. If it beats alpha,
it is searched again at the full depth.

Steps in niceemu V1.2, the text front end at `-O 2`:

| Run | Null move | History and LMR |
|---|---|---|
| 24 Bratko-Kopec positions, `go depth 4` | 1091.6M | 954.9M (−13%) |
| 24 Bratko-Kopec positions, `go depth 5` | 3518.2M | 2207.3M (−37%) |
| `go` from the opening, to depth 7 | 286M, 91073 nodes | 174M, 44334 nodes |

The steps a node are 2.6% more, 2759 against 2690 on the Bratko-Kopec
positions at depth 4: the order by the history, and the test for a
check of each late move. The 300 WAC positions on the host, in nodes:

| Run | Null move | History | History and LMR |
|---|---|---|---|
| `go depth 5` | 10.61M | 10.13M (−4.5%) | 7.12M (−33%) |
| `go depth 6` | 28.90M | 27.08M (−6.3%) | 17.68M (−39%) |

With LMR, the move is the same in 276 and 281 of them. The search
suite solves, at 93000 nodes a position, 317, 319, and 320 of 548
(WAC 229, 228, and 236; sbd 70, 71, and 62), and at 10000 nodes 249,
against 242. The MEGA65 builds need 76641 and 75215 words, 631 and
648 more, all of it code: the table is in the linear memory, which is
there already. Clearing the table with nested loops cost 1500 words
more, as they were unrolled; one loop over it, which also halves it,
does not.

Games of the host builds against the build before, both at 93000
nodes a move, from 8moves_v3.pgn, each opening with both colors,
cutechess-cli 1.5.1:

| Build | Games | Wins, losses, draws | Score | Elo |
|---|---|---|---|---|
| History | 2000 | 778, 630, 592 | 53.7% | +26 ± 13 |
| History and LMR | 2000 | 882, 590, 528 | 57.3% | +51 ± 13 |

The game of `tests/screen_game.keys`, recorded again with
`tools/screen_game.py`'s defaults, is again won by the engine at level
1, against the host build at 2000 nodes a move. In `tests/screen.keys`
level 1 now plays b1c3 at depth 5, where it played e2e4 at depth 6:
there, it does not reach depth 6 within the time of level 1.

## 2026-11-04: Null-move pruning

Before the moves of a node, the side to move passes, and the other side
searches the position with a null window around beta, two plies
shallower than the moves would be (`NULL_R`). If that is still at
least beta, the node is cut. It is not tried in check, right after a
null move, at depth 1, with a full window (the principal variation),
when the evaluation is below beta, or when the side to move has only
its king and pawns, where zugzwang is common. A cut by a mate score
returns beta, as a mate after a pass is not a proven one.

Steps in niceemu V1.2, the text front end at `-O 2`:

| Run | PVS | Null move |
|---|---|---|
| 24 Bratko-Kopec positions, `go depth 4` | 1457.4M | 1091.6M (−25%) |
| 24 Bratko-Kopec positions, `go depth 5` | 5914.4M | 3518.2M (−41%) |
| `go` from the opening, to depth 6 | 211M, 65942 nodes | 48M, 13233 nodes |

From the opening, the default time of a move (300M steps) now reaches
depth 7. The steps a node stay the same, 2682 and 2690 on the
Bratko-Kopec positions at depth 4. The 300 WAC positions on the host
take 61% fewer nodes at `go depth 5` (26.95M to 10.61M) and 77% fewer
at `go depth 6` (126.1M to 28.9M), with the same move in 282 of them
at either depth. At 93000 nodes a position the search suite solves 317
of 548, against 308 (WAC 229 against 223), but the zugzwang positions
1 of 5, against 2. At 10000 nodes it solves 242, against 244. The
MEGA65 builds need 76010 and 74567 words, 442 and 455 more.

Games of the host build against the build before, both at 93000 nodes
a move, from 8moves_v3.pgn, each opening with both colors,
cutechess-cli 1.5.1:

| Games | Null move wins, losses, draws | Score | Elo |
|---|---|---|---|
| 2000 | 963, 560, 477 | 60.1% | +71 ± 14 (LOS 100%) |

The game of `tests/screen_game.keys`, recorded again with
`tools/screen_game.py`'s defaults, is now won by the engine at level 1,
against the host build at 2000 nodes a move.

## 2026-11-04: Principal variation search

Issue #4. Each node searches its first move with the full window, and
the others with a null window, again with the full window when one
turns out better; the root does the same. Steps in niceemu V1.2, the
text front end at `-O 2`:

| Run | Alpha-beta | PVS |
|---|---|---|
| 24 Bratko-Kopec positions, `go depth 4` | 1872.5M | 1457.4M (−22%) |
| `go` from the opening, to depth 6 | 264M, 77961 nodes | 212M, 65942 nodes (−20%) |
| `tests/search.input` | 192.7M | 187.2M (−3%) |

The steps a node stay the same, 2668 and 2682 on the Bratko-Kopec
positions. The 300 WAC positions at `go depth 5`, on the host, take
19.8% fewer nodes (33.59M to 26.95M), with fewer in 263 of them. In
all 324 positions the move and the score are the same. The fixed
searches of `tests/search.input` are shallow, so there the
re-searches cost about what the null windows save. At 10000 nodes a
position, the search suite solves 244 of 548, against 237. The MEGA65
builds need 75239 and 74112 words, 65 and 67 more.

Games of the host build against the build before, both at 93000
nodes a move (the board's 5 seconds), from 8moves_v3.pgn, each opening
with both colors, cutechess-cli 1.5.1:

| Games | PVS wins, losses, draws | Score | Elo |
|---|---|---|---|
| 400 | 165, 150, 85 | 51.9% | +13 ± 30 |
| 2000 | 806, 713, 481 | 52.3% | +16 ± 13 (LOS 99.1%) |

At equal nodes the gain is from the depth that the nodes saved buy.
The game of `tests/screen_game.keys`, recorded again with
`tools/screen_game.py`'s defaults, is now won by white, the host build
at 2000 nodes a move, where the engine at level 1 won before: one game,
against the matches above.

## 2026-11-04: A transposition table of 16384 entries, and the board's nodes a move

Issue #6. Steps in niceemu V1.2, the text front end at `-O 2`, by
`TT_BITS`: the 24 Bratko-Kopec positions, each from a cleared table,
at the default time of a move, 300M steps. The time to a depth is
summed over the positions that reach it with every size.

| `TT_BITS` | Entries | To depth 4 (23 positions) | To depth 5 (9) | Mean depth |
|---|---|---|---|---|
| 11 | 2048 | 100% | 100% | 4.46 |
| 12 | 4096 | 96.8% | 85.8% | 4.54 |
| 13 | 8192 | 92.8% | 76.1% | 4.67 |
| 14 | 16384 | 91.0% | 74.7% | 4.67 |
| 15 | 32768 | 89.7% | 71.8% | 4.71 |

A game of the engine against itself, 30 moves at the default time,
was also played with each size, but the games part at the second or
third move, so their figures do not compare.

15 (256 KB) does not fit the 92K words with the code. 14 (128 KB) needs
three pages of linear memory: the MEGA65 builds then need 75174 and
74045 words, with 19002 and 20131 to spare. The board's loader clears
the memory before it writes the program, and `tt_clear` clears the
table on each new position, so the larger table, all zeros, adds
nothing to the `.bin` file.

With `-O 2` and this table, a move from the opening at the default
time completes depth 6 (77961 nodes, 264M steps), where it completed
depth 5 before. The fixed searches of `tests/search.input` find the
same moves and scores with up to 27% fewer nodes. At 10000 nodes a
position, the search suite solves 237 of 548, against 239.

The nodes of 5 seconds, measured on the board this time: every 11th
position of mchess2's search suite, 50, each with `go movetime 5000`
on the MEGA65 R6 (NiceMonMEGA65 V1.2.1, over Ethernet). From the last
info line of each, where the search had run more than 370 ms (48):

| | Nodes a second |
|---|---|
| min | 11729 |
| 25% | 17329 |
| median | 18559 |
| 75% | 20947 |
| max | 24323 |

So 5 seconds a move is about 93000 nodes, against 83000 before
(`make rate`'s `NODES`). The same positions in niceemu, with `go
movetime 270000`, take 2723 steps a node at the median (3245 before)
and end at the same depth in 49 of 50. Paired by position, the board
runs 51.9M steps a second of the `-O 2` program (50.5M to 53.2M for the
middle half), a little under the 54M of the `-O s` program.

## 2026-11-04: -O 2

Issue #7. Steps in niceemu V1.2, the text front end, with the
transposition table of 2048 entries:

| Run | `-O s` | `-O 2` |
|---|---|---|
| `tests/search.input` | 232.3M | 197.1M (−15%) |
| `go 5` from the opening | 45.7M | 38.2M (−16%) |
| Kiwipete `perft 3` | 91.3M | 73.2M (−20%) |
| Code, text front end, words | 20154 | 25805 |
| Code, windowed front end, words | 16477 | 24495 |

The code grows by 5651 and 8018 words, more than the 2900 measured
before Phase 2. The MEGA65 builds then need 42406 and 41239 words,
with 51770 and 52937 to spare.

## 2026-11-04: A rating at the board's speed

`make rate` with its defaults and `CONCURRENCY=8`: `build/host/chess_fast`
at 83000 nodes a move, the board's 5 seconds, against Stockfish 16 at
UCI_Elo 1700, 1900, and 2100, at 60+0.6. 200 games each, from
8moves_v3.pgn (`make book`), each opening with both colors.
cutechess-cli 1.5.1, Ordo 1.2.6. It took 107 minutes.

| Opponent | Score |
|---|---|
| sf1700 | 53% |
| sf1900 | 37% |
| sf2100 | 35% |
| All, 600 games | 42% |

Ordo, with each Stockfish anchored at its UCI_Elo: 1817 ± 30, on the
CCRL 40/4 scale. 3% of the games were draws. There were no losses on
time and no illegal moves.

The ± 30 is only the error of the number of games. The engine scored
nearly the same against 1900 and 2100, so Stockfish's UCI_Elo levels
are not 200 apart against this engine; the rating is about 1800 within
50 to 100.

On the board, 4 games of `tools/board_uci.py` against Stockfish at
UCI_Elo 1800, at 40/200 for the board, gave 3 of 4: too few to
measure, and not against the rating.

## 2026-11-03: The board's nodes a move, and a first rating

To rate the engine as it plays on the MEGA65, the host build plays at
the board's number of nodes a move.

The nodes: 48 positions of mchess2's search suite, every 11th, each
with `go movetime 270000` in niceemu V1.2 (270 million
steps, 5 seconds on the board). From the last info line of each, where
the search had run more than 20 million steps, a node takes:

| | Steps a node |
|---|---|
| min | 2714 |
| 25% | 2911 |
| median | 3245 |
| 75% | 3498 |
| max | 5591 |

So the board searches about 16600 nodes a second, and 5 seconds a move
is about 83000 nodes. The opening is slower, 2700 steps a node at depth
5 and 4000 at depth 6 (the entry of 2026-11-02), which gives 13000
nodes a second there.

The same moves: 8 of these positions with `go nodes 83000` gave the
same info lines and the same best move in niceemu and on the host, both
with `build/host/chess_text` and with `build/host/chess_fast` (without
asserts and `CHECK_STATE`). The host takes about 25 ms for it.

A first rating, before cutechess-cli was at hand: `tools/match.py`,
`build/host/chess_fast` at `go nodes 83000` against Stockfish 16
(Ubuntu's package) with `UCI_LimitStrength` and one thread, at 40 moves
in 40 seconds, 20 games each from match.py's 10 openings:

| Stockfish UCI_Elo | nice_chess's score |
|---|---|
| 1320 | 19 of 20 |
| 1600 | 15 of 20 |
| 1900 | 8.5 of 20 |

The rating that fits all three best is 1824, with 1714 to 1939 at 95%
(likelihood ratio). Stockfish's UCI_Elo is fitted at 60+0.6 to CCRL
40/4, and here it had less time, and the openings were few, so this is
a range to aim the real gauntlet at, not a rating. All but one game
ended by checkmate. `make rate` plays at 1700, 1900, and 2100 by
default because of this.

## 2026-11-02: The board's speed on the engine

Phase 4's first runs on the MEGA65 R6 (NiceMonMEGA65 V1.2.1,
100 MHz, the pipelined core), with the text front end under the
monitor, against the same searches in niceemu V1.2. The `time` of the
info lines is real milliseconds on the board, and steps in niceemu:

| Search, from the opening | Nodes | niceemu, steps | MEGA65 | Steps a second |
|---|---|---|---|---|
| `go depth 5` | 16782 | 45.5M | 0.84 s | 54M |
| `go depth 6` | 99353 | 399.5M | 7.48 s | 53M |
| `go depth 7` | 792753 | — | 46.0 s | — |

So the engine runs about 54 million steps a second, 1.85 cycles per
instruction, where nice_cpu's benchmark gives 1.43 and the plan
assumed 70 million. The engine's code is loads, compares, and branches
over the board, with few of the long runs of arithmetic that the
benchmark has, which is where the pipeline's stalls would come from;
this was not measured further. For the plan: a step budget from
niceemu divides by 54 million, not 70, to give seconds on the board,
and the default of 300 million steps a move is 5.6 seconds there.
`platform_move_time()` gives the board 5 seconds.

## 2026-11-02: Speed and size, and what the system could do for them

The question: could routines in the monitor's ROM, or new hardware
devices, make nice_chess faster or smaller, if they are of general value
and not specific to chess?

The short answer: not for nice_chess. The size gap closes inside the
program, and the time goes to the engine's own design and to wasm's
memory model, which no device reaches. Of the general ideas, a
translator option to trust alignment helps every C program, and a
byte-address window in the memory system is worth measuring
([nice_cpu#112](https://github.com/MJoergen/nice_cpu/issues/112)).

All figures are steps in niceemu V1.2, from the commit after Phase 1
(08c34ca), built as `make` builds it (`-O s -D NDEBUG`), unless stated.
Steps are not cycles on the pipelined core.

### Where the steps go

A trace (`niceemu -t`) counted per address, and mapped to functions with
the `.sym` file:

| Function | `go 3` from the opening, 52.8M steps | Kiwipete `perft 3`, 81.2M steps |
|---|---|---|
| `gen_pseudo` | 79% | 11% |
| `is_attacked` | 11% | 48% |
| `make_move` and `undo_move` | 2% | 29% |
| `add_pawn_moves` | 5% | 0.5% |
| everything else | 3% | 11% |

- The search spends its time generating moves, because the evaluation
  counts mobility by generating all the moves of both sides at every
  leaf (mchess.c's evaluation, unchanged in Phase 1).
- Perft spends its time in `is_attacked`, because a move's legality is
  tested by making it and asking whether the king is attacked.
- Both are short ray scans over the 10×12 board, a few squares each.

Counted by kind of instruction, through `nicedis.py`, the memory model
of wasm takes 18% of the steps of the search and 24% of perft: the
compare and the branch of the bounds check of each 4-byte access, and
the shifts between byte addresses and word indexes. With
`--no-bounds-checks`, a test of the alignment (`AND[M] R0, a, 3` and a
branch) takes the place of the bounds check, and the steps hardly change.

### What the translator's options give

| Build | Program end, words | `go 3` | Kiwipete `perft 3` |
|---|---|---|---|
| `-O s` (now) | 30672 | 52.8M | 81.2M |
| `-O s --no-bounds-checks` | 28712 | 52.1M | 81.6M |
| `-O s --no-bounds-checks --no-trap-report` | 28435 | 52.1M | 81.6M |
| `-O 2` | 33528 | 44.3M | 65.9M |
| `-O 2 --no-bounds-checks` | 31086 | 42.6M | 60.2M |

The program end includes the linear memory (16384 words); the budget of
28672 words also covers the NICE stack (188 words), so 30860 words are
needed now, 2188 too many.

### Routines in the monitor's ROM

The monitor's README rules them out: an entry is added "only when a
program cannot do without it", and a C program's strings are bytes
packed four to a word in linear memory, where the ROM's routines cannot
reach them, and libc must run in niceemu, which has no ROM. Both could be
worked around, with the memory's base passed beside each byte address
and an option for niceemu to load a ROM image. The ROM has room: the
monitor and the demo take about 7.3K of its 32K words.

It is not needed here. `printf` costs 3727 words, and a small print
routine in the program recovers nearly all of them, which alone closes
the gap; `--no-bounds-checks` with `--no-trap-report` saves another 2237.
A C library in ROM would also tie each program to a version of the
monitor. Worth revisiting only if NiceMonMEGA65#68 (more RAM for
programs) comes to nothing and several C programs hit the 28K limit.

### Hardware devices

A call to a memory-mapped device costs 4 to 6 instructions to write its
operands and read its result, so it pays only when one call replaces
much more work than that, as the math unit does for a division. A ray
of one to three squares does not. The candidates, by general value:

1. **A bit-manipulation unit**, in the math unit's style: population
   count, leading and trailing zeros, bit reverse, byte swap, bit
   deposit and extract. Of use to bit sets, allocators, software floats,
   and compression. It would help chess only with bitboards, which suit
   a 32-bit processor poorly, as a bitboard is 64 bits.
2. **A copy and fill engine** (`memcpy`, `memset`): for scrolling the
   monitor's screen, clearing the memory at the start of a program, and
   the strings of a BASIC. Next to nothing for chess.
3. **CRC32**: for loading from the SD card or over Ethernet. Chess hashes
   positions with Zobrist keys, a table and XOR, and has no buffer to
   check.
4. **A source of entropy**: the one thing that software cannot do for
   itself. Chess would use it only to vary its openings.

### The memory model, and a prototype

The overhead of the memory model is general: every C, Zig, and Rust
program on NICE pays it. Two ways to cut it:

- **Trust the alignment hint.** A prototype of `--trust-alignment` for
  nicewasm and nicebuild.py (branch `trust-alignment` of a local
  nice_cpu, in the worktree `../nice_cpu-trust-alignment`, from
  `dev-V1.3`, not committed): an access of 4 or 8 bytes whose hint says 4
  bytes or more is taken to be at a multiple of 4, with no test and no
  slow path. A misaligned one then reaches the word of its first byte,
  which wasm does not allow, so it is an option like
  `--no-bounds-checks`. With bounds checks it saves nothing, as #73 of
  nice_cpu says, since one compare covers the bounds and the alignment:
  the steps are the same.

  | Build | Program end, words | `go 3` | Kiwipete `perft 3` |
  |---|---|---|---|
  | `-O s --no-bounds-checks` | 28712 | 52.1M | 81.6M |
  | `-O s --no-bounds-checks --trust-alignment` | 26288 | 48.5M (−7%) | 72.1M (−12%) |
  | `-O 2 --no-bounds-checks` | 31086 | 42.6M | 60.2M |
  | `-O 2 --no-bounds-checks --trust-alignment` | 28209 | 40.4M (−5%) | 54.8M (−9%) |

  Both trusting builds pass `tests/text` and the perft suite to depth 3
  in niceemu, and the prototype passes nice_cpu's `make test` and
  `make typecheck` in `translator/`. The gain is less than the 10% first
  guessed for the search. With it, `-O s` fits the budget with 2200
  words to spare, before `printf` is replaced.

- **Take byte addresses in hardware.** What is left of the conversion
  is one `SHR` per access, 3.2% of the steps of the search and 7.5% of
  perft. An operand `@c[Rx>>2]` would fold it into the address, but the
  operand modes are all taken, so it would need the C bit of the ALU
  instructions that ignore it, or a bit of SR, of which none is free. A
  byte-addressed window in the memory system needs no change of the ISA,
  and a second window for single bytes would make a byte load one
  `MOVE` instead of four instructions. Filed as an idea:
  [nice_cpu#112](https://github.com/MJoergen/nice_cpu/issues/112).

### What it means for the plan

- Speed: Phase 2's piece-square evaluation removes most of the 79% in
  `gen_pseudo`, more than any of the above. A generator that knows
  checks and pins would do the same for `is_attacked` in perft.
- Size: replacing `printf` (Phase 4) closes the gap by itself.
  `--no-bounds-checks` and `--no-trap-report` are free in speed and give
  2237 words more; `--trust-alignment`, if nice_cpu takes it, another
  2400, and 7–12% of the steps.
- `-O 2` is 16–19% faster than `-O s` for 2900 words more, a trade to
  make once the size fits.
