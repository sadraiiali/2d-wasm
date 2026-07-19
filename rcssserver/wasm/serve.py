#!/usr/bin/env python3
"""Serve the rcssserver wasm build with correct MIME types."""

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
        self.send_header("Cache-Control", "no-cache")
        self.send_header("Access-Control-Allow-Origin", "*")
        super().end_headers()

    def log_message(self, format: str, *args) -> None:
        print(f"[rcssserver-wasm] {self.address_string()} - {format % args}")


def main() -> None:
    parser = argparse.ArgumentParser(description="Serve rcssserver wasm build")
    parser.add_argument("--port", type=int, default=8768)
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