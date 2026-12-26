#!/usr/bin/env python3
"""Checks the translation: every text in the game has a pair in src/lang_en.cpp, and no pair is left over or repeated.

Usage: python3 tests/textos.py   (exits with 1 if anything is missing)
"""
import re
import sys
from pathlib import Path

SRC = Path(__file__).resolve().parent.parent / "src"
FILES = "story.hpp toys.cpp toys.hpp ui.cpp game.cpp puzzle.cpp rings.cpp read.cpp films.cpp archive.cpp world.cpp rooms.cpp textures.cpp gate.cpp gamepad.cpp panel.hpp portraits.cpp build.hpp prints.cpp covers.cpp calendar.cpp drop.cpp".split()
LIT = re.compile(r'"((?:\\.|[^"\\\n])*)"|//[^\n]*|/\*.*?\*/|\'(?:\\.|[^\'\\])\'', re.S)

# The same in both languages, proper names, key names and texts the player never sees.
SAME = set("""kV|MW|bar|Hz|mm|28 mm|config.txt|CRONOLATA|- Í.|notas.txt| FPS|BETA|joy|bind|keys|keys 2\\n|drop|\\ndrop|\\njoy|Mouse 4|Mouse 5|TAB|SHIFT|CTRL|ALT|ENTER|save.txt|valves|stops|sapling|FORMULA
tela da Lata|sombras|interface|Au|MENU|DIPLOMA|Dr. FERRAZ|SERRA · 1957|Dr. A. FERRAZ|Í. Valadão, 1957|CIRC. 7|Cr$ 3,00|Fig. 1
7 cronotron|Lab. Í. Valadão|LAB|DIR|EXT|ZL|ZR|SHARE|OPTIONS|[ENTER]|[ESC]|[BACKSPACE]|A. Ferraz|CAFÉ|AURORA|ESTAÇÃO|STATION|CRONOTRON|ÍRIS|TIÃO|FERRAZ|JURANDIR|NEIDE
DR. FERRAZ|Bzzt...|MATERIAL|AMPLITUDE|OPERATOR|ÍRIS V.|A. FERRAZ|CÉLIA|NAIR|OTÁVIO|BIBI|RUI|DALVA|PEDRO|IVONE|ZECA|LÚCIA|VALDIR|ipê|manacá|Ipê|Manacá|Zeca
Pegar muda de |DR. ANSELMO FERRAZ| × |Guarapari|Espírito Santo · 1953|XII|VI""".replace("\n", "|").split("|"))
# Spelled-out times have one function per language.
CLOCK = re.compile(r"static std::string spoken(En)?\(int m\) \{.*?\n\}", re.S)


def literals(path):
    text = CLOCK.sub("", path.read_text(encoding="utf-8"))
    out, end = [], -1
    for m in LIT.finditer(text):
        if m.group(1) is None or text[max(0, m.start() - 9):m.start()].strip().endswith("#include"):
            continue
        if out and not text[end:m.start()].strip():
            out[-1][1] += m.group(1)
        else:
            out.append([text.count("\n", 0, m.start()) + 1, m.group(1)])
        end = m.end()
    return out


def is_text(s):
    s = re.sub(r"%\w+|\\n", "", s)
    if "{}" in s and re.search(r"[A-Za-z]", s):
        return True
    return re.search(r"[A-Za-zÀ-ú]{2}|[À-ú]", s)


pairs = re.findall(r'^\s*\{"((?:\\.|[^"\\])*)", "((?:\\.|[^"\\])*)"\},', (SRC / "lang_en.cpp").read_text(encoding="utf-8"), re.M)
en, bad = {}, 0


def fail(msg):
    global bad
    bad += 1
    print(msg)


for pt, to in pairs:
    if pt in en:
        fail(f"par repetido: {pt[:70]}")
    en[pt] = to
for pt, to in pairs:
    if to in en and en[to] != to:
        fail(f"a tradução de «{pt[:40]}» é também um texto do código, e seria traduzida de novo: {to[:40]}")
    if pt.count("{") != to.count("{"):
        fail(f"faltam ou sobram {{}} em: {pt[:70]}")
    for mark in ("|", "\\n") if "\\n" in pt else ("|",):
        if pt.count(mark) != to.count(mark) and pt.count("  ") == 0:
            fail(f"linhas ou colunas diferentes em: {pt[:70]}")

used, total = set(), 0
for name in FILES:
    for line, s in literals(SRC / name):
        if not is_text(s) or s in SAME:
            continue
        total += 1
        key = next((k for k in (s, s[1:] if s[0] in "!#" else s) if k in en or k in SAME), None)
        if key is None:
            fail(f"sem tradução: src/{name}:{line}: {s[:90]}")
        else:
            used.add(key)
for pt in en:
    if pt not in used and is_text(pt) and not pt.startswith("Pegar muda de "):
        if not any(pt in p.read_text(encoding="utf-8") for p in (SRC / "main.cpp",)):
            fail(f"par sem uso: {pt[:90]}")
print(f"{total} textos, {len(en)} pares, {bad} problemas")
sys.exit(1 if bad else 0)
