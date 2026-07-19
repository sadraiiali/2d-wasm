# Building overview

This page is the monorepo “how do I build everything?” entry point. Per-project details live under [projects/](projects/).

## Prerequisites

| Tool | Why |
|------|-----|
| Linux (or compatible) | Scripts and paths assume a Unix-like host |
| CMake ≥ 3.16 + Ninja | Wasm configures use Ninja |
| C++17 compiler (host) | For host-side tools if needed |
| Python 3 | Local static servers (`serve.py`) |
| curl | Sample downloads / health checks |
| **Emscripten 3.1.56** | Expected by the Makefiles in this tree |
| **Qt 6.8.x host + Wasm** | Only for Qt UIs (`rcssmonitor`, `soccerwindow2`) |
| Boost headers | librcsc / server link against Boost headers |

Disk: Qt Wasm + emsdk can take several GB under `rcssmonitor/` when installed locally (gitignored).

## One-time toolchain install

Toolchain install is centered on **`rcssmonitor`**:

```bash
# 1) Emscripten (once)
cd rcssmonitor
git clone https://github.com/emscripten-core/emsdk.git
cd emsdk
./emsdk install 3.1.56
./emsdk activate 3.1.56
cd ..

# 2) Qt host + Qt Wasm via aqt (Makefile target)
make install-qt
```

`make install-qt` installs:

- Host: `rcssmonitor/qt-host/6.8.3/gcc_64`  
- Wasm: `rcssmonitor/qt-wasm/6.8.3/wasm_singlethread`  

Other packages point at `../rcssmonitor/emsdk` (and Qt paths for soccerwindow2).

Activate emsdk in any shell that runs emcmake/qt-cmake manually:

```bash
source rcssmonitor/emsdk/emsdk_env.sh
```

## Recommended build order

```bash
# Library first
make -C librcsc build-wasm

# Server (no Qt)
make -C rcssserver build-wasm

# Qt apps (need install-qt first)
make -C rcssmonitor build-wasm
make -C soccerwindow2 build-wasm

# Sample team player
make -C helios-base/wasm build-wasm

# Optional: build all + open multi-app hub
make -C rcss-wasm-hub run
```

| Order | Package | Output (typical) |
|------:|---------|------------------|
| 1 | `librcsc` | `librcsc/build-wasm/rcsc/librcsc.a` |
| 2 | `rcssserver` | `rcssserver/build-wasm/rcssserver.{js,wasm}` |
| 3 | `rcssmonitor` | `rcssmonitor/build-wasm/rcssmonitor.{js,wasm}` |
| 4 | `soccerwindow2` | `soccerwindow2/build-wasm/soccerwindow2.{js,wasm}` |
| 5 | `helios-base` | `helios-base/build-wasm/sample_player.{js,wasm}` |

## Run individually

| Package | Command | URL |
|---------|---------|-----|
| rcssmonitor | `make -C rcssmonitor run-wasm` | http://127.0.0.1:8766/ |
| soccerwindow2 | `make -C soccerwindow2 run-wasm` | http://127.0.0.1:8767/ |
| rcssserver | `make -C rcssserver run-wasm` | http://127.0.0.1:8768/ |
| helios-base | `make -C helios-base/wasm run-wasm` | http://127.0.0.1:8769/ |
| hub (all) | `make -C rcss-wasm-hub run` | http://127.0.0.1:8770/ |

Stop helpers: `make -C <dir> stop-wasm` (or `make -C rcss-wasm-hub stop`).

## Clean

```bash
make -C librcsc clean-wasm
make -C rcssserver clean-wasm
make -C rcssmonitor clean-wasm
make -C soccerwindow2 clean-wasm
make -C helios-base/wasm clean-wasm
```

## What not to commit

Ignored by design (see root `.gitignore`):

- `**/emsdk/`, `**/qt-host/`, `**/qt-wasm/`  
- `**/build-wasm/`, `**/dist-wasm/`, `**/*.wasm`  
- Secrets, `.wrangler/`, large sample logs  

Build on each machine (or CI) from source.

## Architecture

See [architecture.md](architecture.md) for how Wasm apps, the UDP bridge, and the hub interact.
