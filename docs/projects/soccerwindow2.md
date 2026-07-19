# soccerwindow2

**Upstream:** https://github.com/helios-base/soccerwindow2  

Advanced **log player and visual debugger** for RoboCup 2D (formation editor, debug views, labels, …). This tree adds a **Qt for WebAssembly** build linked against **librcsc** Wasm.

## Role in Wasm

- Primary offline log viewer in the browser (local files + URL download).  
- Can use the UDP bridge for live monitor-style use when hosted with the hub.  
- Depends on `librcsc/build-wasm` and Qt Wasm kits installed via rcssmonitor.

## Prerequisites

1. `make -C rcssmonitor install-qt` (emsdk + Qt host/Wasm).  
2. `make -C librcsc build-wasm`.

soccerwindow2’s Makefile expects:

- `../rcssmonitor/emsdk`  
- `../rcssmonitor/qt-host/6.8.3/gcc_64`  
- `../rcssmonitor/qt-wasm/6.8.3/wasm_singlethread`  
- `../librcsc/build-wasm/rcsc/librcsc.a`

## Build & run (Wasm)

```bash
make -C soccerwindow2 build-wasm   # also builds librcsc if needed
make -C soccerwindow2 run-wasm     # http://127.0.0.1:8767/
make -C soccerwindow2 stop-wasm
make -C soccerwindow2 clean-wasm
```

## Layout

| Path | Purpose |
|------|---------|
| `src/model/` | Data model, RCG open, options |
| `src/qt/` | Qt UI (including `open_url_dialog.*`) |
| `wasm/` | Wasm CMake, HTML, stubs, PWA |
| `Makefile` | Qt-cmake driven build + serve |

## Open from URL

Menu: **File → Open from URL…** (`Ctrl+Shift+O`).

- Direct `.rcg` / `.rcg.gz` links  
- **RoboCup 2026** button → GitHub logs API browser  
- **Archive** button → archive.robocup.info  

On Wasm, the dialog is non-modal (`show()`); network I/O is async via Qt Network.

## Related

Architecture: [../architecture.md](../architecture.md)  
librcsc: [librcsc.md](librcsc.md)
