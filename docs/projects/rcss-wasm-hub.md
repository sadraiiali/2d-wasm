# rcss-wasm-hub

**Local monorepo component.** Same-origin **dashboard** that builds (if needed) and serves multiple Wasm apps so the UDP bridge can connect them.

## Role

- Single origin (default **http://127.0.0.1:8770/**).  
- Serves hub HTML and proxies/static-maps app assets.  
- Triggers builds of monitor, soccerwindow2, server, and helios-base player.

## Run

```bash
make -C rcss-wasm-hub run     # builds dependencies, starts hub
make -C rcss-wasm-hub stop
```

`run` currently builds:

1. `rcssmonitor`  
2. `soccerwindow2`  
3. `rcssserver`  
4. `helios-base/wasm`  

Then starts `serve.py` on port **8770**.

## Layout

| Path | Purpose |
|------|---------|
| `index.html` | Hub UI (panels / tabs for server & viewers) |
| `serve.py` | Static multi-root server for hub + apps |
| `Makefile` | Orchestration |

## Why it exists

Browsers isolate `BroadcastChannel` by origin. Running each app on 8766/8767/8768 alone prevents cross-app UDP emulation. The hub puts them under one host/port tree.

## See also

[Architecture](../architecture.md) · [Bridge](rcss-wasm-bridge.md)
