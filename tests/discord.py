#!/usr/bin/env python3
"""Plays with a pretend Discord and checks what reaches the player's profile. Linux only; about a minute.

Run it from the project's folder: python3 tests/discord.py [en]
"""
import json
import os
import pathlib
import socket
import struct
import subprocess
import sys
import tempfile
import threading
import time

EN = "en" in sys.argv[1:]
PLACE, MENU = ("Aurora Station", "In the menu") if EN else ("Estação Aurora", "No menu")
SCRIPT = """
discord 123456789012345678
novo
discord
camera 1977 0 1.62 2 0 0
discord
camera 2240 0 1.62 2 0 0
discord
camera 1 0 1.62 2 0 0
discord
modo config
conferir discord 1
discord
tecla E E Up Up Up Return
conferir discord 0
discord
tecla Return
conferir discord 1
discord
"""
WANT = [MENU] + [f"{PLACE}, {y}" for y in (2089, 1977, 2240, 2089)] + ["closed", f"{PLACE}, 2089", "closed"]


def read(c, n):
    b = b""
    while len(b) < n:
        d = c.recv(n - len(b))
        if not d:
            raise EOFError
        b += d
    return b


def pretend(path, seen, errors):
    s = socket.socket(socket.AF_UNIX)
    s.bind(path)
    s.listen()
    while True:
        c, _ = s.accept()
        try:
            op, n = struct.unpack("<II", read(c, 8))
            hello = json.loads(read(c, n))
            if op != 0 or hello != {"v": 1, "client_id": "123456789012345678"}:
                errors.append(f"handshake: {op} {hello}")
            ready = json.dumps({"cmd": "DISPATCH", "evt": "READY", "data": {"v": 1}}).encode()
            c.sendall(struct.pack("<II", 1, len(ready)) + ready[:9])  # in two pieces, as a busy app may send it
            time.sleep(0.1)
            c.sendall(ready[9:] + struct.pack("<II", 3, 2) + b"{}")
            while True:
                op, n = struct.unpack("<II", read(c, 8))
                m = json.loads(read(c, n))
                if op == 4:
                    seen.append((time.time(), "pong", None))
                    continue
                a = m["args"]["activity"]
                seen.append((time.time(), a["details"], a["timestamps"]["start"]))
                if op != 1 or m["cmd"] != "SET_ACTIVITY" or not m["nonce"] or m["args"]["pid"] <= 0 or not a["assets"]["large_image"].startswith("https://"):
                    errors.append(f"message: {op} {m}")
                c.sendall(struct.pack("<II", 1, len(ready)) + ready)
        except (EOFError, ConnectionResetError):
            seen.append((time.time(), "closed", None))


def main():
    with tempfile.TemporaryDirectory() as t:
        seen, errors, t0 = [], [], time.time()
        threading.Thread(target=pretend, args=(f"{t}/discord-ipc-0", seen, errors), daemon=True).start()
        pathlib.Path(t, "script.txt").write_text(SCRIPT)
        r = subprocess.run(["./cronolata", "--tamanho", "640", "360", "--teste", f"{t}/script.txt", "--saida", t, *(["--idioma", "en"] if EN else [])],
                           env={**os.environ, "XDG_RUNTIME_DIR": t}, capture_output=True, text=True, timeout=110)
        time.sleep(0.3)
    print(r.stdout.strip().splitlines()[-1])
    if r.returncode:
        errors.append("the script failed:\n" + r.stdout + r.stderr)
    texts = [w for _, w, _ in seen if w != "pong"]
    if texts != WANT:
        errors.append(f"expected {WANT}\n     got {texts}")
    if sum(w == "pong" for _, w, _ in seen) != 2:
        errors.append("a ping was not answered")
    times = [q for q, w, _ in seen if w not in ("pong", "closed")]
    if any(b - a < 3.9 for a, b in zip(times, times[1:])):
        errors.append("texts too close together")
    starts = {s for _, _, s in seen if s}
    if len(starts) != 1 or not t0 - 1 <= starts.pop() <= time.time():
        errors.append(f"start of the game: {[s for _, _, s in seen]}")
    print("\n".join(errors) if errors else f"{len(seen)} messages, 0 problems")
    return bool(errors)


if __name__ == "__main__":
    sys.exit(main())
