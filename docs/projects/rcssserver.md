# rcssserver

**Upstream:** https://github.com/rcsoccersim/rcssserver  

The **simulation server**: advances the game, accepts player/coach connections, emits monitor stream. Wasm build runs the sim in the browser and exposes networking through **rcss-wasm-bridge**.

## Role in Wasm

- Core of **live** browser matches (with monitor + players on the same origin).  
- No Qt: pure Emscripten C++ + HTML control shell.  
- Socket APIs are intercepted/implemented via `wasm_socket_bridge` and JS `bridge.js`.

## Prerequisites

- Emscripten via `../rcssmonitor/emsdk` (3.1.56).  
- Boost headers (via librcsc `deps/boost` helper).

## Build & run (Wasm)

```bash
make -C rcssserver build-wasm
make -C rcssserver run-wasm      # http://127.0.0.1:8768/
make -C rcssserver stop-wasm
make -C rcssserver clean-wasm
```

Artifacts: `rcssserver/build-wasm/rcssserver.js` + `.wasm`, plus copied `index.html` and `bridge.js`.

## Layout

| Path | Purpose |
|------|---------|
| `src/`, `rcss/` | Server sources |
| `wasm/` | Compat headers, FS init, HTML, cmake snippets |
| `Makefile` | emcmake build + local server |

## Live use

Prefer the hub so server + monitor + players share origin:

```bash
make -C rcss-wasm-hub run   # http://127.0.0.1:8770/
```

See [../architecture.md](../architecture.md) and [rcss-wasm-bridge.md](rcss-wasm-bridge.md).
