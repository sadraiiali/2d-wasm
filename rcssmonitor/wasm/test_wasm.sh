#!/usr/bin/env bash
set -euo pipefail

PORT="${1:-8766}"
BASE="http://127.0.0.1:${PORT}"

check() {
  local path="$1"
  curl -fsS "${BASE}/${path}" -o /dev/null
  echo "ok: ${path}"
}

check index.html
check manifest.webmanifest
check service-worker.js
check icons/icon-192.png
check icons/icon-512.png
check qtloader.js
check rcssmonitor.js
check rcssmonitor.wasm

echo "All Qt wasm assets are reachable at ${BASE}/"