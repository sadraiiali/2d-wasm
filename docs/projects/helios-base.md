# helios-base

**Upstream:** https://github.com/helios-base/helios-base  

Sample **2D team** (players, coach, trainer scripts). Wasm build produces a **sample player** that can join a browser-hosted `rcssserver` through the UDP bridge.

## Role in Wasm

- Demonstrates agent code compiled to Wasm.  
- Links **librcsc** Wasm static library.  
- Uses server-recv bridge exports to receive simulation traffic.

## Prerequisites

```bash
make -C librcsc build-wasm
# emsdk at ../../rcssmonitor/emsdk from helios-base/wasm
```

## Build & run (Wasm)

Commands are under `helios-base/wasm/`:

```bash
make -C helios-base/wasm build-wasm
make -C helios-base/wasm run-wasm    # http://127.0.0.1:8769/
make -C helios-base/wasm stop-wasm
make -C helios-base/wasm clean-wasm
```

Artifacts (under `helios-base/build-wasm/`): e.g. `sample_player.js` / `.wasm`, `player.html`, `bridge.js`.

## Layout

| Path | Purpose |
|------|---------|
| `src/player/`, `src/coach/`, … | Team logic |
| `wasm/CMakeLists.txt` | Emscripten player build |
| `wasm/player.html` | Shell calling `initRcssBridge('helios-player')` |

## Live use

Run via [rcss-wasm-hub](rcss-wasm-hub.md) so the player page shares origin with the server.
