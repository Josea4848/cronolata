#!/usr/bin/env python3
"""Checks the recorded speech: every line someone says in the game is in src/voices.bin, and nothing is left over.

Usage: python3 tests/vozes.py   (exits with 1 if anything is missing; tools/voices.py records it)
"""
import re
import struct
import sys
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "tools"))
import voices  # noqa: E402

data = (voices.SRC / "voices.bin").read_bytes()
count, rate = struct.unpack("<II", data[4:12])
items = [struct.unpack("<IIII", data[12 + i * 16:28 + i * 16]) for i in range(count)]
have, said = {h for h, *_ in items}, {voices.fnv(s): (who, s) for who, s in voices.lines()}
bad = [f"  sem gravação: {who}: {s}" for h, (who, s) in said.items() if h not in have]
bad += ["  gravação que ninguém usa"] * len(have - set(said))
bad += ["  tabela fora de ordem"] * ([h for h, *_ in items] != sorted(have))
bad += ["  arquivo cortado"] * any(at + (n + 1) // 2 > len(data) for _, at, n, _ in items)
# In a scene the voice stops inside its clip, and the scene in tools/scenes.json is the one in the game
bad += ["  a voz passa do fim da gravação"] * any(t > n for _, _, n, t in items)
talk = {h for h, _, _, t in items if t}
scenes = {voices.fnv(l["text"]) for s in voices.scenes.DATA["scenes"] for l in s["lines"]}
bad += [f"  cena fora do jogo ou sem gravação: {said[h][1] if h in said else h}" for h in talk ^ scenes]
bad += [f"  pessoa fora de tools/scenes.json: {who}: {s}" for h, (who, s) in said.items() if who in voices.PEOPLE and h not in scenes]
# The tapes, whoever speaks in them: this list does not depend on the names that voices.lines() knows
story = (voices.SRC / "story.hpp").read_text(encoding="utf-8")
story = story[story.index("TAPES[TP_N] = {"):]
tapes = re.findall(r"\{\"[^\"]+\", (" + voices.STR + r")\}", story[:story.index("\n};")])
english = dict(re.findall(r"\{" + voices.STR + r",\s*" + voices.STR + r"\}", (voices.SRC / "lang_en.cpp").read_text(encoding="utf-8")))
clean = lambda s: s.replace('\\"', '"').replace("\\n", " ")
bad += [f"  fita sem gravação: {s}" for _, s in tapes if voices.fnv(clean(english[s])) not in have]
print("\n".join(bad + [f"{len(said)} falas, {sum(n for _, _, n, _ in items) / rate:.0f} s, {len(bad)} problemas"]))
sys.exit(bool(bad))
