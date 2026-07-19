#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT_DIR="$(cd "$(dirname "$0")" && pwd)/icons"
ICO="$ROOT/icons/rcss.ico"

mkdir -p "$OUT_DIR"

if [ ! -f "$ICO" ]; then
  echo "Missing icon source: $ICO" >&2
  exit 1
fi

convert "$ICO" -background none -resize 192x192 "$OUT_DIR/icon-192.png"
convert "$ICO" -background none -resize 512x512 "$OUT_DIR/icon-512.png"
echo "Generated PWA icons in $OUT_DIR"