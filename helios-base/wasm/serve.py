#!/usr/bin/env python3
"""Serve the helios-base wasm build with correct MIME types."""

from __future__ import annotations

import argparse
import functools
import http.server
import os
import socketserver


class ReusableTCPServer(socketserver.TCPServer):
    allow_reuse_address = True


class WasmHandler(http.server.SimpleHTTPRequestHandler):
    extensions_map = {
        **http.server.SimpleHTTPRequestHandler.extensions_map,
        ".wasm": "application/wasm",
        ".js": "application/javascript",
    }

    def end_headers(self) -> None:
        if self.path.endswith((".js", ".wasm")):
            self.send_header("Cache-Control", "public, max-age=3600")
        else:
            self.send_header("Cache-Control", "no-cache")
        self.send_header("Access-Control-Allow-Origin", "*")
        super().end_headers()

    def log_message(self, fmt: str, *args) -> None:
        print(f"[helios-base-wasm] {self.address_string()} - {fmt % args}")


def main() -> None:
    parser = argparse.ArgumentParser(description="Serve helios-base wasm build")
    parser.add_argument("--port", type=int, default=8769)
    parser.add_argument("--directory", default=".")
    args = parser.parse_args()

    os.chdir(args.directory)
    handler = functools.partial(WasmHandler, directory=os.path.abspath(args.directory))

    with ReusableTCPServer(("127.0.0.1", args.port), handler) as httpd:
        print(f"Serving {os.path.abspath(args.directory)} at http://127.0.0.1:{args.port}/")
        try:
            httpd.serve_forever()
        except KeyboardInterrupt:
            print("Server stopped.")


if __name__ == "__main__":
    main()