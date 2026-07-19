#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT_DIR="$(cd "$(dirname "$0")" && pwd)/icons"
PNG="$ROOT/xpm/soccerwindow2.png"

mkdir -p "$OUT_DIR"

if [ ! -f "$PNG" ]; then
  echo "Missing icon source: $PNG" >&2
  exit 1
fi

if command -v magick >/dev/null 2>&1; then
  magick "$PNG" -background none -resize 192x192 "$OUT_DIR/icon-192.png"
  magick "$PNG" -background none -resize 512x512 "$OUT_DIR/icon-512.png"
else
  convert "$PNG" -background none -resize 192x192 "$OUT_DIR/icon-192.png"
  convert "$PNG" -background none -resize 512x512 "$OUT_DIR/icon-512.png"
fi

echo "Generated PWA icons in $OUT_DIR"