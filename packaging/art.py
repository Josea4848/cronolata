#!/usr/bin/env python3
"""Draws the pictures of the Windows installer and the download buttons of the README.

Needs rsvg-convert, ImageMagick and the Noto Sans font. The installer's side picture starts from an in-game photograph,
taken by the automatic player with --tamanho 1068 2044 and the script line
    retrato 1977 0 3.2 -12.2 7.2 0 -6 62 nucleo77
Usage: python3 packaging/art.py [photograph.png]     (without a photograph, only the rest is redrawn)
"""
import base64
import math
import pathlib
import subprocess
import sys

HERE = pathlib.Path(__file__).resolve().parent
WIN = HERE / "windows"
IMG = HERE.parent / "imagens"

FONT = "font-family='Noto Sans'"


def render(svg, w, h, out):
    subprocess.run(["rsvg-convert", "--unlimited", "-w", str(w), "-h", str(h), "-o", str(out)], input=svg.encode(), check=True)


def side(photo):
    """164:314, on the left of the first and last pages."""
    jpg = subprocess.run(["magick", photo, "-resize", "1068x2044^", "-gravity", "center", "-extent", "1068x2044", "-quality", "95", "jpg:-"], capture_output=True, check=True).stdout
    data = base64.b64encode(jpg).decode()
    years = "".join(
        f"<text x='{67 + i * 133.5:.1f}' y='962' {FONT} font-weight='700' font-size='30' fill='{'#ffc24d' if y == 1977 else '#f6ecd2'}' text-anchor='middle' opacity='{1 if y == 1977 else .72}'>{y}</text>"
        for i, y in enumerate((1957, 1977, 2089, 2240))
    )
    render(
        f"""<svg xmlns='http://www.w3.org/2000/svg' xmlns:xlink='http://www.w3.org/1999/xlink' viewBox='0 0 534 1022'>
<defs><linearGradient id='t' x1='0' y1='0' x2='0' y2='1'><stop offset='0' stop-color='#07100c' stop-opacity='.94'/><stop offset='.6' stop-color='#07100c' stop-opacity='.72'/><stop offset='1' stop-color='#07100c' stop-opacity='0'/></linearGradient>
<linearGradient id='b' x1='0' y1='0' x2='0' y2='1'><stop offset='0' stop-color='#07100c' stop-opacity='0'/><stop offset='.6' stop-color='#07100c' stop-opacity='.80'/><stop offset='1' stop-color='#07100c' stop-opacity='.95'/></linearGradient></defs>
<image xlink:href='data:image/jpeg;base64,{data}' width='534' height='1022'/>
<rect width='534' height='330' fill='url(#t)'/><rect y='800' width='534' height='222' fill='url(#b)'/>
<text x='270' y='119' {FONT} font-weight='900' font-size='75' fill='#07100c' text-anchor='middle'>CRONOLATA</text>
<text x='267' y='115' {FONT} font-weight='900' font-size='75' fill='#f6ecd2' text-anchor='middle'>CRONOLATA</text>
<rect x='37' y='138' width='300' height='6' fill='#ffc24d'/>{years}<rect x='141' y='976' width='119' height='5' fill='#ffc24d'/></svg>""",
        534, 1022, WIN / "side.png",
    )


def rings(cx, cy):
    """The three rings of the Cronotron, stopped out of line."""
    out = ""
    for r, start, gap in ((180, 300, 34), (122, 120, 46), (66, 215, 66)):
        a, b = math.radians(start), math.radians(start + 360 - gap)
        out += f"<path d='M{cx + r * math.cos(a):.1f} {cy + r * math.sin(a):.1f}A{r} {r} 0 1 1 {cx + r * math.cos(b):.1f} {cy + r * math.sin(b):.1f}' fill='none' stroke-width='26' stroke-linecap='round'/>"
    return out + f"<circle cx='{cx}' cy='{cy}' r='22' stroke='none'/>"


def back():
    """497:360, behind the text of every page: it must stay almost invisible."""
    render(
        f"""<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 994 720'><defs><linearGradient id='g' x1='0' y1='0' x2='.6' y2='1'><stop offset='0' stop-color='#1d2c24'/><stop offset='1' stop-color='#0f1814'/></linearGradient></defs>
<rect width='994' height='720' fill='url(#g)'/><g stroke='#7dffa4' fill='#7dffa4' opacity='.045'>{rings(770, 480)}</g></svg>""",
        994, 720, WIN / "back.png",
    )


WINDOWS = "".join(f"<rect x='{x}' y='{y}' width='21' height='21' rx='1.5' fill='#4cc2ff'/>" for x in (0, 23.5) for y in (0, 23.5))
# A penguin of our own, in the pose everybody knows
LINUX = """<ellipse cx='23' cy='27.5' rx='16.5' ry='18' fill='#14181a'/><ellipse cx='23' cy='11.5' rx='9.6' ry='11.2' fill='#14181a'/><path d='M8 21C2 27 0 34 3 37C6 36 9 31 10 27ZM38 21C44 27 46 34 43 37C40 36 37 31 36 27Z' fill='#14181a'/>
<ellipse cx='23' cy='30' rx='11.2' ry='13.4' fill='#f7f4ea'/><path d='M16 10.5C16 6.5 22 6 23 10C24 6 30 6.500 30 10.500C30 15 27 17.500 23 17.500C19 17.500 16 15 16 10.500Z' fill='#f7f4ea'/><circle cx='20' cy='10.600' r='1.900' fill='#14181a'/><circle cx='26' cy='10.600' r='1.900' fill='#14181a'/>
<path d='M17.600 14.600C19 12.800 27 12.800 28.400 14.600C27.500 17.800 25 19.200 23 19.200C21 19.200 18.500 17.800 17.600 14.600Z' fill='#ffb52e'/><path d='M5.500 43C5.500 39.500 11 36.500 14.500 38.500C17.500 40.200 19.500 43.500 18 45.500C16 47.500 5.500 46.500 5.500 43ZM40.500 43C40.500 39.500 35 36.500 31.500 38.500C28.500 40.200 26.500 43.500 28 45.500C30 47.500 40.500 46.500 40.500 43Z' fill='#ffb52e'/>"""


def button(name, logo, system, kind):
    render(
        f"""<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 326 76'><defs><linearGradient id='g' x1='0' y1='0' x2='0' y2='1'><stop offset='0' stop-color='#2c4436'/><stop offset='1' stop-color='#18261e'/></linearGradient></defs>
<rect x='1.5' y='1.5' width='323' height='73' rx='13' fill='url(#g)' stroke='#d9a441' stroke-width='3'/>
<rect x='12' y='11' width='54' height='54' rx='9' fill='#f3ead2'/><g transform='translate({'17' if logo is WINDOWS else '16'} {'16' if logo is WINDOWS else '14.5'}) scale({'.985' if logo is WINDOWS else '1'})'>{logo.replace('#4cc2ff', '#0a78d4')}</g>
<text x='79' y='35' {FONT} font-weight='800' font-size='19.500' fill='#f6ecd2'>Download for {system}</text><text x='79' y='56' {FONT} font-weight='500' font-size='13.500' fill='#ffc24d'>{kind}</text></svg>""",
        978, 228, IMG / name,
    )


if __name__ == "__main__":
    if len(sys.argv) > 1:
        side(sys.argv[1])
    back()
    subprocess.run(["magick", str(HERE / "photo.png"), "-filter", "Lanczos", "-resize", "150x150", "-background", "none", "-gravity", "center", "-extent", "176x176", "-strip", str(WIN / "small.png")], check=True)  # room at the corner of the window
    button("baixar-windows.png", WINDOWS, "Windows", "Installer · Windows 10 and 11, 64-bit")
    button("baixar-linux.png", LINUX, "Linux", "AppImage · 64-bit, no install")
