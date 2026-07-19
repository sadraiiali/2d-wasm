# librcsc

**Upstream:** https://github.com/helios-base/librcsc  

Core C++ library for RoboCup Soccer Simulation 2D (geometry, RCG parsing, player/coach helpers, etc.). In this monorepo it is also built as a **static library for Emscripten** and linked into soccerwindow2 and helios-base Wasm targets.

## Role in Wasm

- Provides RCG/log parsing and shared types used by Qt viewers.  
- Linked as `librcsc.a` from `build-wasm/rcsc/`.  
- Does not ship a browser UI by itself.

## Prerequisites

- Emscripten **3.1.56** under `rcssmonitor/emsdk` (shared).  
- Boost headers available (Makefile can symlink `deps/include/boost` → system Boost).

## Build (Wasm)

```bash
# From monorepo root
make -C librcsc build-wasm
```

What it does:

1. Ensures emsdk is present/active.  
2. Prepares Boost include symlink if needed.  
3. `emcmake cmake -G Ninja -S . -B build-wasm -DLIBRCSC_WASM_BUILD=ON`  
4. Builds static `librcsc.a`.

Expected artifact:

```text
librcsc/build-wasm/rcsc/librcsc.a
```

## Clean

```bash
make -C librcsc clean-wasm
```

## Native (upstream)

Upstream still supports classic `./bootstrap && ./configure && make` for desktop development. Prefer the project’s own README for native install prefixes and options.
