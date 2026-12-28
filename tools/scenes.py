"""The recordings with people in them: what was read, by which voice, and how the readings become scenes. tools/voices.py uses it.

tools/scenes.json has two parts:
- takes: what was read in one go. cast: the voice it copies (a name in build/voices/cast, one for each person of a conversation, or null for a voice the model makes up from the first cue); frames: the longest the reading may be, when over 1400 (65 s);
  read: the lines, with the cues for the voice in brackets. In a conversation each line begins with who says it.
- scenes: what the player hears. chain, wear and room: the machine that recorded it and the place; bed: what goes on around, in dB; events: [sound, line, seconds from its start, dB];
  lines: the caption (text), the silence before it (gap), where the person stands (at: meters, dB, muffle in Hz) and the stretches of the takes it is made of (cut: [take, from, to], or seconds of silence).
"""
import array
import base64
import json
import math
import subprocess
import urllib.request
import wave
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
WORK, R = ROOT / "build" / "voices", 24000
RATE, JOIN = 16000, .06  # of the finished clips; seconds each clip goes on under the next one, which has to be speech::JOIN in src/speech.hpp
DATA = json.loads((ROOT / "tools" / "scenes.json").read_text(encoding="utf-8"))


def ffmpeg(args, data=None): return subprocess.run(["ffmpeg", "-hide_banner", "-loglevel", "error", "-nostdin", *args], input=data, capture_output=True, check=True).stdout
def sound(raw): a = array.array("h"); a.frombytes(raw); return a
def load(f): return sound(ffmpeg(["-i", str(f), "-f", "s16le", "-ac", "1", "-ar", str(R), "-"]))
def quiet(sec): return array.array("h", bytes(2 * int(max(0, sec) * R)))
def gain(a, db): k = 10 ** (db / 20); return array.array("h", (max(-32767, min(32767, int(x * k))) for x in a))


def loud(a, n=240):
    """How loud a reading is, in dB: its louder third, in hundredths of a second, so that pauses do not count."""
    e = sorted(math.sqrt(sum(x * x for x in a[i:i + n]) / n) for i in range(0, len(a) - n + 1, n)); k = max(1, len(e) // 3); return 20 * math.log10(max(1, math.sqrt(sum(x * x for x in e[-k:]) / k)) / 32768)


def fade(a, i, o):
    n = len(a)
    for k in range(min(i, n // 2)): a[k] = int(a[k] * k / i)
    for k in range(min(o, n // 2)): a[-1 - k] = int(a[-1 - k] * k / o)
    return a


# ---- Reading ----------------------------------------------------------------------------------------------------------------------
def read(name, url, f):
    """Has a take read by llama-server, which has Drama 3 loaded. The voice copies the timbre and also the pace of the recording in cast."""
    t = DATA["takes"][name]; cast = t["cast"]; body = {"seed": t["seed"], "n_predict": t.get("frames", 1400)}  # nothing about sampling: for this model llama.cpp fixes it at the values of the model card and ignores any other
    if isinstance(cast, dict):  # a conversation: the voices go in one after the other, each one with its number
        who = list(cast); a, said = array.array("h"), []
        for i, w in enumerate(who): v = load(WORK / "cast" / f"{cast[w]}.wav"); a += gain(v, -21 - loud(v)) + quiet(.35); said.append(f"<|speaker:{i}|> " + (WORK / "cast" / f"{cast[w]}.txt").read_text().strip())
        ref = WORK / "cast" / f"_{name}.wav"
        with wave.open(str(ref), "wb") as w: w.setparams((1, 2, R, 0, "NONE", "")); w.writeframes(a.tobytes())
        body |= {"speaker_ref_b64": base64.b64encode(ref.read_bytes()).decode(), "speaker_ref_text": "\n".join(said)}; ref.unlink(); text = "\n".join(f"<|speaker:{who.index(w)}|> {s}" for w, s in (x.split(": ", 1) for x in t["read"]))
    else:
        text = "<|speaker:0|> " + " ".join(t["read"])
        if cast: body |= {"speaker_ref_b64": base64.b64encode((WORK / "cast" / f"{cast}.wav").read_bytes()).decode(), "speaker_ref_text": "<|speaker:0|> " + (WORK / "cast" / f"{cast}.txt").read_text().strip()}
    q = urllib.request.Request(url.rstrip("/") + "/tts", json.dumps({"input": text, **body}).encode(), {"Content-Type": "application/json"}); f.write_bytes(urllib.request.urlopen(q, timeout=1800).read())


def missing(): return [n for n in DATA["takes"] if not (WORK / "takes" / f"{n}.wav").exists()]


# ---- Mixing -----------------------------------------------------------------------------------------------------------------------
def build():
    """The two programs that make the sound of the scenes, and the noise of the Crono-Lata travelling, as the game plays it."""
    import os
    for p in ("scene", "travel"): subprocess.run([os.environ.get("CXX", "c++"), "-O2", "-std=c++20", "-o", str(WORK / p), str(ROOT / "tools" / f"{p}.cpp")], check=True)
    (WORK / "travel.raw").write_bytes(ffmpeg(["-f", "s16le", "-ar", "32000", "-ac", "1", "-i", "-", "-f", "s16le", "-ar", str(R), "-ac", "1", "-"], subprocess.run([str(WORK / "travel")], capture_output=True, check=True).stdout))


def mix(s):
    """The whole scene, at R, and where each line begins and ends in it."""
    takes, ref, lines = {}, {}, []
    for l in s["lines"]:
        o = array.array("h")
        for x in l["cut"]:
            if not isinstance(x, list): o += quiet(x - .06); continue
            n, a, b = x
            if n not in takes: takes[n] = load(WORK / "takes" / f"{n}.wav"); ref[n] = loud(takes[n])  # one level for the whole reading: loud stays loud and quiet stays quiet
            o += gain(fade(takes[n][max(0, int((a - .03) * R)):int((b + .03) * R)], 360, 360), -21 - ref[n] + s.get("louder", {}).get(n, 0))
        lines.append(o)
    t, at, end, files = .7, [], [], []; spec = ["room %g %g %g" % tuple(s["room"]), "chain " + s["chain"], "wear %g" % s["wear"], "seed %d" % s["seed"]]
    for k, (l, a) in enumerate(zip(s["lines"], lines)):
        f = WORK / f"_{s['id']}_{k}.raw"; f.write_bytes(a.tobytes()); files.append(f); t += l["gap"]; at.append(t); spec.append("line %s %.3f %s %s %s" % (f, t, *l["at"])); t += len(a) / R; end.append(t)
    spec += [f"bed {b} {x}" for b, x in s["bed"]] + ["ev %s %.3f %s" % ("@" + str(WORK / "travel.raw") if e == "travel" else e, at[k] + x, g) for e, k, x, g in s["events"]] + ["len %.2f" % (t + .9)]
    o = sound(subprocess.run([str(WORK / "scene")], input="\n".join(spec).encode() + b"\n", capture_output=True, check=True).stdout)
    for f in files: f.unlink()
    return o, at, end


def clips(level):
    """{line: (sound at RATE, samples until the voice stops)}. One after the other the clips of a scene are the whole scene, with its silences and what is heard in them. level: how loud the louder half of a scene is."""
    r = {}
    for s in DATA["scenes"]:
        o, at, end = mix(s); a = sound(ffmpeg(["-f", "s16le", "-ar", str(R), "-ac", "1", "-i", "-", "-f", "s16le", "-ar", str(RATE), "-"], o.tobytes())); n = RATE // 20
        top = sorted((sum(x * x for x in a[i:i + n]) / n for i in range(0, len(a) - n, n)), reverse=True); top = top[:len(top) // 2]; a = gain(a, 20 * math.log10(level / math.sqrt(sum(top) / len(top))))
        cut = [at[0] - .25] + [x - min(.25, l["gap"] / 2) for x, l in zip(at[1:], s["lines"][1:])] + [end[-1] + .7]
        for k, l in enumerate(s["lines"]):
            last = k == len(at) - 1; c = a[int(cut[k] * RATE):int((cut[k + 1] + (0 if last else JOIN)) * RATE)]
            r[l["text"]] = fade(c, int((.03 if k else .2) * RATE), int((.45 if last else JOIN) * RATE)), int((end[k] - cut[k]) * RATE)
    return r
