'use strict';
// Shared fake Frida process/memory adapter; never opens a real target.
const fs = require('fs'), vm = require('vm');
const retained = JSON.parse(fs.readFileSync(__dirname + '/input-guards.json', 'utf8'));
function fixture(options = {}) {
  const config = JSON.parse(JSON.stringify(retained)); config.imageVerified = !options.unverified;
  if (options.records) config.limits.records = options.records;
  const memory = new Map(), hooks = new Map(), messages = [];
  let attached = 0, detached = 0, timer = null, cleared = 0, now = 100000;
  const base = 0x100000000n, deviceAddress = 0x200000000n, reportAddress = 0x300000000n;
  const put = (address, bytes) => { for (let i = 0; i < bytes.length; ++i) memory.set(BigInt(address) + BigInt(i), bytes[i]); };
  class Pointer {
    constructor(value) { this.value = BigInt(value); }
    add(value) { return new Pointer(this.value + BigInt(value)); }
    sub(value) { return new Pointer(this.value - BigInt(value)); }
    compare(other) { return this.value < other.value ? -1 : this.value > other.value ? 1 : 0; }
    equals(other) { return this.value === other.value; }
    isNull() { return this.value === 0n; }
    toString() { return '0x' + this.value.toString(16); }
    toInt32() { return Number(BigInt.asIntN(32, this.value)); }
    readByteArray(size) {
      return Uint8Array.from(Array.from({length: size}, (_, i) => {
        const value = memory.get(this.value + BigInt(i)); if (value === undefined) throw Error('unmapped fake read'); return value;
      })).buffer;
    }
    readDouble() { return new DataView(this.readByteArray(8)).getFloat64(0, true); }
    readU8() { return new Uint8Array(this.readByteArray(1))[0]; }
    readU32() { return new DataView(this.readByteArray(4)).getUint32(0, true); }
    readS32() { return new DataView(this.readByteArray(4)).getInt32(0, true); }
    readU64() { return new DataView(this.readByteArray(8)).getBigUint64(0, true); }
    readPointer() { return new Pointer(this.readU64()); }
  }
  const header = Buffer.alloc(56);
  header.writeUInt32LE(0xfeedfacf); header.writeUInt32LE(0x100000c, 4); header.writeUInt32LE(1, 16);
  header.writeUInt32LE(24, 20); header.writeUInt32LE(0x1b, 32); header.writeUInt32LE(24, 36);
  Buffer.from(config.uuid, 'hex').copy(header, 40); put(base, header);
  for (const guard of config.guards) put(BigInt(guard.address), Buffer.from(guard.hex, 'hex'));
  if (options.badByte) memory.set(BigInt(config.guards.at(-1).address), 0);
  if (options.badUUID) memory.set(base + 40n, 0);
  const offsets = config.device.offsets;
  const update = (field, value, size = 4) => {
    const bytes = Buffer.alloc(size);
    if (size === 8) bytes.writeBigUInt64LE(BigInt(value)); else bytes.writeInt32LE(value);
    put(deviceAddress + BigInt(offsets[field]), bytes);
  };
  put(deviceAddress, Buffer.alloc(0x400));
  const vptr = Buffer.alloc(8); vptr.writeBigUInt64LE(BigInt(config.device.vptr)); put(deviceAddress, vptr);
  update('vendor', config.device.vendor); update('product', config.device.product); update('hid', 0x400000000n, 8);
  const context = {
    Process: {arch: options.badArch ? 'x64' : 'arm64', pointerSize: 8,
      mainModule: {name: 'Resolve', path: config.path, base: new Pointer(base)},
      findRangeByAddress: () => ({protection: 'r-x', base: new Pointer(base), size: 0x20000000})},
    Interceptor: {attach: (address, hook) => {
      ++attached; if (attached === options.failAttach) throw Error('fake attach failure');
      const guard = config.guards.find(item => BigInt(item.address) === address.value); hooks.set(guard.name, hook);
      return {detach: () => { ++detached; if (options.failDetach) throw Error('fake cleanup failure'); }};
    }},
    send: row => messages.push(JSON.parse(JSON.stringify(row))), Date: {now: () => now},
    setTimeout: fn => {timer = fn; return 1;}, clearTimeout: () => {++cleared;}, rpc: {exports: {}}, recv: () => {}
  };
  const source = 'const OBSERVER_CONFIG=' + JSON.stringify(config) + ';\n' + fs.readFileSync(__dirname + '/observer-core.js', 'utf8') + '\n' + fs.readFileSync(__dirname + '/operation-observer.js', 'utf8') + '\n' + fs.readFileSync(__dirname + '/input-observer.js', 'utf8');
  vm.runInNewContext(source, context);
  const invoke = (name, args, during = () => {}, result = new Pointer(0)) => {
    const hook = hooks.get(name), call = {threadId: 7}; hook.onEnter.call(call, args); during(); hook.onLeave.call(call, result);
  };
  return {context, messages, update, invoke, hooks, put, config, device: new Pointer(deviceAddress),
    report(bytes, candidate = new Pointer(deviceAddress), during) {
      put(reportAddress, bytes); now += 1;
      invoke('report-callback', [candidate, null, null, null, null, new Pointer(reportAddress), new Pointer(bytes.length)], during);
    },
    expire: () => timer(), pointer: value => new Pointer(value),
    get attached() { return attached; }, get detached() { return detached; }, get cleared() { return cleared; }
  };
}
module.exports = {fixture};
