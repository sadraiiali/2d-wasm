#!/usr/bin/env node
/**
 * Smoke test: Qt wasm loader assets are present and wasm binary is valid.
 */
const http = require('http');
const fs = require('fs');
const path = require('path');

const PORT = Number(process.env.WASM_PORT || 8766);
const BASE = `http://127.0.0.1:${PORT}`;
const BUILD_DIR = path.resolve(__dirname, '..', 'build-wasm');

function fetch(url) {
  return new Promise((resolve, reject) => {
    http.get(url, (res) => {
      const chunks = [];
      res.on('data', (c) => chunks.push(c));
      res.on('end', () => resolve({ status: res.statusCode, body: Buffer.concat(chunks) }));
    }).on('error', reject);
  });
}

async function main() {
  const wasmRes = await fetch(`${BASE}/rcssmonitor.wasm`);
  if (wasmRes.status !== 200 || wasmRes.body.length < 1024) {
    throw new Error(`Unexpected wasm response: status=${wasmRes.status} size=${wasmRes.body.length}`);
  }

  const jsRes = await fetch(`${BASE}/rcssmonitor.js`);
  if (jsRes.status !== 200 || !jsRes.body.toString().includes('WebAssembly')) {
    throw new Error('rcssmonitor.js does not look like an Emscripten/Qt wasm loader');
  }

  const loaderRes = await fetch(`${BASE}/qtloader.js`);
  if (loaderRes.status !== 200 || !loaderRes.body.toString().includes('qtLoad')) {
    throw new Error('qtloader.js missing or invalid');
  }

  const manifestRes = await fetch(`${BASE}/manifest.webmanifest`);
  if (manifestRes.status !== 200 || !manifestRes.body.toString().includes('rcssmonitor')) {
    throw new Error('manifest.webmanifest missing or invalid');
  }

  const swRes = await fetch(`${BASE}/service-worker.js`);
  if (swRes.status !== 200) {
    throw new Error('service-worker.js missing');
  }

  const localWasm = path.join(BUILD_DIR, 'rcssmonitor.wasm');
  if (fs.existsSync(localWasm)) {
    const magic = fs.readFileSync(localWasm, { encoding: null }).subarray(0, 4);
    if (magic.toString() !== '\0asm') {
      throw new Error('Local rcssmonitor.wasm is not a WebAssembly binary');
    }
  }

  console.log(`OK: Qt wasm bundle ready (${wasmRes.body.length} byte wasm module)`);
}

main().catch((err) => {
  console.error('FAIL:', err.message);
  process.exit(1);
});