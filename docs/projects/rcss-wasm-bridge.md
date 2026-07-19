# rcss-wasm-bridge

**Local monorepo component** (not an upstream RoboCup package).

Provides the **cross-tab UDP emulation** that lets Wasm-built server, monitors, and players communicate in the browser.

## Contents

| File | Language | Role |
|------|----------|------|
| `bridge.js` | JavaScript | `BroadcastChannel` relay, port allocation, `initRcssBridge(app)` |
| `wasm_socket_bridge.*` | C++ | Server-oriented socket facade + `rcss_bridge_server_recv` |
| `wasm_udp_bridge.*` | C++ | Monitor/client peer queues + `rcss_bridge_monitor_recv` |

## How apps use it

1. **Compile** the C++ bridge sources into each networked Wasm binary (server, monitor stubs, players).  
2. **Copy** `bridge.js` next to the app’s `index.html` at package time (Makefiles do this).  
3. **Call** `initRcssBridge('<app-name>')` before or while the module loads.  
4. Host all participants on the **same origin** (see hub).

App names used in shells include: `server`, `rcssmonitor`, `soccerwindow2`, `helios-player`.

## Channel protocol (conceptual)

Messages over `BroadcastChannel('rcss-sim-udp')` include types such as:

- `hello` — peer presence  
- `register` — bind local port / role (server port or monitor peer)  
- `send` — datagram payload + source/dest ports  
- unregister / cleanup when peers leave  

JS copies bytes into Wasm heap and invokes the matching `_rcss_bridge_*_recv` export.

## No separate build

There is no standalone binary for the bridge. It is **source + JS** consumed by other packages’ Wasm link/copy steps.

## See also

[Architecture](../architecture.md) · [Hub](rcss-wasm-hub.md)
