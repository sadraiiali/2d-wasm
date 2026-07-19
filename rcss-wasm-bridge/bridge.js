/**
 * Cross-tab UDP relay for rcssserver / rcssmonitor / soccerwindow2 / helios-base wasm builds.
 * Requires all apps on the same origin (use rcss-wasm-hub on port 8770).
 */
(function (global) {
  'use strict';

  const CHANNEL_NAME = 'rcss-sim-udp';
  const SERVER_PORTS = new Set([6000, 6001, 6002, 6032]);
  const PORT_MIN = 50000;

  function usedPorts() {
    if (!globalThis.__rcssUsedPorts) {
      globalThis.__rcssUsedPorts = new Set();
    }
    return globalThis.__rcssUsedPorts;
  }

  function bumpPortMax(port) {
    const next = Math.max(globalThis.__rcssPortMax || (PORT_MIN - 1), port);
    globalThis.__rcssPortMax = next;
    return next;
  }

  function allocateLocalPort() {
    const taken = usedPorts();
    let port = bumpPortMax(globalThis.__rcssPortMax || (PORT_MIN - 1));
    while (taken.has(port)) {
      port += 1;
    }
    taken.add(port);
    bumpPortMax(port);
    return port;
  }

  function releaseLocalPort(port) {
    if (port > 0) {
      usedPorts().delete(port);
    }
  }

  function bytesFromMessage(data) {
    return data instanceof Uint8Array ? data : new Uint8Array(data);
  }

  function resolveWasmModule() {
    if (typeof Module !== 'undefined' && typeof Module._malloc === 'function') {
      return Module;
    }
    if (typeof globalThis.__rcssWasmModule !== 'undefined'
        && typeof globalThis.__rcssWasmModule._malloc === 'function') {
      return globalThis.__rcssWasmModule;
    }
    return null;
  }

  class RcssUdpBridge {
    constructor(options = {}) {
      this.app = options.app || 'unknown';
      this.channel = new BroadcastChannel(CHANNEL_NAME);
      this.channel.onmessage = (event) => this._onMessage(event.data);
      this.monitors = new Map();
      this.clients = new Map();
      this.nextPeerId = 1;
      this.serverPorts = new Set();
      this._post({ type: 'hello', app: this.app, ts: Date.now() });
    }

    _post(msg) {
      this.channel.postMessage(msg);
    }

    _trackRegister(msg) {
      if (!msg || msg.localPort == null) {
        return;
      }
      usedPorts().add(msg.localPort);
      bumpPortMax(msg.localPort);
    }

    _trackUnregister(msg) {
      if (!msg || msg.localPort == null) {
        return;
      }
      releaseLocalPort(msg.localPort);
    }

    _announceLocalRegistrations() {
      for (const [peerId, mon] of this.monitors.entries()) {
        this._post({
          type: 'register',
          role: 'monitor',
          app: this.app,
          peerId,
          localPort: mon.localPort,
          version: mon.version,
        });
      }
      for (const [peerId, client] of this.clients.entries()) {
        this._post({
          type: 'register',
          role: 'client',
          app: this.app,
          peerId,
          localPort: client.localPort,
          fd: client.fd,
        });
      }
    }

    registerMonitor(version) {
      const peerId = this.nextPeerId++;
      const localPort = allocateLocalPort();
      this.monitors.set(peerId, { localPort, version, app: this.app });
      this._post({
        type: 'register',
        role: 'monitor',
        app: this.app,
        peerId,
        localPort,
        version,
      });
      return peerId;
    }

    unregisterMonitor(peerId) {
      const mon = this.monitors.get(peerId);
      if (!mon) {
        return;
      }
      this.monitors.delete(peerId);
      releaseLocalPort(mon.localPort);
      this._post({ type: 'unregister', role: 'monitor', app: this.app, peerId, localPort: mon.localPort });
    }

    registerClient(fd) {
      const peerId = this.nextPeerId++;
      const localPort = allocateLocalPort();
      this.clients.set(peerId, { localPort, fd, app: this.app });
      this._post({
        type: 'register',
        role: 'client',
        app: this.app,
        peerId,
        localPort,
        fd,
      });
      return localPort;
    }

    unregisterClient(localPort) {
      for (const [peerId, client] of this.clients.entries()) {
        if (client.localPort === localPort) {
          this.clients.delete(peerId);
          releaseLocalPort(localPort);
          this._post({ type: 'unregister', role: 'client', app: this.app, peerId, localPort });
          return;
        }
      }
    }

    registerServer() {
      this._post({ type: 'register', role: 'server', app: this.app });
    }

    bindServerPort(port) {
      this.serverPorts.add(port);
      this._post({ type: 'bind', role: 'server', app: this.app, port });
    }

    monitorSend(peerId, dstPort, bytes) {
      const mon = this.monitors.get(peerId);
      if (!mon) {
        return;
      }
      const payload = bytesFromMessage(bytes);
      this._post({
        type: 'udp',
        from: { role: 'monitor', app: this.app, peerId, localPort: mon.localPort },
        to: { role: 'server', port: dstPort, host: '127.0.0.1' },
        data: Array.from(payload),
      });
    }

    clientSend(srcPort, dstPort, bytes) {
      const payload = bytesFromMessage(bytes);
      this._post({
        type: 'udp',
        from: { role: 'client', app: this.app, localPort: srcPort },
        to: { role: 'server', port: dstPort, host: '127.0.0.1' },
        data: Array.from(payload),
      });
    }

    serverSend(srcPort, dstPort, dstHost, bytes) {
      const payload = bytesFromMessage(bytes);
      const effectiveSrc = srcPort > 0 ? srcPort : 6000;
      this._post({
        type: 'udp',
        from: { role: 'server', app: this.app, port: effectiveSrc },
        to: { role: 'peer', port: dstPort, host: dstHost || '127.0.0.1' },
        data: Array.from(payload),
      });
    }

    _modulePtr(wasm, data) {
      const ptr = wasm._malloc(data.length);
      wasm.HEAPU8.set(data, ptr);
      return ptr;
    }

    _deliverServer(port, msg) {
      const wasm = resolveWasmModule();
      if (!wasm || typeof wasm._rcss_bridge_server_recv !== 'function') {
        return;
      }
      const data = bytesFromMessage(msg.data);
      const ptr = this._modulePtr(wasm, data);
      const srcPort = msg.from?.localPort || msg.from?.port || 0;
      wasm._rcss_bridge_server_recv(port, ptr, data.length, srcPort, 0x7f000001);
      wasm._free(ptr);
    }

    _deliverMonitor(peerId, msg) {
      const wasm = resolveWasmModule();
      if (!wasm || typeof wasm._rcss_bridge_monitor_recv !== 'function') {
        console.warn(
          '[rcss-bridge] monitor recv skipped: wasm module not attached yet',
          '(call attachRcssWasmModule after qtLoad)',
        );
        return;
      }
      const data = bytesFromMessage(msg.data);
      const ptr = this._modulePtr(wasm, data);
      const fromPort = msg.from?.port > 0 ? msg.from.port : 6000;
      wasm._rcss_bridge_monitor_recv(peerId, ptr, data.length, fromPort);
      wasm._free(ptr);
    }

    _deliverClient(port, msg) {
      const wasm = resolveWasmModule();
      if (!wasm || typeof wasm._rcss_bridge_server_recv !== 'function') {
        console.warn('[rcss-bridge] agent recv skipped: wasm module not ready');
        return;
      }
      const data = bytesFromMessage(msg.data);
      const ptr = this._modulePtr(wasm, data);
      const srcPort = msg.from?.port > 0 ? msg.from.port : 6000;
      wasm._rcss_bridge_server_recv(port, ptr, data.length, srcPort, 0x7f000001);
      wasm._free(ptr);
    }

    _onMessage(msg) {
      if (!msg) {
        return;
      }

      if (msg.type === 'hello') {
        this._announceLocalRegistrations();
        return;
      }

      if (msg.type === 'register') {
        this._trackRegister(msg);
        if (msg.role === 'server' && msg.port != null) {
          this.serverPorts.add(msg.port);
        }
        return;
      }

      if (msg.type === 'unregister') {
        this._trackUnregister(msg);
        return;
      }

      if (msg.type === 'bind' && msg.role === 'server' && msg.port != null) {
        this.serverPorts.add(msg.port);
        return;
      }

      if (msg.type !== 'udp') {
        return;
      }

      if (this.app === 'server') {
        const port = msg.to?.port;
        if (port != null && (this.serverPorts.has(port) || SERVER_PORTS.has(port))) {
          this._deliverServer(port, msg);
        }
        return;
      }

      if (this.app === 'rcssmonitor' || this.app === 'soccerwindow2') {
        const dstPort = msg.to?.port;
        for (const [peerId, mon] of this.monitors.entries()) {
          if (dstPort === mon.localPort) {
            this._deliverMonitor(peerId, msg);
          }
        }
        return;
      }

      if (this.app === 'helios-player') {
        const dstPort = msg.to?.port;
        for (const [, client] of this.clients.entries()) {
          if (dstPort === client.localPort) {
            this._deliverClient(client.localPort, msg);
          }
        }
      }
    }
  }

  global.RcssUdpBridge = RcssUdpBridge;
  global.initRcssBridge = function initRcssBridge(app) {
    const bridge = new RcssUdpBridge({ app });
    global.rcssBridge = bridge;
    const wasm = resolveWasmModule();
    if (wasm) {
      wasm.rcssBridge = bridge;
    }
    return bridge;
  };

  global.attachRcssWasmModule = function attachRcssWasmModule(wasmModule) {
    if (!wasmModule) {
      console.warn('[rcss-bridge] attachRcssWasmModule called with no module');
      return false;
    }
    globalThis.__rcssWasmModule = wasmModule;
    if (typeof global.rcssBridge !== 'undefined') {
      wasmModule.rcssBridge = global.rcssBridge;
    }
    const hasMonitorRecv = typeof wasmModule._rcss_bridge_monitor_recv === 'function';
    const hasServerRecv = typeof wasmModule._rcss_bridge_server_recv === 'function';
    console.log(
      '[rcss-bridge] wasm module attached',
      { monitorRecv: hasMonitorRecv, serverRecv: hasServerRecv },
    );
    return hasMonitorRecv || hasServerRecv;
  };

  // Qt's qtLoad() returns undefined when app.exec() unwinds (Asyncify).
  // Attach the module as soon as the MODULARIZE entry resolves, before callMain().
  global.wrapQtWasmEntry = function wrapQtWasmEntry(entryFn) {
    return async function wrappedQtEntry(config) {
      const mod = await entryFn(config);
      attachRcssWasmModule(mod);
      return mod;
    };
  };
})(typeof window !== 'undefined' ? window : globalThis);