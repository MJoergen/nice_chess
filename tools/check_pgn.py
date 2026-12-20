#!/usr/bin/env python3
"""check_pgn.py - checks PGN files that nice_chess wrote, by python-chess.

    tools/check_pgn.py FILE...

Each game must parse with no errors, its moves must be legal from its
first position (the FEN tag, if SetUp is 1), its Result tag must be
that of its moves, and its lines must be at most 79 characters. Prints
a line for each file, and exits 1 if one is wrong. Without python-chess,
it prints SKIP and exits 0, as nice_chess's tests need no chess library.
"""

from __future__ import annotations

import sys


def check(path: str, chess, pgn) -> list[str]:
    """The faults of one file."""
    faults = []
    with open(path, encoding="utf-8") as f:
        text = f.read()
    for n, line in enumerate(text.splitlines(), 1):
        if len(line) > 79:
            faults.append(f"line {n} has {len(line)} characters")
    games = 0
    with open(path, encoding="utf-8") as f:
        while (game := pgn.read_game(f)) is not None:
            games += 1
            for e in game.errors:
                faults.append(f"game {games}: {e}")
            board = game.board()
            moves = 0
            for move in game.mainline_moves():
                if not board.is_legal(move):
                    faults.append(f"game {games}: {move} is not legal")
                    break
                board.push(move)
                moves += 1
            result = game.headers.get("Result", "")
            if board.is_checkmate():
                want = "0-1" if board.turn == chess.WHITE else "1-0"
                if result != want:
                    faults.append(f"game {games}: Result {result}, the moves give {want}")
            elif board.is_stalemate() and result != "1/2-1/2":
                faults.append(f"game {games}: Result {result} after stalemate")
    if games == 0:
        faults.append("no game")
    print(f"pgn {path}: {games} games, {'ok' if not faults else 'WRONG'}")
    return faults


def main() -> int:
    try:
        import chess
        import chess.pgn
    except ImportError:
        print("SKIP check_pgn.py: no python-chess")
        return 0
    bad = False
    for path in sys.argv[1:]:
        for fault in check(path, chess, chess.pgn):
            print(f"  {fault}")
            bad = True
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
