#!/bin/sh
# Retakes the screenshots in docs/screenshots/. The app runs offscreen on a
# private session bus, against fake_openrazer.py (a stand-in for the OpenRazer
# daemon with a made-up Basilisk V3 Pro 35K), so no real mouse or setting is
# touched and no real serial number ends up in a picture. The colors follow
# the current Omarchy theme, or THEME_DIR if set.
set -eu

ROOT="$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)"
THEME_DIR="${THEME_DIR:-$HOME/.local/state/omarchy/current}"
OUT="${1:-$ROOT/docs/screenshots}"

mkdir -p "$ROOT/build/screenshots" "$OUT"
cd "$ROOT/build/screenshots"
qmake6 "$ROOT/tools/screenshots/screenshots.pro" >/dev/null
make -j"$(nproc)" >/dev/null

dbus-run-session -- sh -c "
    python3 -I '$ROOT/tools/screenshots/fake_openrazer.py' &
    sleep 1.5
    QT_QPA_PLATFORM=offscreen ./screenshots '$THEME_DIR' '$OUT'
" >/dev/null 2>&1
echo "Screenshots written to $OUT"
