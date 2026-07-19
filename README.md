# 2d-wasm

WebAssembly ports and tooling for the **RoboCup Soccer Simulation 2D** stack: log players, monitor, server, and related libraries, runnable in the browser.

This repository is a monorepo that packages upstream RoboCup 2D projects with Wasm/bridge work for in-browser use.

## Projects (original sources)

| Directory | Description | Original project |
|-----------|-------------|------------------|
| `soccerwindow2/` | Visual log player / debugger (Qt) | https://github.com/helios-base/soccerwindow2 |
| `rcssmonitor/` | Official RoboCup Soccer Simulator Monitor | https://github.com/rcsoccersim/rcssmonitor |
| `rcssserver/` | RoboCup Soccer Simulator Server | https://github.com/rcsoccersim/rcssserver |
| `librcsc/` | Core library for 2D agents and tools | https://github.com/helios-base/librcsc |
| `helios-base/` | Sample 2D team (HELIOS base) | https://github.com/helios-base/helios-base |
| `rcss-wasm-bridge/` | Browser ↔ Wasm UDP/socket bridge helpers | (local bridge for Wasm builds) |
| `rcss-wasm-hub/` | Simple hub page for Wasm apps | (local hub) |

Related ecosystem:

- RoboCup Soccer Simulation: https://github.com/rcsoccersim
- RoboCup Soccer Simulation site: https://rcsoccersim.github.io/
- RoboCup: https://www.robocup.org/
- Competition logs (example): https://github.com/rcsoccersim/RoboCup2026
- Historical log archive: https://archive.robocup.info/Soccer/Simulation/2D/

## License

This monorepo (integration, Wasm ports, and modifications published here) is licensed under the **GNU Affero General Public License version 3** (AGPL-3.0).

See the full text in [`LICENSE`](./LICENSE).

> **Note:** There is no separate “AGPL version 2” from the Free Software Foundation. The Affero family used for network software is **AGPL-3.0**, which is what this repository uses.

### Upstream licenses

Individual upstream projects keep their original license terms for their original code (typically GPL or LGPL variants). When combining or distributing, respect both:

- this repository’s AGPL-3.0 terms for the combined Wasm/integration work, and  
- each upstream project’s original license for unmodified upstream code.

See each subdirectory’s `LICENSE`, `COPYING`, or `LISENCE` files where present.

## Building (high level)

Wasm builds generally require:

- Emscripten SDK  
- Qt for WebAssembly (for Qt-based UIs: `soccerwindow2`, `rcssmonitor`)  
- A C++17 toolchain and CMake/Ninja  

Each project may provide a `wasm/` directory and/or `Makefile` targets such as `build-wasm` / `run-wasm`. See per-project READMEs for native install instructions from upstream.

**Do not commit** local toolchains (`emsdk/`, `qt-host/`, `qt-wasm/`), build trees (`build-wasm/`, `dist-wasm/`), or secrets (see root `.gitignore`).

## Contributing

1. Keep personal paths, credentials, and machine-local config out of commits.  
2. Prefer changes that stay portable across machines.  
3. Document upstream links when vendoring or updating third-party trees.

## Disclaimer

RoboCup, team names, and related marks belong to their respective owners. This repository is an independent packaging/port effort and is not an official RoboCup product unless stated by the original project maintainers.
