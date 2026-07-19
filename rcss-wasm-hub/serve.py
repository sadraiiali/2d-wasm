#!/usr/bin/env python3
"""Serve rcssmonitor, soccerwindow2, and rcssserver on one origin for tab bridging."""

from __future__ import annotations

import argparse
import functools
import http.server
import os
import socketserver
from pathlib import Path


ROOT = Path(__file__).resolve().parent
BRIDGE = ROOT.parent / "rcss-wasm-bridge" / "bridge.js"
APPS = {
    "/rcssmonitor": ROOT.parent / "rcssmonitor" / "build-wasm",
    "/soccerwindow2": ROOT.parent / "soccerwindow2" / "build-wasm",
    "/rcssserver": ROOT.parent / "rcssserver" / "build-wasm",
    "/helios-base": ROOT.parent / "helios-base" / "build-wasm",
}


class ReusableTCPServer(socketserver.TCPServer):
    allow_reuse_address = True


class HubHandler(http.server.SimpleHTTPRequestHandler):
    extensions_map = {
        **http.server.SimpleHTTPRequestHandler.extensions_map,
        ".wasm": "application/wasm",
        ".js": "application/javascript",
        ".webmanifest": "application/manifest+json",
    }

    def __init__(self, *args, directory: str | None = None, **kwargs):
        super().__init__(*args, directory=str(ROOT), **kwargs)

    def translate_path(self, path: str) -> str:
        clean = path.split("?", 1)[0].split("#", 1)[0]
        if clean == "/bridge.js" or clean.endswith("/bridge.js"):
            return str(BRIDGE)
        if clean in ("", "/"):
            return str(ROOT / "index.html")

        for prefix, build_dir in APPS.items():
            if clean == prefix or clean.startswith(prefix + "/"):
                rel = clean[len(prefix) :].lstrip("/")
                if not rel:
                    rel = "index.html"
                target = (build_dir / rel).resolve()
                build_root = build_dir.resolve()
                if str(target).startswith(str(build_root)) and target.is_file():
                    return str(target)

        fallback = ROOT / clean.lstrip("/")
        if fallback.is_file():
            return str(fallback)
        return str(ROOT / "index.html")

    def end_headers(self) -> None:
        self.send_header("Cache-Control", "no-cache")
        self.send_header("Access-Control-Allow-Origin", "*")
        super().end_headers()

    def log_message(self, fmt: str, *args) -> None:
        print(f"[rcss-hub] {self.address_string()} - {fmt % args}")


def main() -> None:
    parser = argparse.ArgumentParser(description="Serve rcss wasm hub")
    parser.add_argument("--port", type=int, default=8770)
    args = parser.parse_args()

    if not BRIDGE.is_file():
        raise SystemExit(f"Missing bridge.js at {BRIDGE}")

    handler = functools.partial(HubHandler, directory=str(ROOT))
    with ReusableTCPServer(("127.0.0.1", args.port), handler) as httpd:
        print(f"rcss wasm hub at http://127.0.0.1:{args.port}/")
        print("Apps: /rcssserver/  /rcssmonitor/  /soccerwindow2/  /helios-base/")
        try:
            httpd.serve_forever()
        except KeyboardInterrupt:
            print("Stopped.")


if __name__ == "__main__":
    main()