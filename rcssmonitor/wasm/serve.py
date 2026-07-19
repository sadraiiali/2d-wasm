#!/usr/bin/env python3
"""Serve the wasm build with correct MIME types."""

from __future__ import annotations

import argparse
import functools
import http.server
import os
import socket
import socketserver


class ReusableTCPServer(socketserver.TCPServer):
    allow_reuse_address = True


class WasmHandler(http.server.SimpleHTTPRequestHandler):
    extensions_map = {
        **http.server.SimpleHTTPRequestHandler.extensions_map,
        ".wasm": "application/wasm",
        ".js": "application/javascript",
        ".webmanifest": "application/manifest+json",
    }

    def end_headers(self) -> None:
        if self.path.endswith("service-worker.js"):
            self.send_header("Service-Worker-Allowed", "/")
        path = self.path.split("?", 1)[0]
        if path.endswith((".js", ".wasm", ".html", ".webmanifest")) or path.endswith(
            "service-worker.js"
        ):
            self.send_header("Cache-Control", "no-cache, no-store, must-revalidate")
            self.send_header("Pragma", "no-cache")
            self.send_header("Expires", "0")
        elif path.endswith(".png"):
            self.send_header("Cache-Control", "public, max-age=3600")
        else:
            self.send_header("Cache-Control", "no-cache")
        self.send_header("Access-Control-Allow-Origin", "*")
        super().end_headers()

    def log_message(self, format: str, *args) -> None:
        print(f"[rcssmonitor-wasm] {self.address_string()} - {format % args}")


def main() -> None:
    parser = argparse.ArgumentParser(description="Serve rcssmonitor wasm build")
    parser.add_argument("--port", type=int, default=8765)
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