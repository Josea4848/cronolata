#!/bin/bash
# Puts the executable, already built with CRONOLATA_STATIC, into a single file that runs on any recent distribution.
# Usage: packaging/linux/appimage.sh OUTPUT_FOLDER     (downloads the two AppImage tools, with fixed versions)
set -euo pipefail
root=$(cd "$(dirname "$0")/../.." && pwd); mkdir -p "$1"; out=$(cd "$1" && pwd); work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
fetch() { curl -fsSL --retry 3 -o "$3" "$1"; echo "$2  $3" | sha256sum -c --quiet; }
fetch https://github.com/AppImage/appimagetool/releases/download/1.9.1/appimagetool-x86_64.AppImage ed4ce84f0d9caff66f50bcca6ff6f35aae54ce8135408b3fa33abfc3cb384eb0 "$work/appimagetool"
fetch https://github.com/AppImage/type2-runtime/releases/download/20251108/runtime-x86_64 2fca8b443c92510f1483a883f60061ad09b46b978b2631c807cd873a47ec260d "$work/runtime"
chmod +x "$work/appimagetool"; app=$work/Cronolata.AppDir
install -Dm755 "$root/cronolata" "$app/usr/bin/cronolata"
install -Dm644 "$root/packaging/linux/cronolata.desktop" "$app/usr/share/applications/cronolata.desktop"
install -Dm644 "$root/packaging/cronolata.png" "$app/usr/share/icons/hicolor/256x256/apps/cronolata.png"
install -Dm644 "$root/packaging/cronolata.svg" "$app/usr/share/icons/hicolor/scalable/apps/cronolata.svg"
install -Dm644 -t "$app/usr/share/licenses/cronolata" "$root"/licencas/*
ln -s usr/bin/cronolata "$app/AppRun"; ln -s usr/share/applications/cronolata.desktop "$app/cronolata.desktop"; ln -s usr/share/icons/hicolor/256x256/apps/cronolata.png "$app/cronolata.png"; ln -s cronolata.png "$app/.DirIcon"
ARCH=x86_64 "$work/appimagetool" --appimage-extract-and-run --no-appstream --runtime-file "$work/runtime" "$app" "$out/Cronolata-x86_64.AppImage"
