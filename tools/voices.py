#!/usr/bin/env python3
"""Records what the characters say, in English, into src/voices.bin.

Usage: python3 tools/voices.py SPEAK MODEL_FOLDER     (records what changed and rebuilds the file)
       python3 tools/voices.py --list                 (shows who says what, without recording)

It finds the spoken lines in the source code, takes their English from src/lang_en.cpp, turns them into phonemes with the model's
dictionary, reads them with tools/speak.cpp, makes them sound like a tape, a film, a loudspeaker or a robot with ffmpeg and packs
everything. Recordings are kept in build/voices, so only the lines that changed are read again. See docs/CODE-GUIDE.md, "Voices".
"""
import array
import hashlib
import re
import struct
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC, WORK, RATE = ROOT / "src", ROOT / "build" / "voices", 16000

# ---- Who has which voice ----------------------------------------------------------------------------------------------------------
# speaker of the model, speed, dictionary, treatment
# Worn tape: the level set too high, the reel that drags, the hiss, and spots where the oxide came off. Speech stays between 130 and 5200 Hz.
TAPE = ("highpass=f=130,lowpass=f=5200,acompressor=threshold=-22dB:ratio=4:attack=5:release=110:makeup=3,volume=15dB,asoftclip=type=tanh:param=1.5,equalizer=f=2400:t=q:w=1.1:g=4,"
        "vibrato=f=0.7:d=0.06,volume='1-0.45*gt(sin(2.3*t+1)*sin(11.7*t),0.86)':eval=frame,lowpass=f=4800[tape];anoisesrc=color=pink:amplitude=0.055:seed=7:r=24000,highpass=f=900[hiss];[tape][hiss]amix=inputs=2:duration=first:normalize=0")
# Sound track of an old film: narrow, overloaded, beating with the 24 frames, with the crackle of the dust
FILM = ("highpass=f=300,lowpass=f=3700,acompressor=threshold=-24dB:ratio=6:attack=3:release=80:makeup=4,volume=19dB,asoftclip=type=atan:param=1.6,vibrato=f=1.4:d=0.05,tremolo=f=24:d=0.16,"
        "aeval='val(0)+0.75*gt(random(0),0.9994)*(random(1)-0.5)+0.035*(random(2)-0.5)',lowpass=f=4200")
# Loudspeaker on a pole: driven far past what the cone takes, ringing in the metal and coming back from the walls
HORN = ("highpass=f=480,lowpass=f=3300,acompressor=threshold=-26dB:ratio=8:attack=2:release=70:makeup=4,volume=26dB,asoftclip=type=atan:param=2.4,acrusher=bits=6:mix=0.4:samples=2,equalizer=f=1150:t=q:w=3:g=7,equalizer=f=2300:t=q:w=4:g=5,"
        "lowpass=f=3600,aecho=0.8:0.7:95|210|340:0.36|0.22|0.12")
WIRE = "highpass=f=400,lowpass=f=3200,acompressor=threshold=-24dB:ratio=6:attack=3:release=80:makeup=3,volume=18dB,asoftclip=type=atan:param=1.7,acrusher=bits=8:mix=0.2,lowpass=f=3400"


def robot(pitch, hum, dirt, room):
    """Mostly machine: one fixed note in place of the melody of a voice, beaten by the hum of a motor and driven through a small tin speaker. A little of the clean voice stays below, for the words."""
    return (f"rubberband=pitch={pitch},asplit=3[a][b][c];"
            "[a]highpass=f=250,equalizer=f=2600:t=q:w=1:g=5[n];"
            "[b]afftfilt=real='hypot(re,im)*cos(0)':imag='hypot(re,im)*sin(0)':win_size=512:overlap=0.75,highpass=f=180[m];"
            f"[c]highpass=f=260,aeval='val(0)*sin(2*PI*{hum}*t)',aecho=0.7:0.9:6|11|17:0.6|0.45|0.3[t];"
            f"[n][m][t]amix=inputs=3:weights='0.5 1 1.1':normalize=0,volume=19dB,asoftclip=type=atan:param=2,{dirt}highpass=f=220,lowpass=f=4600,"
            f"acompressor=threshold=-20dB:ratio=4:attack=5:release=100:makeup=2{room}")


ROOM = ",aecho=0.85:0.6:29|47|71:0.16|0.11|0.07"
CAST = {
    "IRIS": (21, .98, "gb", TAPE), "FAIRFAX": (25, .95, "gb", "rubberband=pitch=0.94," + TAPE), "TED": (16, .95, "us", "rubberband=pitch=0.93," + TAPE),
    "JASPER": (14, .84, "us", "rubberband=pitch=0.86," + TAPE), "NANCY": (9, 1.0, "us", TAPE), "OPERADOR": (18, 1.0, "us", TAPE), "LOCUTOR": (26, 1.04, "gb", FILM),
    "ALTO-FALANTE": (2, .92, "us", HORN), "RÁDIO RELÓGIO": (22, .95, "gb", WIRE), "LOCUTOR ESPORTIVO": (14, 1.14, "us", WIRE), "DR. FAIRFAX": (25, 1.0, "gb", "rubberband=pitch=0.94," + WIRE),
    "V57": (11, .97, "us", robot(1.06, 46, "acrusher=bits=8:mix=0.25,", ROOM)), "V77": (11, .97, "us", robot(1.04, 52, "acrusher=bits=7:mix=0.4:samples=2,", ROOM)),
    "V89": (11, .80, "us", robot(.84, 34, "acrusher=bits=5:mix=0.5:samples=3,tremolo=f=3.1:d=0.45,", ROOM)), "V40": (11, .90, "us", robot(.99, 42, "acrusher=bits=8:mix=0.35,", ROOM)),
}

# ---- How names and words that the dictionary lacks, or gets wrong here, are said ---------------------------------------------------
SAY = {
    "a": "ɐ", "i": "I", "valdir": "v æ l d ˈ ɪ ɹ", "fairfax": "f ˈ ɛ ɹ f ˌ æ k s", "vaughn": "v ˈ ɔ n",
    "iris": "ˈ I ɹ ɪ s", "ipê": "i p ˈ A", "manacá": "m ˌ æ n ə k ˈ ɑ", "cronotron": "k ɹ ˈ ɑ n ə t ɹ ˌ ɑ n", "tock": "t ˈ ɑ k", "where'd": "w ˈ ɛ ː d",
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


def lines():
    """(voice, English text) of everything that is heard, in the order of the code."""
    read = lambda n: (SRC / n).read_text(encoding="utf-8")
    en = dict(re.findall(r"\{" + STR + r",\s*" + STR + r"\}", read("lang_en.cpp"))); t = lambda s: en.get(s, s).replace('\\"', '"').replace("\\n", " ")
    o, add = [], lambda who, s: o.append((who, t(s)))
    story, films, game, toys, puzzle = (read(n) for n in ("story.hpp", "films.cpp", "game.cpp", "toys.cpp", "puzzle.cpp")); names = "|".join(sorted(CAST, key=len, reverse=True))
    for who, s in re.findall(r"\{\"(" + names + r")\", " + STR + r"\}", story[story.index("TAPES[TP_N] = {"):]): add(who, s)
    for who, s in re.findall(r'"(LOCUTOR|V\.A\.L\.D\.I\.R\.)", ' + STR, films): add("V77" if who[0] == "V" else who, s)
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


def clip(who, s, folder):
    """The finished line, at RATE, in 16 bits."""
    pcm = array.array("h"); raw = 24000
    for p in parts(who, s):
        if p == "buzz": pcm.extend(buzz(raw))
        elif isinstance(p, float): pcm.extend([0] * int(raw * p))
        else: pcm.frombytes(ffmpeg(["-i", str(folder / (key(who, p) + ".wav")), "-af", "silenceremove=1:0:-46dB,areverse,silenceremove=1:0:-46dB,areverse,apad=pad_dur=0.06", "-f", "s16le", "-ac", "1", "-ar", str(raw), "-"]))
    out = array.array("h"); out.frombytes(ffmpeg(["-f", "s16le", "-ar", str(raw), "-ac", "1", "-i", "-", "-filter_complex", f"[0]apad=pad_dur=0.35,{CAST[who][3]},aresample={RATE},areverse,silenceremove=1:0:-50dB,areverse", "-f", "s16le", "-ac", "1", "-"], pcm.tobytes()))
    top = sorted((sum(x * x for x in out[i:i + 800]) / 800 for i in range(0, max(1, len(out) - 800), 800)), reverse=True); loud = (sum(top[:max(1, len(top) // 2)]) / max(1, len(top) // 2)) ** .5
    g = 4600 / max(loud, 1); fade = RATE // 100; n = len(out)
    for i in range(n):
        x = out[i] * g * min(1, i / fade, (n - i) / fade); a = abs(x); out[i] = int(x if a < 20000 else (20000 + 11000 * (1 - 1 / (1 + (a - 20000) / 11000))) * (1 if x > 0 else -1))
    return out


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


def main():
    all_ = lines()
    if "--list" in sys.argv: print("\n".join(f"{w:18} {s}" for w, s in all_)); print(len(all_), "lines"); return
    global LEX, _pack; speak, model = sys.argv[1:3]; WORK.mkdir(parents=True, exist_ok=True); LEX = Lexicon(model); todo = {}
    for who, s in all_:
        for p in parts(who, s):
            if isinstance(p, str) and p != "buzz":
                f = WORK / (key(who, p) + ".wav"); ph = LEX.phonemes(p, CAST[who][2])
                if not f.exists(): todo[f] = f"{CAST[who][0]}\t{CAST[who][1]}\t{f}\t{ph}"
    if LEX.missing: sys.exit("not in the dictionary, add to SAY: " + ", ".join(sorted(LEX.missing)))
    if todo:
        jobs = list(todo.values()); run = lambda k: subprocess.run([speak, model], input="\n".join(jobs[k::3]) + "\n", text=True, stdout=subprocess.DEVNULL).returncode
        with ThreadPoolExecutor(3) as ex:
            if any(ex.map(run, range(min(3, len(jobs))))): sys.exit("some line was not read")
    def pack(l):
        f = WORK / (name(([p if not isinstance(p, str) or p == "buzz" else key(l[0], p) for p in parts(*l)], CAST[l[0]][3])) + ".ima")
        if not f.exists(): p = clip(*l, WORK); f.write_bytes(struct.pack("<I", len(p)) + adpcm(p))
        return f.read_bytes()
    from multiprocessing import get_context
    _pack = pack
    with get_context("fork").Pool(4) as pool: clips = pool.map(_call, all_)
    head, body = b"", b""; at = 12 + 12 * len(all_)
    for (who, s), c in sorted(zip(all_, clips), key=lambda x: fnv(x[0][1])):
        head += struct.pack("<III", fnv(s), at + len(body), struct.unpack("<I", c[:4])[0]); body += c[4:]
    assert len({fnv(s) for _, s in all_}) == len(all_)
    (SRC / "voices.bin").write_bytes(b"FALA" + struct.pack("<II", len(all_), RATE) + head + body)
    print(f"{len(all_)} lines, {len(todo)} read now, {sum(struct.unpack('<I', c[:4])[0] for c in clips) / RATE:.0f} s, {(len(head) + len(body)) / 1e6:.1f} MB")


def _call(l): return _pack(l)


if __name__ == "__main__":
    main()
