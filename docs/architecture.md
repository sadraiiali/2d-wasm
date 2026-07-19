# Wasm architecture

Native RoboCup 2D tools talk over **UDP** (server ↔ players ↔ monitor). Browsers have no raw UDP sockets for this use case, so this monorepo maps that world onto **WebAssembly + JavaScript** while keeping the C++ simulation and Qt UI logic largely intact.

## High-level picture

```text
┌─────────────────────────────────────────────────────────────────┐
│                         Browser tab(s)                            │
│                                                                   │
│  ┌──────────────┐   BroadcastChannel    ┌──────────────────────┐ │
│  │ rcssserver   │◄──── rcss-sim-udp ───►│ rcssmonitor /        │ │
│  │  .wasm       │                        │ soccerwindow2 .wasm  │ │
│  └──────┬───────┘                        └──────────┬───────────┘ │
│         │ bridge.js                                  │ bridge.js   │
│         │                                            │             │
│  ┌──────▼────────────────────────────────────────────▼───────────┐ │
│  │              rcss-wasm-bridge (JS + C++ glue)                 │ │
│  │  • Emulates bind/sendto/recvfrom across tabs                  │ │
│  │  • injects datagrams into Wasm via exported C entry points    │ │
│  └───────────────────────────────────────────────────────────────┘ │
│                                                                   │
│  Optional: helios-base sample_player.wasm (same channel)          │
└─────────────────────────────────────────────────────────────────┘
```

**Same origin is required** for multi-app play: `BroadcastChannel` only works across documents that share scheme/host/port. The hub (`rcss-wasm-hub`, default port **8770**) serves all apps from one origin so they can talk.

Standalone log replay (open a `.rcg` / `.rcg.gz` file or URL) does **not** need the server or the UDP bridge; only the Qt monitor/player Wasm binary and its assets.

## Layers

### 1. Application C++ (unchanged domain logic)

| Component | Role |
|-----------|------|
| `rcssserver` | Runs the match simulation (play modes, physics, coach language, …) |
| `rcssmonitor` / `soccerwindow2` | Visualize live games or offline game logs |
| `helios-base` | Sample agents (players/coach) that connect as clients |
| `librcsc` | Shared geometry, RCG parsing, player/coach helpers |

Under Wasm these compile with Emscripten (`__EMSCRIPTEN__`). Network-facing code is redirected to the bridge instead of real Berkeley sockets.

### 2. C++ socket/UDP bridge

Located in `rcss-wasm-bridge/`:

| File | Role |
|------|------|
| `wasm_socket_bridge.*` | Server-side style sockets: bind, connect, sendto, inject recv |
| `wasm_udp_bridge.*` | Monitor/client peers: register peer, queue datagrams |

Exported C symbols (examples) are called from JavaScript after a cross-tab message arrives:

- `_rcss_bridge_server_recv` — datagram destined for a server-bound port  
- `_rcss_bridge_monitor_recv` — datagram for a monitor/client peer  

Emscripten link lines export these with `_malloc` / `_free` / `HEAPU8` so JS can copy bytes into Wasm linear memory.

### 3. JavaScript relay (`bridge.js`)

`initRcssBridge(appName)` creates a `BroadcastChannel('rcss-sim-udp')` and:

1. Allocates **ephemeral local ports** (from 50000 upward) for clients.  
2. Tracks well-known **server ports** (6000, 6001, 6002, 6032, …).  
3. On `register` / `send` messages, delivers payloads to the correct Wasm instance via the exported recv functions.  
4. Works across **iframes or separate tabs** as long as origin matches.

Each page loads its own copy of `bridge.js` and its own `.wasm`, but they share the channel name.

### 4. Shell HTML + loaders

| Piece | Role |
|-------|------|
| `index.html` (per app) | Boot UI, theme, service worker (PWA), script tags |
| `qtloader.js` | Qt for WebAssembly module bootstrap (Qt apps only) |
| `*.js` + `*.wasm` | Emscripten/Qt output |
| `serve.py` | Local static server with correct MIME types for `.wasm` |

### 5. Offline log path (no UDP)

For `soccerwindow2` and `rcssmonitor`:

```text
User picks local file  ──or──  Open from URL / archive / GitHub
              │
              ▼
     Bytes in JS / Qt network
              │
              ▼
     openRCG / parseGameLogBytes (C++)
              │
              ▼
     Field painters + log player UI
```

URL downloads use `QNetworkAccessManager` (HTTP/HTTPS). GitHub trees use the Contents API; archive sites use HTML directory listings. No Asyncify: dialogs use non-blocking `open()`/`show()` on Wasm.

## Typical live-sim topology (hub)

```text
                    https://127.0.0.1:8770/   (rcss-wasm-hub)
                    ┌──────────────────────┐
                    │  hub index.html      │
                    │  embeds / routes:    │
                    │   • server           │
                    │   • monitor/player   │
                    │   • sample player    │
                    │  + shared bridge.js  │
                    └──────────┬───────────┘
                               │ same origin
          ┌────────────────────┼────────────────────┐
          ▼                    ▼                    ▼
   rcssserver.wasm      rcssmonitor.wasm     sample_player.wasm
   (sim + bind 6000)    (draw field)         (agent loop)
          │                    │                    │
          └────────────────────┴────────────────────┘
                     BroadcastChannel traffic
```

## Port map (local defaults)

| App | Makefile default HTTP port | Notes |
|-----|----------------------------|--------|
| rcssmonitor | 8766 | Qt Wasm UI |
| soccerwindow2 | 8767 | Qt Wasm UI |
| rcssserver | 8768 | Server UI + sim |
| helios-base player | 8769 | Sample player |
| rcss-wasm-hub | 8770 | Same-origin aggregator |

Simulation UDP-style ports (logical, inside the bridge) still use the traditional RCSS numbers (e.g. **6000** for the server).

## Build dependency graph

```text
                    emsdk (Emscripten)
                           │
           ┌───────────────┼───────────────┐
           ▼               ▼               ▼
       librcsc.a      rcssserver      (Qt host + Qt Wasm)
           │               │               │
           ├───────────────┤               │
           ▼               ▼               ▼
     helios-base      (server)     rcssmonitor
     sample_player                     │
                                       ▼
                                 soccerwindow2
                                   (links librcsc)
```

- **Qt apps** (`rcssmonitor`, `soccerwindow2`) need both **Qt host** tools and **Qt Wasm** kits (installed via `rcssmonitor`’s `make install-qt`).  
- **librcsc** must be built for Wasm before soccerwindow2 / helios-base.  
- **Bridge sources** are compiled into the Wasm binaries that need sockets; **bridge.js** is copied next to each app’s HTML at package time.

## Security and deployment notes

- Serve over **HTTP(S)** (not `file://`); Wasm and ES modules need proper origins and MIME types.  
- Prefer **no-cache** or cache-busting for `.js` / `.wasm` during development so UI and binary stay in sync.  
- Production deploys (e.g. Cloudflare Pages) ship static assets only; multi-app live sim still needs same-origin hosting if using the hub/bridge.  
- Do not commit toolchains (`emsdk/`, `qt-host/`, `qt-wasm/`) or `build-wasm/` / `dist-wasm/` artifacts (see root `.gitignore`).

## Where to read next

- Practical install and build order: [building.md](building.md)  
- Per-package commands: [projects/](projects/)
