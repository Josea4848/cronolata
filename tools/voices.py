#!/usr/bin/env python3
"""Records what the characters say, in English, into src/voices.bin.

Usage: python3 tools/voices.py people [URL]                  (the scenes of tools/scenes.json; URL: llama-server with Drama 3, only to read takes that are not in build/voices/takes)
       python3 tools/voices.py qwen PROGRAM TALKER CODEC     (V.A.L.D.I.R., read by Qwen3-TTS)
       python3 tools/voices.py kokoro SPEAK MODEL_FOLDER     (the loudspeaker and the speaking clock, read by Kokoro)
       python3 tools/voices.py --list                        (shows who says what, without recording)

It finds the spoken lines in the source code, takes their English from src/lang_en.cpp, has them read, makes them sound like a tape,
a film, a loudspeaker or a robot and packs everything. The people act whole scenes, in tools/scenes.py; the rest is read line by line. Each command does its own lines and keeps the others as they are in
src/voices.bin. Recordings stay in build/voices, so only the lines that changed are read again. See docs/CODE-GUIDE.md, "Voices".
"""
import array
import hashlib
import math
import os
import random
import re
import struct
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import scenes

ROOT = Path(__file__).resolve().parent.parent
SRC, WORK, RATE = ROOT / "src", ROOT / "build" / "voices", 16000

# ---- Who has which voice ----------------------------------------------------------------------------------------------------------
# speaker of the model, speed, dictionary, treatment
# Loudspeaker on a pole: driven far past what the cone takes, ringing in the metal and coming back from the walls
HORN = ("highpass=f=480,lowpass=f=3300,acompressor=threshold=-26dB:ratio=8:attack=2:release=70:makeup=4,volume=26dB,asoftclip=type=atan:param=2.4,acrusher=bits=6:mix=0.4:samples=2,equalizer=f=1150:t=q:w=3:g=7,equalizer=f=2300:t=q:w=4:g=5,"
        "lowpass=f=3600,aecho=0.8:0.7:95|210|340:0.36|0.22|0.12")
WIRE = "highpass=f=400,lowpass=f=3200,acompressor=threshold=-24dB:ratio=6:attack=3:release=80:makeup=3,volume=18dB,asoftclip=type=atan:param=1.7,acrusher=bits=8:mix=0.2,lowpass=f=3400"
# The intercom on the director's desk: a speaker the size of a coin, driven until it breaks up, with a peak that rings
DESK = ("highpass=f=520,highpass=f=420,lowpass=f=2500,acompressor=threshold=-28dB:ratio=9:attack=2:release=60:makeup=4,volume=27dB,asoftclip=type=atan:param=2.6,acrusher=bits=5:mix=0.35:samples=2,"
        "equalizer=f=980:t=q:w=3.5:g=7,equalizer=f=1850:t=q:w=4:g=5,lowpass=f=2700")


ROOM = ",aecho=0.85:0.6:29|47|71:0.16|0.11|0.07"
CAST = {
    "ALTO-FALANTE": (2, .92, "us", HORN), "RÁDIO RELÓGIO": (22, .95, "gb", WIRE),
}

# V.A.L.D.I.R.: a reading with no feeling at all, which tools/robot.cpp says again on fixed notes. Speed, notes in hertz, frames each sound is frozen for, how equal the loudness, and the treatment
FLAT = "A machine reading words from a list. Male voice, low and completely flat monotone, no emotion, no melody, no emphasis, the same pitch, volume and pace on every syllable."
TIN = "highpass=f=170,lowpass=f=4400,"
ROBOT = {
    "V57": (1, "84", 1, .7, TIN + "acrusher=bits=9:mix=0.2" + ROOM), "V77": (1, "84", 1, .7, TIN + "acrusher=bits=8:mix=0.3" + ROOM),
    "V89": (.82, "66", 3, .7, TIN + "acrusher=bits=5:mix=0.4:samples=3,tremolo=f=3.1:d=0.45" + ROOM), "V40": (.95, "79", 1, .7, TIN + "acrusher=bits=7:mix=0.3" + ROOM),
}

# The people, who are in tools/scenes.json
PEOPLE = {l["who"] for s in scenes.DATA["scenes"] for l in s["lines"]}


# ---- How names and words that the dictionary lacks, or gets wrong here, are said ---------------------------------------------------
SAY = {
    "a": "ɐ", "i": "I", "valdir": "v æ l d ˈ ɪ ɹ",     "iris": "ˈ I ɹ ɪ s", "ipê": "i p ˈ A", "manacá": "m ˌ æ n ə k ˈ ɑ", "cronotron": "k ɹ ˈ ɑ n ə t ɹ ˌ ɑ n", "tock": "t ˈ ɑ k", "where'd": "w ˈ ɛ ː d",
}
SMALL = "zero one two three four five six seven eight nine ten eleven twelve thirteen fourteen fifteen sixteen seventeen eighteen nineteen".split()
TENS = "_ _ twenty thirty forty fifty sixty seventy eighty ninety".split()


def number(n):
    if n < 20: return SMALL[n]
    if n < 100: return TENS[n // 10] + (" " + SMALL[n % 10] if n % 10 else "")
    if n < 1000: return SMALL[n // 100] + " hundred" + (" " + number(n % 100) if n % 100 else "")
    return number(n // 1000) + " thousand" + (" " + number(n % 1000) if n % 1000 else "")


def pair(n): return "oh " + SMALL[n] if n < 10 else number(n)


def plain(s):
    """Digits and abbreviations in words."""
    s = s.replace("V.A.L.D.I.R.", "Valdir").replace("’", "'").replace("“", '"').replace("”", '"').replace(" - ", " — ")
    s = re.sub(r"\bDr\. ", "Doctor ", s); s = re.sub(r"\bMr\. ", "Mister ", s); s = re.sub(r"\bNo\. (?=\d)", "number ", s)
    s = re.sub(r"\b(\d?\d):(\d\d)\b", lambda m: number(int(m[1])) + " " + (pair(int(m[2])) if int(m[2]) else "hundred"), s)
    s = re.sub(r"(\d),(\d{3})\b", r"\1\2", s).replace("%", " percent")
    s = re.sub(r"\b(1[89]|2[0-2])(\d\d)\b(?! (?:days|years|people))", lambda m: number(int(m[1])) + " " + (pair(int(m[2])) if int(m[2]) else "hundred"), s)
    return re.sub(r"\d+", lambda m: number(int(m[0])), s)


class Lexicon:
    def __init__(self, folder):
        self.d = {}
        for k in ("us", "gb"):
            d = self.d[k] = {}
            for l in open(f"{folder}/lexicon-{k}-en.txt", encoding="utf-8"):
                w, _, p = l.strip().partition(" "); d.setdefault(w, p)
        self.missing = set()

    def word(self, w, k, after):
        w = w.lower(); d = self.d[k]
        if w == "the": return "ð i" if re.match(r"[aeiou]", after) else "ð ə"
        if w == "to" and k == "us": return "t ʊ" if re.match(r"[aeiou]", after) else "t ə"
        if w in SAY: return SAY[w]
        if w in d: return d[w]
        if w.endswith("'s"):
            p = self.word(w[:-2], k, "")
            return p + (" ɪ z" if p[-1] in "szʃʒʧʤ" else " s" if p[-1] in "ptkfθ" else " z")
        for end in ("s", "ed", "ing"):  # the dictionary has the plain form of most words, not every ending
            for stem in ([w[:-len(end)], w[:-len(end)] + "e", w[:-len(end) - 1], w[:-3] + "y" if end != "ing" else ""] if w.endswith(end) and len(w) > len(end) + 2 else []):
                p = d.get(stem) if stem == w[:-len(end)] or stem[-1:] in "ey" or stem[-1:] == w[-len(end) - 1] else None
                if not p: continue
                if end == "ing": return p + " ɪ ŋ"
                if end == "ed": return p + (" ɪ d" if p[-1] in "td" else " t" if p[-1] in "ptkfθsʃʧ" else " d")
                return p + (" ɪ z" if p[-1] in "szʃʒʧʤ" else " s" if p[-1] in "ptkfθ" else " z")
        if "-" in w: return "  ".join(self.word(x, k, "") for x in w.split("-") if x)
        self.missing.add(w); return ""

    def phonemes(self, text, k):
        t = re.findall(r"[^\W\d_]+(?:['-][^\W\d_]+)*|\.\.\.|[.,;:!?—]", plain(text)); o = ""
        for i, w in enumerate(t):
            if re.match(r"[^\W\d_]", w):
                o += (" " if o else "") + self.word(w, k, t[i + 1].lower() if i + 1 < len(t) else "").replace("  ", "_").replace(" ", "").replace("_", " ")
            else: o += " —" if w == "—" else "…" if w == "..." else w
        return o


# ---- Who says what ----------------------------------------------------------------------------------------------------------------
STR = r'"((?:\\.|[^"\\\n])*)"'


RECORDED = {}  # line -> what V.A.L.D.I.R. is heard from, when it is a recording


def lines():
    """(voice, English text) of everything that is heard, in the order of the code."""
    read = lambda n: (SRC / n).read_text(encoding="utf-8")
    en = dict(re.findall(r"\{" + STR + r",\s*" + STR + r"\}", read("lang_en.cpp"))); t = lambda s: en.get(s, s).replace('\\"', '"').replace("\\n", " ")
    o, add = [], lambda who, s: o.append((who, t(s)))
    story, films, game, toys, puzzle = (read(n) for n in ("story.hpp", "films.cpp", "game.cpp", "toys.cpp", "puzzle.cpp")); names = "|".join(sorted([*CAST, *ROBOT, *PEOPLE], key=len, reverse=True))
    for who, s in re.findall(r"\{\"(" + names + r"|V\.A\.L\.D\.I\.R\.)\", " + STR + r"\}", story[story.index("TAPES[TP_N] = {"):]):
        add("V40" if who[:2] == "V." else who, s)
        if who[:2] == "V.": RECORDED[t(s)] = "tape"
    for who, s in re.findall(r'"(LOCUTOR|V\.A\.L\.D\.I\.R\.)", ' + STR, films):
        add("V77" if who[0] == "V" else who, s)
        if who[0] == "V": RECORDED[t(s)] = "video"
    say = story[story.index("VALDIR_SAY[4][6] = {"):]; say = re.findall(STR, say[say.index("{") + 1:say.index("}};")])
    for i, s in enumerate(say): add(("V57", "V77", "V89", "V40")[i // 6], s)
    # The conversation: the era in force is the last one the code asked about
    talk = game[game.index("void Game::talkValdir()"):]; talk = talk[:talk.index("\n}\n")]; now = "V57"; eras = {"E57": "V57", "E77": "V77", "E89": "V89", "E40": "V40", "EFIM": "V57"}
    for m in re.finditer(r"s\.era == (\w+)|(s\.hints & 64)|say(f?)\(V, " + STR + r"(.*?);", talk):
        if m[1]: now = eras[m[1]]; continue
        if m[2]: now = "V40"; continue
        s = t(m[4])
        if not m[3]: o.append((now, s))
        elif '"{} {}"' in s: o.extend((now, x.strip().lstrip(". ")) for x in s.split('"{} {}"') if x.strip(" ."))  # as speech::pieces cuts it
        else: o.extend((now, s.replace("{}", t(x))) for x in re.findall(STR, m[5]))
    task = re.search(r"TASK\[8\]\[2\] = (.*?);", story)[1]; rooms = re.findall(STR, re.search(r"ROOMS\[8\] = (.*?);", story)[1])[1:]
    for a, _ in re.findall(r"\{" + STR + ", " + STR + r"\}", task)[1:]: o.extend(("V57", f"{t(a)} {t(r)}") for r in rooms)
    for who, s in re.findall(r'say\("(' + names + r')", ' + STR, game + puzzle): add(who, s)
    o.append(("RÁDIO RELÓGIO", t("Hora certa do Observatório: {}.").split("{}")[0].strip()))
    o.extend(("RÁDIO RELÓGIO", w) for w in SMALL + TENS[2:6] + "hour hours and minute minutes exactly".split())
    for who, s in re.findall(r"(VAL|\"ALTO-FALANTE\"|\"DR\. FAIRFAX\"), " + STR, toys): add("V40" if who == "VAL" else who.strip('"'), s)
    for s in re.findall(r"G_INTERCOM, \w+, \w+, (?:VAL|\"[^\"]+\"), " + STR, toys): RECORDED[t(s)] = "desk"
    seen, r = set(), []
    for who, s in o:
        if s not in seen and re.sub(r"[\W_]", "", s): seen.add(s); r.append((who, s))
    return r


def parts(who, s):
    """What is read in one breath, and the seconds of silence, or the buzz, in between."""
    o = []
    for p in re.split(r"(Bzzt\.\.\.)", s) if who == "V89" else re.split(r"(?<=[.?!]) \.\.\. ", s):
        if p == "Bzzt...": o.append("buzz")
        elif who == "V89": o += [x for q in re.split(r"\.\.\.", p) if q.strip(" .") for x in (q.strip() + ".", .42)]
        elif p.strip(): o += ([.8] if o else []) + [p.strip()]
    return o


# ---- Sound ------------------------------------------------------------------------------------------------------------------------
def ffmpeg(args, data=None):
    r = subprocess.run(["ffmpeg", "-hide_banner", "-loglevel", "error", "-nostdin", *args], input=data, capture_output=True)
    if r.returncode: sys.exit(r.stderr.decode())
    return r.stdout


def buzz(rate, sec=.38):
    """A tired contact: a rough 60 Hz hum with crackle, that comes and goes."""
    k, o = 9, array.array("h")
    for i in range(int(rate * sec)):
        k = (k * 1103515245 + 12345) & 0x7FFFFFFF; t = i / rate; saw = (t * 118 % 1) * 2 - 1; gate = 1 if (i * 41 // rate) % 5 != 3 else .15
        o.append(int(7000 * min(1, t * 60, (sec - t) * 30) * gate * (.7 * saw + .5 * ((k >> 12 & 1023) / 511.5 - 1))))
    return o


TRIM = "silenceremove=1:0:-46dB,areverse,silenceremove=1:0:-46dB,areverse"


def flat(s):
    """The file with a sentence of V.A.L.D.I.R. read without feeling. The two Brazilian plants are spelled as they sound."""
    return WORK / (name((FLAT, plain(s).replace("ipê", "ee-peh").replace("manacá", "mahna-kah"))) + ".wav")


def robot(f, speed, notes, hold, even):
    """The reading of f, said by the talking machine, at 24 kHz. No pause lasts more than 0.7 s."""
    said = ffmpeg(["-i", str(f), "-af", f"{TRIM},silenceremove=stop_periods=-1:stop_duration=0.7:stop_threshold=-46dB,atempo={speed}", "-f", "s16le", "-ac", "1", "-ar", "10000", "-"])
    said = subprocess.run([str(WORK / "robot"), notes, str(hold), str(even)], input=said, capture_output=True, check=True).stdout
    return ffmpeg(["-f", "s16le", "-ar", "10000", "-ac", "1", "-i", "-", "-af", "apad=pad_dur=0.06", "-f", "s16le", "-ac", "1", "-ar", "24000", "-"], said)


LOUD = 4600  # how loud everybody is, on the scale of level


def level(a, n=800):
    """How loud a recording is: its louder half, so that pauses do not count."""
    top = sorted((sum(x * x for x in a[i:i + n]) / n for i in range(0, max(1, len(a) - n), n)), reverse=True); top = top[:max(1, len(top) // 2)]
    return (sum(top) / len(top)) ** .5


def wear(a, kind, seed):
    """The faults of a recording, always in the same places for the same line. The words must survive, so none lasts longer than a syllable.
    tape: the reel drags, the oxide is gone in spots, dirt on the head takes the treble away; video: bursts of static; desk: the same, more often, over a hiss that begins and ends with the button."""
    rng = random.Random(seed); n = len(a); noise = lambda: rng.random() * 2 - 1
    def every(sec, lo, hi):  # about one each sec seconds: (start, length) in samples
        t, r = rng.uniform(.2, sec) * RATE, []
        while t < n - .1 * RATE: d = int(rng.uniform(lo, hi) * RATE); r.append((int(t), d)); t += d + rng.uniform(.5, 1.5) * sec * RATE
        return r
    drag = {"tape": every(3, .25, .5), "video": [], "desk": []}[kind]
    slow, wow = array.array("f", bytes(4 * n)), {"tape": .009}.get(kind, 0)
    for t, d in drag:
        deep = rng.uniform(.07, .14)
        for i in range(t, min(n, t + d)): slow[i] = deep * math.sin(math.pi * (i - t) / d) ** 2
    o, p = [], 0.
    while p < n - 1:
        i = int(p); f = p - i; o.append(a[i] * (1 - f) + a[i + 1] * f); q = p + 1 - slow[i] + wow * (math.sin(3.8 * i / RATE) + .4 * math.sin(46 * i / RATE))
        p = q
    n = len(o); fade = RATE // 250
    for t, d in every({"tape": 1.25, "video": 1.6, "desk": .9}[kind], .035, .1):  # the sound goes
        low = rng.uniform(.04, .3)
        for i in range(t, min(n, t + d)): o[i] *= 1 - (1 - low) * min(1, (i - t) / fade, (t + d - i) / fade)
    if kind == "tape":  # the treble goes
        for t, d in every(3.6, .25, .55):
            y = 0.
            for i in range(t, min(n, t + d)): y += .24 * (o[i] - y); m = min(1, (i - t) / 800, (t + d - i) / 800); o[i] += (1.25 * y - o[i]) * m
    if kind in ("video", "desk"):  # static
        for t, d in every(.8 if kind == "desk" else 1.4, .05, .16):
            for i in range(t, min(n, t + d)): o[i] = o[i] * .6 + noise() * 5200 * min(1, (i - t) / fade, (t + d - i) / fade)
    if kind == "desk":  # the button goes down, the line opens; at the end it closes with a crackle
        a0, z = int(.16 * RATE), int(.22 * RATE); o = [0.] * a0 + list(o) + [0.] * z; n = len(o); y = 0.
        for i in range(n):
            y += .55 * (noise() - y); o[i] += y * (2600 if i > n - z * .55 else 1500) + 520 * math.sin(2 * math.pi * 120 * i / RATE) * (1 + .5 * math.sin(4 * math.pi * 120 * i / RATE))
        for q, amp in ((int(.012 * RATE), 11000), (int(.034 * RATE), -7000), (n - int(.05 * RATE), 9000)):
            for i in range(q, min(n, q + 160)): o[i] += amp; amp *= -.80 if (i - q) % 3 else .95
    for t in [t for t, _ in every({"tape": 1.5, "video": 1.2, "desk": .45}[kind], .001, .002)]:  # clicks
        x = rng.uniform(3500, 11000) * rng.choice((-1, 1))
        for i in range(t, min(n, t + 90)): o[i] += x; x *= -.86 if (i - t) % 3 else .93
    return array.array("h", (int(max(-32000, min(32000, x))) for x in o))


def clip(who, s, folder):
    """The finished line, at RATE, in 16 bits."""
    pcm = array.array("h"); raw = 24000
    for p in parts(who, s):
        if p == "buzz": pcm.extend(buzz(raw))
        elif isinstance(p, float): pcm.extend([0] * int(raw * p))
        elif who in ROBOT: pcm.frombytes(robot(flat(p), *ROBOT[who][:4]))
        else: pcm.frombytes(ffmpeg(["-i", str(folder / (key(who, p) + ".wav")), "-af", TRIM + ",apad=pad_dur=0.06", "-f", "s16le", "-ac", "1", "-ar", str(raw), "-"]))
    fx = {**CAST, **ROBOT}[who][-1] + ("," + DESK if who in ROBOT and RECORDED.get(s) == "desk" else ""); out = array.array("h"); out.frombytes(ffmpeg(["-f", "s16le", "-ar", str(raw), "-ac", "1", "-i", "-", "-filter_complex", f"[0]apad=pad_dur=0.35,{fx},aresample={RATE},areverse,silenceremove=1:0:-50dB,areverse", "-f", "s16le", "-ac", "1", "-"], pcm.tobytes()))
    loud = level(out)
    g = LOUD / max(loud, 1); fade = RATE // 100; n = len(out)
    for i in range(n):
        x = out[i] * g * min(1, i / fade, (n - i) / fade); a = abs(x); out[i] = int(x if a < 20000 else (20000 + 11000 * (1 - 1 / (1 + (a - 20000) / 11000))) * (1 if x > 0 else -1))
    return wear(out, RECORDED[s], fnv(s)) if s in RECORDED else out


STEP = [7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767]


def adpcm(pcm):
    """IMA ADPCM, four bits per sample, the low half of each byte first. Undone in src/speech.cpp."""
    p = i = 0; o = bytearray(); low = 0
    for n, x in enumerate(pcm):
        s = STEP[i]; d = x - p; c = 8 if d < 0 else 0; d = abs(d); v = s >> 3
        if d >= s: c |= 4; d -= s; v += s
        if d >= s >> 1: c |= 2; d -= s >> 1; v += s >> 1
        if d >= s >> 2: c |= 1; v += s >> 2
        p = max(-32768, min(32767, p - v if c & 8 else p + v)); i = max(0, min(88, i + (-1 if c & 7 < 4 else ((c & 7) - 3) * 2)))
        if n & 1: o.append(low | c << 4)
        else: low = c
    if len(pcm) & 1: o.append(low)
    return bytes(o)


def name(x): return hashlib.sha1(repr(x).encode()).hexdigest()[:16]
def key(who, s): return name((CAST[who][:2], LEX.phonemes(s, CAST[who][2])))  # what is read, and by whom


def fnv(s):
    h = 2166136261
    for b in s.encode(): h = (h ^ b) * 16777619 & 0xFFFFFFFF
    return h


def read_people(url=None):
    """The takes that are not in build/voices/takes yet, one after the other: Drama 3 fills the graphics card, and a take needs minutes. Their cuts in tools/scenes.json then have to be chosen by ear."""
    todo = scenes.missing()
    if todo and not url: sys.exit("not read yet, start llama-server and give its address: " + ", ".join(todo))
    (WORK / "takes").mkdir(exist_ok=True)
    for n in todo: scenes.read(n, url, WORK / "takes" / f"{n}.wav"); print("read", n, flush=True)
    scenes.build(); return len(todo)


def read_qwen(all_, program, talker, codec):
    """V.A.L.D.I.R. Two readings at a time, three threads each, without the graphics card: about two and a half seconds for each second of speech."""
    from queue import Empty, SimpleQueue
    jobs = list({f: (f, plain(p)) for who, s in all_ if who in ROBOT for p in parts(who, s) if isinstance(p, str) and p != "buzz" for f in [flat(p)] if not f.exists()}.values()); q = SimpleQueue()
    for j in jobs: q.put(j)
    def work(cpus):
        while True:
            try: f, text = q.get_nowait()
            except Empty: return
            r = subprocess.run(["nice", "-n", "19", "taskset", "-c", cpus, program, "--model", talker, "--codec", codec, "--lang", "English", "--seed", "7", "--temp", ".6", "--sub-temp", ".8", "--max-new", "1800", "--instruct", FLAT, "-o", str(f)], input=text.encode(), capture_output=True)
            if r.returncode: f.unlink(missing_ok=True); sys.exit(r.stderr.decode(errors="replace")[-600:])
            print(text[:60], flush=True)
    with ThreadPoolExecutor(2) as ex: list(ex.map(work, ("0-2", "3-5")))
    return len(jobs)


def read_kokoro(all_, speak, model):
    global LEX; LEX = Lexicon(model); todo = {}
    for who, s in all_:
        for p in parts(who, s) if who in CAST else []:
            if isinstance(p, str) and p != "buzz":
                f = WORK / (key(who, p) + ".wav"); ph = LEX.phonemes(p, CAST[who][2])
                if not f.exists(): todo[f] = f"{CAST[who][0]}\t{CAST[who][1]}\t{f}\t{ph}"
    if LEX.missing: sys.exit("not in the dictionary, add to SAY: " + ", ".join(sorted(LEX.missing)))
    jobs = list(todo.values()); run = lambda k: subprocess.run([speak, model], input="\n".join(jobs[k::3]) + "\n", text=True, stdout=subprocess.DEVNULL).returncode
    with ThreadPoolExecutor(3) as ex:
        if jobs and any(ex.map(run, range(min(3, len(jobs))))): sys.exit("some line was not read")
    return len(todo)


def unpack():
    """{hash of the line: (sound in ADPCM, samples, samples until the voice stops)} of src/voices.bin"""
    f = SRC / "voices.bin"; d = f.read_bytes() if f.exists() else b"FALA" + bytes(8); r = {}
    for i in range(struct.unpack("<I", d[4:8])[0]): h, at, n, talk = struct.unpack("<IIII", d[12 + i * 16:28 + i * 16]); r[h] = d[at:at + (n + 1) // 2], n, talk
    return r


def main():
    all_ = lines()
    if "--list" in sys.argv: print("\n".join(f"{w:18} {s}" for w, s in all_)); print(len(all_), "lines"); return
    kind = sys.argv[1] if len(sys.argv) > 1 else ""; who_ = {"people": PEOPLE, "qwen": ROBOT, "kokoro": CAST}.get(kind)
    if who_ is None or len(sys.argv) < {"people": 2, "qwen": 5, "kokoro": 4}[kind]: sys.exit(__doc__)
    WORK.mkdir(parents=True, exist_ok=True); clips = unpack(); acted = {l["text"] for s in scenes.DATA["scenes"] for l in s["lines"]}; lost = {s for w, s in all_ if w in PEOPLE} ^ acted
    if lost: sys.exit("in the game or in tools/scenes.json, but not in both: " + " / ".join(sorted(lost)))
    if kind == "people": read = read_people(*sys.argv[2:3]); clips |= {fnv(s): (adpcm(a), len(a), talk) for s, (a, talk) in scenes.clips(LOUD).items()}
    else:
        subprocess.run([os.environ.get("CXX", "c++"), "-O2", "-o", str(WORK / "robot"), str(ROOT / "tools" / "robot.cpp")], check=True); read = {"qwen": read_qwen, "kokoro": read_kokoro}[kind](all_, *sys.argv[2:5]); todo = [l for l in all_ if l[0] in who_]
        with ThreadPoolExecutor(4) as ex: clips |= {fnv(s): (adpcm(p), len(p), 0) for (_, s), p in zip(todo, ex.map(lambda l: clip(*l, WORK), todo))}
    lost = [s for _, s in all_ if fnv(s) not in clips]
    if lost: sys.exit("not recorded yet, use the other command first: " + " / ".join(lost))
    assert len({fnv(s) for _, s in all_}) == len(all_); head, body = b"", b""; at = 12 + 16 * len(all_)
    for h in sorted(fnv(s) for _, s in all_): sound, n, talk = clips[h]; head += struct.pack("<IIII", h, at + len(body), n, talk); body += sound
    (SRC / "voices.bin").write_bytes(b"FALA" + struct.pack("<II", len(all_), RATE) + head + body)
    print(f"{len(all_)} lines, {read} read now, {sum(clips[fnv(s)][1] for _, s in all_) / RATE:.0f} s, {(len(head) + len(body)) / 1e6:.1f} MB")


if __name__ == "__main__":
    main()
