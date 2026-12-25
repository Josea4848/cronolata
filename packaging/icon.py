#!/usr/bin/env python3
"""Draws the game's icon, the Chrono-Tin seen from the front, and writes it in every format the packages need.

Needs rsvg-convert and ImageMagick. Run it from anywhere: python3 packaging/icon.py
"""
import math
import pathlib
import subprocess
import tempfile

HERE = pathlib.Path(__file__).resolve().parent
SRC = HERE.parent / "src"


def polar(cx, cy, r, deg):
    a = math.radians(deg)
    return cx + r * math.cos(a), cy + r * math.sin(a)


def clock(cx, cy, r, w, head=1.0, hands=True):
    """A clock whose rim is an arrow running counterclockwise, back in time."""
    x0, y0 = polar(cx, cy, r, 184)
    x1, y1 = polar(cx, cy, r, 138)
    h = w * 1.45 * head
    tip = (x0 - h * 0.10, y0 + h * 1.05)
    pts = " ".join(f"{x:.1f},{y:.1f}" for x, y in [tip, (x0 - h, y0 - h * 0.25), (x0 + h, y0 - h * 0.25)])
    s = (
        f'<path d="M{x0:.1f} {y0:.1f}A{r} {r} 0 1 1 {x1:.1f} {y1:.1f}" fill="none" stroke-width="{w}" stroke-linecap="round"/>'
        f'<polygon points="{pts}" stroke-width="{w * .4:.1f}" stroke-linejoin="round"/>'
    )
    if hands:
        s += f'<path d="M{cx} {cy - r * .54:.1f}V{cy}L{cx + r * .38:.1f} {cy + r * .24:.1f}" fill="none" stroke-width="{w * .85:.1f}" stroke-linecap="round" stroke-linejoin="round"/>'
    return s


DEFS = """<defs>
<linearGradient id="tin" x1="0" y1="0" x2=".35" y2="1"><stop offset="0" stop-color="#7f9a72"/><stop offset=".45" stop-color="#5b7656"/><stop offset="1" stop-color="#3b5242"/></linearGradient>
<linearGradient id="rim" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#f3cf7c"/><stop offset=".5" stop-color="#c8923a"/><stop offset="1" stop-color="#7d5420"/></linearGradient>
<linearGradient id="bezel" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#3a4040"/><stop offset="1" stop-color="#15191a"/></linearGradient>
<radialGradient id="crt" cx=".5" cy=".46" r=".72"><stop offset="0" stop-color="#1c8a46"/><stop offset=".55" stop-color="#0c5429"/><stop offset="1" stop-color="#03200f"/></radialGradient>
<radialGradient id="halo" cx=".5" cy=".5" r=".5"><stop offset="0" stop-color="#6dffa0" stop-opacity=".55"/><stop offset="1" stop-color="#6dffa0" stop-opacity="0"/></radialGradient>
<radialGradient id="chrome" cx=".36" cy=".30" r=".85"><stop offset="0" stop-color="#ffffff"/><stop offset=".45" stop-color="#b9c0bf"/><stop offset="1" stop-color="#5d6666"/></radialGradient>
<radialGradient id="knob" cx=".36" cy=".30" r=".9"><stop offset="0" stop-color="#5a6162"/><stop offset="1" stop-color="#141718"/></radialGradient>
<radialGradient id="ball" cx=".35" cy=".30" r=".8"><stop offset="0" stop-color="#ffb199"/><stop offset=".4" stop-color="#e2482f"/><stop offset="1" stop-color="#8a1d12"/></radialGradient>
<radialGradient id="rust" cx=".5" cy=".5" r=".5"><stop offset="0" stop-color="#a5562a" stop-opacity=".85"/><stop offset=".6" stop-color="#8d4a26" stop-opacity=".45"/><stop offset="1" stop-color="#8d4a26" stop-opacity="0"/></radialGradient>
<clipPath id="glass"><rect x="82" y="152" width="256" height="206" rx="30"/></clipPath>
<clipPath id="body"><rect x="32" y="98" width="448" height="376" rx="40"/></clipPath>
</defs>"""


def led(x, y, r, c):
    return f'<circle cx="{x}" cy="{y}" r="{r * 2.1}" fill="{c}" opacity=".22"/><circle cx="{x}" cy="{y}" r="{r}" fill="{c}"/><circle cx="{x - r * .3:.1f}" cy="{y - r * .35:.1f}" r="{r * .35:.1f}" fill="#fff" opacity=".8"/>'


def full():
    """From 48 pixels up: everything the Tin has on its face."""
    rivets = "".join(f'<circle cx="{x}" cy="{y}" r="9" fill="url(#chrome)"/>' for x in (56, 456) for y in (122, 450))
    ribs = "".join(
        f'<path d="M{polar(412, 196, 37, a)[0]:.1f} {polar(412, 196, 37, a)[1]:.1f}L{polar(412, 196, 45, a)[0]:.1f} {polar(412, 196, 45, a)[1]:.1f}" stroke="#0a0c0c" stroke-width="5"/>' for a in range(0, 360, 24)
    )
    vents = "".join(f'<rect x="{252 + i * 18}" y="398" width="9" height="50" rx="4" fill="#1d2a22"/>' for i in range(5))
    scan = "".join(f'<rect x="82" y="{y}" width="256" height="3" fill="#000" opacity=".16"/>' for y in range(154, 358, 8))
    ticks = "".join(
        f'<path d="M{polar(412, 408, 24, a)[0]:.1f} {polar(412, 408, 24, a)[1]:.1f}L{polar(412, 408, 30, a)[0]:.1f} {polar(412, 408, 30, a)[1]:.1f}" stroke="#2b2620" stroke-width="3.5"/>' for a in range(-210, 31, 40)
    )
    return f"""<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 512 512">{DEFS}
<path d="M392 104L434 34" stroke="#59615f" stroke-width="10" stroke-linecap="round"/><path d="M390 102L432 32" stroke="#d5dad8" stroke-width="4" stroke-linecap="round"/><circle cx="435" cy="32" r="17" fill="url(#ball)"/>
<path d="M112 104C122 62 176 58 190 104" fill="none" stroke="#8f2018" stroke-width="13"/><path d="M112 101C122 59 176 55 190 101" fill="none" stroke="#d8402c" stroke-width="7"/>
<path d="M232 104C246 48 330 54 344 104" fill="none" stroke="#1b2c6b" stroke-width="13"/><path d="M232 101C246 45 330 51 344 101" fill="none" stroke="#3f63c9" stroke-width="7"/>
<rect x="26" y="92" width="460" height="388" rx="46" fill="url(#rim)"/><rect x="34" y="100" width="444" height="372" rx="38" fill="#2b2415"/>
<g clip-path="url(#body)"><rect x="38" y="104" width="436" height="364" rx="35" fill="url(#tin)"/><ellipse cx="250" cy="462" rx="130" ry="62" fill="url(#rust)"/><ellipse cx="470" cy="330" rx="54" ry="78" fill="url(#rust)"/><ellipse cx="46" cy="380" rx="46" ry="66" fill="url(#rust)"/><path d="M44 142C44 122 56 110 76 110H436" fill="none" stroke="#c3d8b4" stroke-width="5" opacity=".55" stroke-linecap="round"/></g>
{rivets}
<rect x="60" y="130" width="300" height="250" rx="46" fill="#0b0d0d"/><rect x="64" y="132" width="292" height="244" rx="43" fill="url(#bezel)"/><rect x="76" y="146" width="268" height="218" rx="35" fill="#060908"/>
<g clip-path="url(#glass)"><rect x="82" y="152" width="256" height="206" fill="url(#crt)"/><ellipse cx="210" cy="255" rx="130" ry="112" fill="url(#halo)"/><g stroke="#63ff95" fill="#63ff95" opacity=".28">{clock(212, 256, 72, 28, .72)}</g><g stroke="#c9ffd2" fill="#c9ffd2">{clock(212, 256, 72, 16)}</g>{scan}<path d="M96 210C98 180 112 166 150 164C126 178 110 190 96 210Z" fill="#fff" opacity=".38"/></g>
<circle cx="412" cy="196" r="54" fill="url(#chrome)"/><circle cx="412" cy="196" r="46" fill="url(#knob)"/>{ribs}<circle cx="412" cy="196" r="31" fill="#23282a"/><path d="M412 196L434 168" stroke="#fff6df" stroke-width="10" stroke-linecap="round"/>
{led(412, 278, 11, '#ff7a3a')}{led(412, 311, 11, '#ffd34d')}{led(412, 344, 11, '#7dff9c')}
<circle cx="412" cy="412" r="44" fill="url(#chrome)"/><circle cx="412" cy="412" r="36" fill="#f6ecd2"/>{ticks}<path d="M406 426L424 386" stroke="#c0301f" stroke-width="7" stroke-linecap="round"/><circle cx="407" cy="424" r="6" fill="#2b2620"/>
<rect x="76" y="394" width="152" height="58" rx="6" fill="#5b3d14"/><rect x="78" y="394" width="148" height="54" rx="5" fill="#d29b3f"/><rect x="92" y="406" width="120" height="13" rx="3" fill="#3a2609"/><rect x="104" y="428" width="96" height="7" rx="3" fill="#3a2609" opacity=".75"/>
{vents}</svg>"""


def small(hands):
    """Below 48 pixels: only what still reads, larger and with more contrast. The edges fall on whole pixels at 16 and 32."""
    face = clock(208, 288, 78, 36, .95) if hands else clock(208, 288, 78, 44, .95, False)
    return f"""<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 512 512">{DEFS}
<path d="M392 96L428 44" stroke="#dfe4e2" stroke-width="28" stroke-linecap="round"/><circle cx="432" cy="40" r="38" fill="#e2482f"/>
<rect x="0" y="80" width="512" height="416" rx="72" fill="url(#rim)"/><rect x="32" y="112" width="448" height="352" rx="44" fill="url(#tin)"/>
<rect x="64" y="144" width="288" height="288" rx="40" fill="#04130a"/><rect x="76" y="156" width="264" height="264" rx="30" fill="#0b5c2d"/>
<g stroke="#d6ffdd" fill="#d6ffdd">{face}</g>
<circle cx="416" cy="208" r="48" fill="#151819"/><path d="M416 208L436 178" stroke="#fff6df" stroke-width="22" stroke-linecap="round"/><circle cx="416" cy="312" r="30" fill="#ffb33d"/><circle cx="416" cy="400" r="30" fill="#7dff9c"/></svg>"""


def png(svg, size, out):
    subprocess.run(["rsvg-convert", "-w", str(size), "-h", str(size), "-o", str(out)], input=svg.encode(), check=True)


def main():
    (HERE / "cronolata.svg").write_text(full() + "\n")
    with tempfile.TemporaryDirectory() as t:
        t = pathlib.Path(t)
        sizes = [16, 20, 24, 32, 40, 48, 64, 128, 256]
        for s in sizes:
            png(full() if s >= 48 else small(s > 24), s, t / f"{s}.png")
        subprocess.run(["magick", *[str(t / f"{s}.png") for s in sizes], str(HERE / "cronolata.ico")], check=True)
        png(full(), 256, HERE / "cronolata.png")
        data = (t / "64.png").read_bytes()
    rows = "\n".join("    " + " ".join(f"{b}," for b in data[i : i + 32]) for i in range(0, len(data), 32))
    (SRC / "app_icon.hpp").write_text(
        "// The window's icon, a 64-pixel PNG. Written by packaging/icon.py: do not edit by hand.\n#pragma once\n"
        f"inline constexpr unsigned char APP_ICON[] = {{\n{rows}\n}};\n"
    )


if __name__ == "__main__":
    main()
