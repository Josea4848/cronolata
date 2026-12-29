#!/usr/bin/env python3
"""Films and cuts the trailer: the automatic player moves the camera, ffmpeg cuts and writes, and music.cpp makes the sound.

Usage: python3 tools/trailer/make.py OUT.mp4 [WORK_FOLDER] [--film NAME ...]

Needs the built game (./cronolata), a C++ compiler, SDL 3, ffmpeg and the Noto Sans font. The cuts are counted in beats, in SHOTS, and have to add up to the parts of music.cpp.
Nothing here opens a window. --film films only those shots again; the others are taken from the work folder.
"""
import os
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
BEAT, FPS, W, H = 60 / 104, 60, 1920, 1080
FONT = "/usr/share/fonts/noto/NotoSans-%s.ttf"
SETUP = """novo
idioma en
estado hints 7 device 1 cart77 2 cart40 2 labOpen 1 dirOpen 1 ofiOpen 1 coreOpen 1 muda 2 jumps 9
filtro 1
ajuste shadow 2 refl 1 ao 1 light 2 aa 2 detail 2 tex 2 glow 2 grain 0
limpo 1
"""
FACADE, LOBBY = "0 1.5 24 0 5 60  0 1.6 20.2 0 7 60", "-1 1.6 4.8 -60 -2 62  -2.6 1.6 3.9 -62 -2 62"


def rail(year, path, beats, soft=0):
    """The camera gliding from one place to another, with a little to spare at the end."""
    first = " ".join(path.split()[:6])
    return f"trilho {year} {first} {first} 0\ngravar @\ntrilho {year} {path} {beats * BEAT + .1:.3f} {soft}\n"


# name: (beats on the screen, seconds skipped at the start, what the automatic player does; gravar @ starts filming)
SHOTS = {
    "road": (4, 1.35, "gravar @\nfilme 4\nesperar 3.9\n"),
    "gate": (4, 4.05, "gravar @\nfilme 4\nesperar 6.6\n"),
    "ruin": (4, 0, rail(2089, "-14 1.7 1 80 0 62  -12 1.65 1 82 0 62", 4)),
    "tin": (4, 0, "camera 2089 -1 0 4.8 -60 -2\nesperar 1\ngravar @\nesperar .1\nerguer\nesperar .25\nroda -1\nesperar .28\nroda 1\nesperar .34\nlata 240 220 clique\nesperar 1\n"),
    "facade57": (4, 0, rail(1957, FACADE, 4)),
    "lobby57": (4, 0, rail(1957, LOBBY, 4)),
    "office57": (4, 0, rail(1957, "7.2 1.7 -5 52 -2 62  8.5 1.6 -5.9 50 -3 62", 4)),
    "greenhouse57": (4, 0, rail(1957, "16.5 1.5 16.2 -45 4 62  15.2 1.6 15.4 -40 5 62", 4)),
    "facade77": (4, 0, rail(1977, "-3 1.2 26 20 14 62  -2.2 1.2 23.8 17 14 62", 4)),
    "lobby77": (4, 0, rail(1977, "-14 1.7 1 80 0 62  -12 1.65 1 82 0 62", 4)),
    "lab77": (4, 0, rail(1977, "-16.7 1.4 -14.6 138 2 62  -16.0 1.4 -14.9 133 3 62", 4)),
    "core77": (4, 0, rail(1977, "-0.8 1.5 -8.2 0 16 52  -0.4 1.4 -9.3 -1 18 52", 4)),
    "lobby40": (4, 0, rail(2240, LOBBY, 4)),
    "office40": (4, 0, rail(2240, "7.2 1.7 -5 52 2 62  8.5 1.6 -5.9 50 1 62", 4)),
    "plaza40": (4, 0, rail(2240, "-3 1.4 26 20 12 62  -2.2 1.5 23.8 17 12 62", 4)),
    # The same walk in the four eras, cut on every beat
    **{f"walk{y}": (1, i * BEAT, rail(y, FACADE, 4)) for i, y in enumerate((1957, 1977, 2089, 2240))},
    **{f"hall{y}": (1, i * BEAT, rail(y, LOBBY, 4)) for i, y in enumerate((1957, 1977, 2089, 2240))},
    "pot": (2, 0, "camera 1957 7.6 0 7.4 112 -3\nmao muda\nesperar 1.2\ngravar @\nsegurar W 1.4\n"),
    "robot": (2, 0, rail(1957, "1.7 1.5 4.0 33 -8 50  2.0 1.42 3.62 30.6 -8 47", 2)),
    "keypad": (2, 0, "camera 1977 -10.6 0 -14.3 180 -10\nolhar -10.65 1.16 -15.2\nusar painel do lab\nesperar 1\ngravar @\nesperar .2\ntecla Down\nesperar .22\ntecla Down\nesperar .22\ntecla Right\nesperar .22\ntecla Up\nesperar .6\n"),
    "map": (2, 0, "camera 2240 0 0 20 0 4\nerguer 0\nesperar .5\ngravar @\nesperar .15\nroda 1\nesperar .27\nroda 1\nesperar .27\nroda 1\nesperar .6\n"),
    "end": (15, 0, rail(2089, "5 1.7 44 -28 3 58  3.4 1.7 42.2 -26 3 58", 17)),
}


def beat(b):
    return b * BEAT


# (from, to, in beats; what is written; style)
TEXTS = [
    (0.7, 3.3, "They say there was a station here,", "line"), (3.5, 6.2, "and that it stopped the world\u2019s clock.", "line"),
    (8.2, 11.4, "2089", "year"), (6.4, 9.8, "\u201cSwitching on...\u201d", "said"), (11.3, 15.4, "\u201cHang on... where\u2019s it gone?\u201d", "said"),
    (16.2, 20.0, "1957", "year"), (32.2, 36.0, "1977", "year"), (34.6, 40.1, "\u201c...evacuate... I repeat, evacuate...\u201d", "said"), (40.2, 44.7, "\u201c...and someone bring me the speech...\u201d", "said"), (48.2, 52.0, "2240", "year"),
    (60.0, 63.9, "ONE PLACE.", "shout"), (64.0, 67.9, "FOUR ERAS.", "shout"), (68.0, 71.9, "CHANGE THE PAST.", "shout"), (72.0, 75.8, "SOLVE THE FUTURE.", "shout"),
    (76.0, 99, "CRONOLATA", "title"), (77.0, 99, "A time-travel puzzle game", "under"), (80.0, 99, "Free for Windows and Linux", "free"), (82.0, 99, "A game by Josea4848", "by"),
]
STYLES = {  # font, size, color, x, y, seconds to come in, seconds to go
    "line": ("Bold", 50, "0xF4E6C8", "(w-tw)/2", "h-150", .35, .30), "said": ("BoldItalic", 46, "0xF4E6C8", "(w-tw)/2", "h-96", .20, .25), "year": ("Black", 150, "0xF4E6C8", "110", "h-330", .12, .35),
    "shout": ("Black", 140, "0xF4E6C8", "(w-tw)/2", "h-225", .04, .06), "title": ("Black", 230, "0xF4E6C8", "(w-tw)/2", "330", .05, .1), "under": ("Medium", 52, "0xFFC048", "(w-tw)/2", "640", .5, .1),
    "free": ("Bold", 46, "0xF4E6C8", "(w-tw)/2", "800", .5, .1), "by": ("Medium", 34, "0xF4E6C8", "(w-tw)/2", "940", .6, .1),
}


def write(work, k, a, b, text, style):
    font, size, color, x, y, i, o = STYLES[style]
    a, b = beat(a), beat(b)
    f = work / f"text{k}.txt"
    f.write_text(text)
    fade = f"min(1\\,max(0\\,(t-{a:.3f})/{i}))*min(1\\,max(0\\,({b:.3f}-t)/{o}))"
    return f"drawtext=fontfile={FONT % font}:textfile={f}:expansion=none:fontsize={size}:fontcolor={color}:x={x}:y={y}:shadowcolor=black@0.65:shadowx={max(2, size // 40)}:shadowy={max(2, size // 40)}:bordercolor=black@0.55:borderw={2 + size // 60}:alpha='{fade}':enable='between(t,{a:.3f},{b:.3f})'"


def cut(work, out):
    """Trims every shot to whole frames, joins them and writes over them."""
    args, graph, at = [], [], 0.0
    for k, (name, (beats, skip, _)) in enumerate(SHOTS.items()):
        n = round(beat(at + beats) * FPS) - round(beat(at) * FPS)
        at += beats
        args += ["-ss", f"{skip:.3f}", "-i", str(work / f"{name}.mkv")]
        graph.append(f"[{k}:v]trim=end_frame={n},setpts=PTS-STARTPTS,fps={FPS}" + (",boxblur=6:1,format=gbrp,colorchannelmixer=rr=0.36:gg=0.36:bb=0.36,format=yuv444p" if name == "end" else "") + f"[s{k}]")
    total, n = beat(at), len(SHOTS)
    line = [f"drawbox=x=112:y={H - 158}:w=344:h=7:color=0xFFC048:t=fill:enable='between(t,{beat(a) + .15:.3f},{beat(b) - .3:.3f})'" for a, b, _, s in TEXTS if s == "year"]
    line.append(f"drawbox=x=(iw-760)/2:y=604:w=760:h=7:color=0xFFC048:t=fill:enable='gte(t,{beat(76.5):.3f})'")
    graph.append("".join(f"[s{k}]" for k in range(n)) + f"concat=n={n}:v=1:a=0,format=yuv420p," + ",".join(line + [write(work, k, *t) for k, t in enumerate(TEXTS)]) + f",fade=t=in:d=0.8,fade=t=out:st={total - 1.4:.3f}:d=1.4[v]")
    r = subprocess.run(["ffmpeg", "-v", "error", "-y", *args, "-i", str(work / "music.wav"), "-filter_complex", ";".join(graph), "-map", "[v]", "-map", f"{n}:a", "-t", f"{total:.3f}", "-r", str(FPS),
                    "-c:v", "libx264", "-preset", "fast", "-crf", "21", "-pix_fmt", "yuv420p", "-c:a", "aac", "-b:a", "256k", "-ar", "48000", "-af", f"afade=t=out:st={total - 1.4:.3f}:d=1.4", "-movflags", "+faststart", str(out)])
    if r.returncode:
        sys.exit("ffmpeg could not cut the trailer")
    print(f"{out}: {at:g} beats, {total:.1f} s, {out.stat().st_size / 1e6:.0f} MB")


def music(work):
    flags = subprocess.run(["pkg-config", "--cflags", "--libs", "sdl3"], check=True, capture_output=True, text=True).stdout.split()
    subprocess.run(["g++", "-std=c++20", "-O2", "-w", f"-I{ROOT}/src", f'-DVOICES_BIN="{ROOT}/src/voices.bin"', str(ROOT / "tools/trailer/music.cpp"), str(ROOT / "src/speech.cpp"), "-o", str(work / "music"), *flags], check=True)
    subprocess.run([str(work / "music"), str(work / "music.wav")], check=True)


def film(work, name):
    beats, skip, script = SHOTS[name]
    with tempfile.TemporaryDirectory(dir=work) as t:
        pipe, text = Path(t) / "frames", Path(t) / "script.txt"
        os.mkfifo(pipe)
        text.write_text(SETUP + script.replace("@", str(pipe)) + "gravar\n")
        # The game hands the frames over upside down
        enc = subprocess.Popen(["ffmpeg", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{W}x{H}", "-r", str(FPS), "-i", str(pipe),
                                "-vf", "vflip", "-c:v", "libx264", "-preset", "ultrafast", "-crf", "10", "-pix_fmt", "yuv444p", str(work / f"{name}.mkv")])
        env = {k: v for k, v in os.environ.items() if k not in ("DISPLAY", "WAYLAND_DISPLAY")} | {"SDL_AUDIO_DRIVER": "dummy"}
        run = subprocess.run([str(GAME), "--tamanho", str(W), str(H), "--teste", str(text), "--saida", t], cwd=GAME.parent, env=env, capture_output=True, text=True)
        if run.returncode:
            enc.kill()
            return f"{name}: {run.stdout[-600:]}"
        enc.wait()
    return f"{name}: ok" if enc.returncode == 0 else f"{name}: ffmpeg failed"


if __name__ == "__main__":
    args = sys.argv[1:]
    GAME = Path(os.environ.get("CRONOLATA", ROOT / "cronolata")).resolve()
    only = args[args.index("--film") + 1:] if "--film" in args else None
    args = args[:args.index("--film")] if only is not None else args
    out, work = Path(args[0]).resolve(), Path(args[1] if len(args) > 1 else ROOT / "build" / "trailer").resolve()
    work.mkdir(parents=True, exist_ok=True)
    todo = [n for n in SHOTS if (n in only if only is not None else not (work / f"{n}.mkv").exists())]
    with ThreadPoolExecutor(3) as pool:
        for r in pool.map(lambda n: film(work, n), todo):
            print(r, flush=True)
    music(work)
    cut(work, out)
