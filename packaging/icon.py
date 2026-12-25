#!/usr/bin/env python3
"""Makes the game's icon from photographs of the Chrono-Tin, the same model the player holds, and writes it in every format.

Take the photographs with the game itself, from the project's folder, and then cut them:
    ./cronolata --tamanho 2048 2048 --teste packaging/icon.txt --saida /tmp
    python3 packaging/icon.py /tmp          (without a folder, it uses the photographs kept in packaging/)
Needs ImageMagick. Run packaging/art.py afterwards: the installer's pictures use the icon.
"""
import pathlib
import subprocess
import sys
import tempfile

HERE = pathlib.Path(__file__).resolve().parent
SRC = HERE.parent / "src"
LARGE, SMALL = HERE / "photo.png", HERE / "photo-small.png"


def magick(*a):
    subprocess.run(["magick", *map(str, a)], check=True)


def cut(size, out):
    sharp = ["-unsharp", "0x.6+.7+0"] if size <= 64 else []
    magick(SMALL if size <= 48 else LARGE, "-filter", "Lanczos", "-resize", f"{size}x{size}", *sharp, "-strip", out)


def main():
    if len(sys.argv) > 1:
        for name, size, out in (("01_grande.png", 1024, LARGE), ("02_pequena.png", 512, SMALL)):
            magick(pathlib.Path(sys.argv[1], name), "-filter", "Lanczos", "-resize", f"{size}x{size}", "-strip", out)
    with tempfile.TemporaryDirectory() as t:
        files = [pathlib.Path(t, f"{s}.png") for s in (16, 20, 24, 32, 40, 48, 64, 128, 256)]
        for f in files:
            cut(int(f.stem), f)
        magick(*files, HERE / "cronolata.ico")
        data = pathlib.Path(t, "64.png").read_bytes()
    cut(512, HERE / "cronolata.png")
    # The Discord profile: a filled square, as it cuts the corners itself
    magick("-size", "1024x1024", "radial-gradient:#3a5546-#0e1714", "(", LARGE, "-resize", "980x980", ")", "-gravity", "center", "-composite", "-depth", "8", "-strip", HERE / "discord.png")
    rows = "\n".join("    " + " ".join(f"{b}," for b in data[i : i + 32]) for i in range(0, len(data), 32))
    (SRC / "app_icon.hpp").write_text(
        "// The window's icon, a 64-pixel PNG. Written by packaging/icon.py: do not edit by hand.\n#pragma once\n"
        f"inline constexpr unsigned char APP_ICON[] = {{\n{rows}\n}};\n"
    )


if __name__ == "__main__":
    main()
