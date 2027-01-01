#!/usr/bin/env python3
"""tablebase_test.py - tests the lookup of Lichess's tablebase (src/ui/tablebase.c).

Usage: tablebase_test.py host CHESS_TEXT
       tablebase_test.py rom [--live] CHESS_TEXT.bin CHESS_SCREEN.bin

host runs the text front end of the host against an HTTP server of its
own on the loopback (NICE_CHESS_HTTP, src/platform/host.c), which gives
the answers below: good ones, whole and a byte at a time, and those that
must end in a search: HTTP 429, a reply cut short, a move that is not
legal, and no server. It checks what go prints, and the requests: their
text, and that there is none for a position or a go that has no lookup.

rom runs the front ends for the MEGA65 in niceemu ($NICEEMU) under the
monitor's own ROM ($NICEROM, NiceMonMEGA65's build/rom_test.bin), whose
TLS client talks to a TLS 1.3 server here, on the frames of niceemu
(--eth-udp), through tools/lib/tcppeer.py and tlspeer.py of that
checkout ($NICEMON). The board gets its address and its DNS server by
DHCP, typed to BASIC before the program, or, as after a load over the
debug link, which forgets them, by the program's own request; and it
trusts the root of the test's certificates, on its card, in
NICE/ROOTS. It needs Python's cryptography, mkfs.fat, and mtools; what
is missing is named, and the test skipped.

With --live, the connections go to tablebase.lichess.ovh itself, through
a relay of their bytes, so the ROM checks Lichess's certificates by its
own roots. It makes two lookups, and is not a part of make test.

Prints PASS or FAIL and the name of each case, and exits with 1 if one
fails.
"""

from __future__ import annotations

import concurrent.futures
import os
import shutil
import socket
import struct
import subprocess
import sys
import tempfile
import threading

HOST = "tablebase.lichess.ovh"
KPK = "4k3/8/8/8/8/8/4P3/4K3 w - - 0 1"
KRK = "8/8/8/4k3/8/8/8/R3K3 b - - 0 1"
PROMOTE = "8/4P1k1/8/8/8/8/8/4K3 w - - 0 1"
EIGHT = "4k3/ppp5/8/8/8/8/PPP5/4K3 w - - 0 1"
CASTLE = "4k3/8/8/8/8/8/8/R3K3 w Q - 0 1"
KINGS = "4k3/8/8/8/8/8/8/4K3 w - - 0 1"

failed = 0


def check(name: str, ok: bool, detail: str = "") -> None:
    global failed
    print(f"{'PASS' if ok else 'FAIL'} {name}" + ("" if ok else f"\n{detail}"), flush=True)
    failed += not ok


def request(fen: str) -> str:
    return (f"GET /standard?fen={fen.replace(' ', '_')} HTTP/1.0\r\n"
            f"Host: {HOST}\r\nConnection: close\r\n\r\n")


def reply(category: str, dtz: int | None, moves: list[str]) -> bytes:
    """A reply as the API's of 2026-12-21, with its headers and fields."""
    z = "null" if dtz is None else str(dtz)
    flags = ('"checkmate":false,"stalemate":false,"variant_win":false,'
             '"variant_loss":false,"insufficient_material":false')
    # The category and the dtz of the position after each move are other ones.
    rest = ",".join(f'{{"uci":"{m}","san":"\\"{m}]}}","zeroing":false,"conversion":false,{flags},'
                    f'"dtz":-77,"precise_dtz":-77,"dtm":null,"dtw":null,"dtc":null,'
                    f'"category":"loss"}}' for m in moves)
    body = (f'{{{flags},"dtz":{z},"precise_dtz":{z},"dtm":null,"dtw":null,"dtc":null,'
            f'"category":"{category}","moves":[{rest}]}}')
    return ("HTTP/1.1 200 OK\r\nServer: nginx\r\nContent-Type: application/json\r\n"
            f"Content-Length: {len(body)}\r\nConnection: close\r\n\r\n{body}").encode()


WIN = reply("win", 9, ["e1d2", "e1f2", "e2e3"])
MANY = b"HTTP/1.1 429 Too Many Requests\r\nServer: nginx\r\nConnection: close\r\n\r\n"


class Server:
    """An HTTP server on the loopback that gives one answer, and keeps the
    requests."""

    def __init__(self, answer: bytes | None, step: int) -> None:
        """With no answer, there is no server at the address."""
        self.answer, self.step = answer or b"", step
        self.requests: list[str] = []
        self.sock = socket.create_server(("127.0.0.1", 0))
        self.address = "127.0.0.1:%d" % self.sock.getsockname()[1]
        if answer is None:
            self.sock.close()
        else:
            threading.Thread(target=self.run, daemon=True).start()

    def run(self) -> None:
        while True:
            try:
                c, _ = self.sock.accept()
            except OSError:
                return
            with c:
                c.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
                data = b""
                while b"\r\n\r\n" not in data:
                    more = c.recv(4096)
                    if not more:
                        break
                    data += more
                self.requests.append(data.decode())
                try:
                    for i in range(0, len(self.answer), self.step):
                        c.sendall(self.answer[i:i + self.step])
                except OSError:
                    pass  # The front end has what it needs


def host_case(prog: str, name: str, answer: bytes | None, lines: list[str], want: list[str],
              requests: list[str], step: int = 65536) -> tuple[str, bool, str]:
    """The lines given to the front end, after uci and the option, against
    the server's answer, or no server for None. want has the lines that
    must be printed, in order, of info string and of bestmove, where one
    that ends in * stands for any that starts so."""
    server = Server(answer, step)
    env = dict(os.environ, NICE_CHESS_HTTP=server.address)
    text = "\n".join(["uci", "setoption name Tablebase value true", *lines, "quit", ""])
    out = subprocess.run([prog], input=text, capture_output=True, text=True, env=env,
                         timeout=60, check=False).stdout
    server.sock.close()
    got = [ln for ln in out.splitlines() if ln.startswith(("info string", "bestmove"))]
    ok = len(got) == len(want) and server.requests == requests and all(
        g.startswith(w[:-1]) if w.endswith("*") else g == w for g, w in zip(got, want))
    return name, ok, f"want {want}\ngot  {got}\nrequests {server.requests}\nof       {requests}"


def host(prog: str) -> None:
    kpk = f"position fen {KPK}"
    go = "go depth 1"
    good = ["info string tablebase win, DTZ 9", "bestmove e1d2"]
    no = "info string no tablebase: "
    cases: list[tuple] = [
        ("move", WIN, [kpk, go], good, [request(KPK)]),
        ("bytes", WIN, [kpk, go], good, [request(KPK)], 1),
        ("black", reply("loss", -20, ["e5e4"]), [f"position fen {KRK}", go],
         ["info string tablebase loss, DTZ -20", "bestmove e5e4"], [request(KRK)]),
        ("promotion", reply("win", 1, ["e7e8r", "e7e8q"]), [f"position fen {PROMOTE}", go],
         ["info string tablebase win, DTZ 1", "bestmove e7e8r"], [request(PROMOTE)]),
        ("no_dtz", reply("blessed-loss", None, ["e1f2"]), [kpk, go],
         ["info string tablebase blessed-loss", "bestmove e1f2"], [request(KPK)]),
        ("clock", WIN, [kpk, "go wtime 60000 btime 1"], good, [request(KPK)]),
        ("ponder", WIN, [kpk, "go ponder wtime 60000 btime 1", "ponderhit"], good, [request(KPK)]),
        # A lookup that fails, a search, and no other lookup for a minute
        ("http_429", MANY, [kpk, go, go], [no + "HTTP 429", "bestmove *", "bestmove *"],
         [request(KPK)]),
        ("cut", WIN[:WIN.index(b"e1d2") + 2], [kpk, go, go],
         [no + "a bad reply", "bestmove *", "bestmove *"], [request(KPK)]),
        ("empty", b"", [kpk, go], [no + "a bad reply", "bestmove *"], [request(KPK)]),
        ("illegal", reply("win", 9, ["e1e3"]), [kpk, go], [no + "a bad reply", "bestmove *"],
         [request(KPK)]),
        ("long_move", reply("win", 9, ["e1d2" * 8]), [kpk, go],
         [no + "a bad reply", "bestmove *"], [request(KPK)]),
        ("category", reply("\\u001b[2J", 9, ["e1d2"]), [kpk, go],
         [no + "a bad reply", "bestmove *"], [request(KPK)]),
        ("no_server", None, [kpk, go], [no + "error -53", "bestmove *"], []),
        ("unknown", reply("unknown", None, ["e1d2"]), [kpk, go],
         [no + "not in it", "bestmove *"], [request(KPK)]),
        # No lookup
        ("off", WIN, ["setoption name Tablebase value false", kpk, go], ["bestmove *"], []),
        ("strength", WIN, ["setoption name Strength value 4", kpk, go], ["bestmove *"], []),
        ("noise", WIN, ["setoption name Noise value 100", kpk, go], ["bestmove *"], []),
        ("short_clock", WIN, [kpk, "go wtime 59999 btime 90000"], ["bestmove *"], []),
        ("short_move", WIN, [kpk, "go movetime 100"], ["bestmove *"], []),
        ("infinite", WIN, [kpk, "go infinite", "stop"], ["bestmove *"], []),
        ("eight", WIN, [f"position fen {EIGHT}", go], ["bestmove *"], []),
        ("castling", WIN, [f"position fen {CASTLE}", go], ["bestmove *"], []),
        ("kings", WIN, [f"position fen {KINGS}", go], ["bestmove *"], []),
    ]
    with concurrent.futures.ThreadPoolExecutor(4) as pool:
        for name, ok, detail in pool.map(lambda c: host_case(prog, *c), cases):
            check("host_tablebase_" + name, ok, detail)


def skip(why: str) -> None:
    print(f"SKIP the tablebase under the monitor's ROM: {why}")
    sys.exit(0)


def rom(text_bin: str, screen_bin: str, live: bool) -> None:
    nicemon = os.environ.get("NICEMON", "../NiceMonMEGA65")
    nicerom = os.environ.get("NICEROM", os.path.join(nicemon, "build", "rom_test.bin"))
    emu = os.environ["NICEEMU"]
    if not os.path.isfile(nicerom):
        skip(f"no ROM at {nicerom} (make build/rom_test.bin in NiceMonMEGA65, or NICEROM=FILE)")
    missing = [t for t in ("mkfs.fat", "mmd", "mcopy") if not shutil.which(t)]
    if missing:
        skip(f"no {' '.join(missing)} (dosfstools and mtools)")
    sys.path.insert(0, os.path.join(nicemon, "tools"))
    try:
        import cryptography  # noqa: F401
        from lib import tcppeer, tlspeer
    except ImportError as e:
        skip(f"{e} (Python's cryptography, and tools/lib of NiceMonMEGA65 V4.0.1 or later)")

    class Net(tcppeer.Peer):
        """tcppeer's host, 10.0.0.2, which is the DHCP and the DNS server
        too, and gives its own address for every name."""

        def __init__(self, dhcp: bool = True) -> None:
            super().__init__()
            self.names: list[str] = []
            self.serves_dhcp = dhcp

        def udp_to(self, f: bytes, ip: bytes, sport: int, dport: int, data: bytes) -> None:
            self.send_ip(f[6:12], ip, 17,
                         struct.pack(">HHHH", sport, dport, 8 + len(data), 0) + data)

        def from_emu(self, f: bytes) -> None:
            if f[12:14] == b"\x08\x00" and f[23] == 17:
                u = 14 + (f[14] & 15) * 4
                sport, port, n = struct.unpack(">HHH", f[u:u + 6])
                data = f[u + 8:u + n]
                if port == 67:
                    if self.serves_dhcp:
                        self.dhcp(f, data)
                    return
                if port == 53:
                    self.dns(f, sport, data)
                    return
            super().from_emu(f)

        def dhcp(self, f: bytes, q: bytes) -> None:
            i, kind = 240, 0
            while i < len(q) and q[i] != 255:
                if q[i] == 0:
                    i += 1
                    continue
                if q[i] == 53:
                    kind = q[i + 2]
                i += 2 + q[i + 1]
            me, you = tcppeer.PEER_IP, bytes([10, 0, 0, 9])
            options = (bytes([53, 1, 2 if kind == 1 else 5, 54, 4]) + me + bytes([51, 4, 0, 1, 0, 0])
                       + bytes([1, 4, 255, 255, 255, 0, 3, 4]) + me + bytes([6, 4]) + me + b"\xff")
            a = (b"\x02" + q[1:4] + q[4:8] + b"\0\0" + q[10:12] + b"\0" * 4 + you + me + b"\0" * 4
                 + q[28:44] + b"\0" * 192 + q[236:240] + options)
            self.udp_to(f, b"\xff" * 4, 67, 68, a)

        def dns(self, f: bytes, sport: int, q: bytes) -> None:
            i, name = 12, []
            while q[i]:
                name.append(q[i + 1:i + 1 + q[i]].decode())
                i += 1 + q[i]
            self.names.append(".".join(name))
            a = (q[:2] + b"\x81\x80\0\x01\0\x01\0\0\0\0" + q[12:i + 5]
                 + b"\xc0\x0c\0\x01\0\x01\0\0\0\x3c\0\x04" + tcppeer.PEER_IP)
            self.udp_to(f, f[26:30], 53, sport, a)

    class Relay(tcppeer.Script):
        """The bytes of a connection, to and from the real server."""

        def __init__(self, net: Net) -> None:
            self.net = net

        def on_open(self, c) -> None:
            self.sock = socket.create_connection((HOST, 443), 10)
            threading.Thread(target=self.back, args=(c,), daemon=True).start()

        def back(self, c) -> None:
            try:
                while data := self.sock.recv(4096):
                    with self.net.lock:
                        c.send(data)
            except OSError:
                pass

        def on_data(self, c, data: bytes) -> None:
            try:
                self.sock.sendall(data)
            except OSError:
                pass

    tmp = tempfile.mkdtemp(prefix="tablebase")
    try:
        certs = tlspeer.make_certs(tmp, HOST)
        context = tlspeer.server_context(certs["leaf.pem"], certs["key.pem"])

        def run(name: str, prog: str, keys: str, answer: bytes, want: list[str],
                n_requests: int, unset: bool = False, no_dhcp: bool = False,
                steps: int = 3000000000, halt: str = "halt\r",
                dhcp_server: bool = True) -> tuple[str, bool, str]:
            net = Net(dhcp_server)
            requests: list[bytes] = []
            path = "/standard?fen=" + KPK.replace(" ", "_")

            def script():
                if live:
                    requests.append(b"")
                    return Relay(net)
                return tlspeer.Tls(context, tlspeer.Http({path: answer}, requests))
            net.listen(443, script)
            with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s:
                s.bind(("127.0.0.1", 0))
                net.emu_port = s.getsockname()[1]
            thread = threading.Thread(target=net.run, daemon=True)
            thread.start()
            base = os.path.join(tmp, name)
            card = base + ".img"
            fen = os.path.join(tmp, name + "_tb.fen")
            with open(fen, "w") as f:
                f.write(KPK + "\n")
            subprocess.run(["tools/card.sh", card, fen], check=True)
            tlspeer.root_card(card, certs["root.der"])
            with open(base + ".bin", "w") as f:
                f.write(open(nicerom).read() + open(prog).read())
            with open(base + ".keys", "w") as f:
                f.write(("" if no_dhcp else "dhcp\r") + "sys 0x40000\r" + keys + halt)
            # A clock that is set, the host's, or one that counts from 0, at
            # the rate of the steps of niceemu, which is not set.
            cmd = [emu, "-n", str(steps), *(["--step-rate", "50000000"] if unset else []),
                   "--color", "--sd0", card, "-i", base + ".keys",
                   "--eth-udp", f"127.0.0.1:{net.emu_port}", "--eth-peer", f"127.0.0.1:{net.port}",
                   base + ".bin"]
            ended = True
            try:
                out = subprocess.run(cmd, stdin=subprocess.DEVNULL, capture_output=True,
                                     timeout=60, check=False).stdout.decode("latin-1")
            except subprocess.TimeoutExpired as e:
                out = (e.stdout or b"").decode("latin-1") + "\n(timeout)"
                ended = False
            net.stop = True
            thread.join()
            at = 0
            ok = ended and len(requests) == n_requests and net.names in ([], [HOST])
            if not live:
                ok = ok and all(r == request(KPK).encode() for r in requests)
            for w in want:          # In order
                at = out.find(w, at)
                if at < 0:
                    ok = False
                    break
                at += len(w)
            return name, ok, f"want {want}\nrequests {requests}\nnames {net.names}\n{out[-6000:]}"

        text = f"fen {KPK}\rtablebase on\rgo depth 1\r"
        # In the windowed front end: level 5, W loads the first file, S
        # gives the engine the side to move, and Esc ends its search, if
        # it makes one, which would take 45 seconds.
        window = "++++w\rs\x1b"
        prefix = "live_tablebase_" if live else "mega65_tablebase_"
        best = "e1" if live else "e1d2"
        jobs = [
            (prefix + "text", text_bin, text + "quit\r", WIN,
             ["info string tablebase win, DTZ 9", "bestmove " + best], 1),
            (prefix + "screen", screen_bin, window + "qy\r", WIN, ["loaded ", "move " + best], 1),
        ]
        if not live:
            jobs += [
                # Two lookups, with one of the name, and a search between them,
                # whose stack may reach into the TLS area.
                (prefix + "twice", text_bin, text + "undo\rtablebase off\rgo depth 12\rundo\r"
                 "tablebase on\rgo depth 1\rquit\r", WIN,
                 ["info string tablebase win, DTZ 9", "bestmove e1d2", "info depth 12",
                  "info string tablebase win, DTZ 9", "bestmove e1d2"], 2),
                # The second go has no lookup.
                (prefix + "429", text_bin, text + "undo\rgo depth 1\rquit\r", MANY,
                 ["info string no tablebase: HTTP 429", "bestmove ", "bestmove "], 1),
                # The dump of the screen when the steps end, with the program
                # still on it or ended by the end of its input, has the
                # message and the info. A key would clear the message.
                (prefix + "screen_429", screen_bin, window, MANY,
                 ["loaded ", "move ", "No tablebase: HTTP 429"], 1, False, False, 150000000, ""),
                (prefix + "screen_info", screen_bin, window, WIN,
                 ["loaded ", "move e1d2", "Tablebase: win, DTZ 9"], 1, False, False, 150000000, ""),
                # ?: the player's hint, and at HTTP 429, a hint of a search,
                # which Esc ends.
                (prefix + "hint", screen_bin, "yw\r?", WIN,
                 ["loaded ", "Hint: Kd2 (e1d2), win, DTZ 9"], 1, False, False, 150000000, ""),
                (prefix + "hint_429", screen_bin, "yw\r?\x1b", MANY,
                 ["loaded ", "Hint: "], 1, False, False, 150000000, ""),
                (prefix + "level", screen_bin, "w\rs\x1bqy\r", WIN, ["loaded ", "move "], 0),
                (prefix + "off", screen_bin, "++++yw\rs\x1bqy\r", WIN, ["loaded ", "move "], 0),
                # Y turns it on at level 1, and a new game keeps that, but
                # a change of the level does not.
                (prefix + "level_on", screen_bin, "ynw\rs\x1bqy\r", WIN, ["loaded ", "move e1d2"], 1),
                (prefix + "level_reset", screen_bin, "y+w\rs\x1bqy\r", WIN, ["loaded ", "move "], 0),
                (prefix + "no_clock", text_bin, text + "quit\r", WIN,
                 ["info string no tablebase: the clock is not set", "bestmove "], 0, True),
                # No DHCP before the program, as after a load over the debug
                # link: the program asks DHCP itself, once.
                (prefix + "own_dhcp", text_bin, text + "undo\rgo depth 1\rquit\r", WIN,
                 ["info string tablebase win, DTZ 9", "bestmove e1d2",
                  "info string tablebase win, DTZ 9", "bestmove e1d2"], 2, False, True),
                (prefix + "no_dhcp", text_bin, text + "quit\r", WIN,
                 ["info string no tablebase: no DHCP server", "bestmove "], 0, False, True, 3000000000,
                 "halt\r", False),
            ]
        with concurrent.futures.ThreadPoolExecutor(4) as pool:
            for name, ok, detail in pool.map(lambda j: run(*j), jobs):
                check(name, ok, detail)
    finally:
        shutil.rmtree(tmp)


def main() -> None:
    args = sys.argv[1:]
    live = "--live" in args
    if live:
        args.remove("--live")
    if len(args) == 2 and args[0] == "host":
        host(args[1])
    elif len(args) == 3 and args[0] == "rom":
        rom(args[1], args[2], live)
    else:
        sys.exit(__doc__)
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
