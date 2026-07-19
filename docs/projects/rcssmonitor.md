# rcssmonitor

**Upstream:** https://github.com/rcsoccersim/rcssmonitor  

Official **RoboCup Soccer Simulator Monitor**: connect to a live server or play back game log files. This tree adds a **Qt for WebAssembly** build.

## Role in Wasm

- Offline: open `.rcg` / `.rcg.gz` (local file picker or **Open from URL** / archive / GitHub).  
- Online (hub): connect via the UDP bridge to a Wasm `rcssserver`.  
- Hosts the **shared Qt + emsdk install** used by soccerwindow2 (`make install-qt`).

## Prerequisites

```bash
cd rcssmonitor
# emsdk 3.1.56 (see docs/building.md)
make install-qt    # Qt 6.8 host + Wasm singlethread + qt5compat
```

## Build & run (Wasm)

```bash
make -C rcssmonitor build-wasm
make -C rcssmonitor run-wasm     # http://127.0.0.1:8766/
make -C rcssmonitor stop-wasm
make -C rcssmonitor clean-wasm
```

`build-wasm` also copies `rcss-wasm-bridge/bridge.js`, `index.html`, PWA assets, and `qtloader.js` into `build-wasm/`.

Optional: `make -C rcssmonitor test-wasm` (browser smoke tests if configured).

## Layout

| Path | Purpose |
|------|---------|
| `src/` | Qt monitor application |
| `rcss/rcg/` | RCG parsers (shared style with librcsc) |
| `wasm/` | CMake for Emscripten/Qt Wasm, HTML shell, stubs |
| `wasm/monitor_client_stub.cpp` | Wasm substitute for live client pieces |
| `Makefile` | `install-qt`, `build-wasm`, `run-wasm` |

## Features added in this monorepo (viewers)

- **File → Open from URL…** (async dialogs on Wasm; no Asyncify).  
- Browse [archive.robocup.info](https://archive.robocup.info/Soccer/Simulation/2D/) and [RoboCup2026 logs on GitHub](https://github.com/rcsoccersim/RoboCup2026).

## Deploy note

Static hosting can ship `dist-wasm/` (or CI-built equivalent). Do not commit toolchains or large sample logs.
