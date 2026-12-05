#!/usr/bin/env bash
# kvg-ereader.sh – rendert die KVG-Abfahrten (app/widget.html) als Bild
# für einen per USB angeschlossenen PocketBook-eInk-Reader (z. B. 622, 800x600)
# und kopiert es als Standby-Bild auf das Gerät.
#
# Nutzung:
#   kvg-ereader.sh                 einmalig (z. B. per Cron alle 1–2 min)
#   kvg-ereader.sh /pfad/zum/pb    Zielordner festlegen (sonst Auto-Erkennung)
#   kvg-ereader.sh --loop          Dauerschleife, INTERVAL Sekunden Pause
#
# Voraussetzungen: chromium ODER google-chrome, ImageMagick (magick/convert), jq.
# Haltestelle: ~/.config/conky/kvg-stop.conf (STOP=…, NAME=…) wie beim Conky-Widget.
set -euo pipefail
export LC_ALL=C.UTF-8

STOP_FILE="${STOP_FILE:-$HOME/.config/conky/kvg-stop.conf}"
STOP=2387
NAME=Hauptbahnhof
if [ -r "$STOP_FILE" ]; then
    v=$(sed -n 's/^STOP=//p' "$STOP_FILE" | head -1); [ -n "$v" ] && STOP="$v"
    v=$(sed -n 's/^NAME=//p' "$STOP_FILE" | head -1); [ -n "$v" ] && NAME="$v"
fi

WIDTH=600   # PocketBook 622: Display 800x600, Logos werden hochkant 600x800 erwartet
HEIGHT=800
INTERVAL="${INTERVAL:-60}"

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
REPO_DIR=$(dirname "$SCRIPT_DIR")
WIDGET_URL="file://$REPO_DIR/app/widget.html"

OUT_DIR="${OUT_DIR:-$HOME/.cache/conky-kvg}"
mkdir -p "$OUT_DIR"
SHOT="$OUT_DIR/kvg-screenshot.png"
OUT_PNG="$OUT_DIR/kvg-abfahrten.png"

die() { echo "kvg-ereader: $*" >&2; exit 1; }

find_browser() {
    local b
    for b in chromium chromium-browser google-chrome google-chrome-stable; do
        command -v "$b" >/dev/null 2>&1 && { command -v "$b"; return; }
    done
    return 1
}

find_mount() {
    local base m
    for base in "/media/$USER" "/run/media/$USER" /media /run/media; do
        [ -d "$base" ] || continue
        for m in "$base"/*/; do
            [ -d "${m}system" ] && { printf '%s' "${m%/}"; return; }
        done
    done
    return 1
}

render() {
    local browser
    browser=$(find_browser) || die "kein Headless-Browser gefunden (chromium oder google-chrome installieren)"
    command -v magick >/dev/null 2>&1 && MAGICK=magick || MAGICK=convert
    command -v "$MAGICK" >/dev/null 2>&1 || die "ImageMagick nicht gefunden (magick/convert)"
    command -v jq >/dev/null 2>&1 || die "jq nicht gefunden"

    local name_enc
    name_enc=$(jq -rn --arg n "$NAME" '$n | @uri')
    local url="$WIDGET_URL?stop=$STOP&name=$name_enc"

    "$browser" --headless=new --disable-gpu --no-sandbox --hide-scrollbars \
        --force-device-scale-factor=1 --window-size="$WIDTH,$HEIGHT" \
        --default-background-color=FF000000 --virtual-time-budget=10000 \
        --screenshot="$SHOT" "$url" >/dev/null 2>&1 \
        || die "Screenshot fehlgeschlagen ($browser)"

    "$MAGICK" "$SHOT" -colorspace Gray -depth 8 -dither FloydSteinberg -colors 16 "PNG:$OUT_PNG"
}

push_to_reader() {
    local target="$1"
    [ -d "$target/system" ] || die "$target sieht nicht nach einem PocketBook aus (system/ fehlt)"
    local logo_dir="$target/system/logo"
    mkdir -p "$logo_dir"
    "$MAGICK" "$OUT_PNG" -depth 4 "BMP3:$logo_dir/logo.bmp"
    cp "$OUT_PNG" "$target/kvg-abfahrten.png"
    echo "Aktualisiert: $logo_dir/logo.bmp (Standby-Bild) und $target/kvg-abfahrten.png"
}

one_run() {
    local target="${1:-}"
    if [ -z "$target" ]; then
        target="${EREADER_DIR:-}"
    fi
    if [ -z "$target" ]; then
        target=$(find_mount) || die "kein PocketBook gemountet – USB-Verbindung prüfen oder Zielordner als Argument angeben"
    fi
    render
    push_to_reader "$target"
}

if [ "${1:-}" = "--loop" ]; then
    while true; do
        one_run "" || echo "kvg-ereader: Lauf fehlgeschlagen, nächster Versuch in ${INTERVAL}s" >&2
        sleep "$INTERVAL"
    done
else
    one_run "${1:-}"
fi
