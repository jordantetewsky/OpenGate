'use strict';
// Executes only pure code and a fake Frida memory/process adapter. No attachment.
const assert = require('assert'), fs = require('fs'), vm = require('vm');
const core = require('./observer-core');
const retained = JSON.parse(fs.readFileSync(__dirname + '/input-guards.json', 'utf8'));
let checks = 0;
function test(name, run) { run(); ++checks; console.log('PASS ' + name); }
const keys = (...values) => {
  const bytes = Buffer.alloc(13); bytes[0] = 4;
  values.forEach((value, index) => bytes.writeUInt16LE(value, 1 + 2 * index)); return bytes;
};
const wheel = (units, flags = 1, tail = 0) => {
  const bytes = Buffer.alloc(7); bytes[0] = 3; bytes[1] = flags; bytes.writeInt32LE(units, 2); bytes[6] = tail; return bytes;
};
test('all selected IDs and full six-key report decode', () => assert.deepStrictEqual(core.decode(keys(4, 47, 44, 15, 51, 59)), [{id: 4, keys: [4, 47, 44, 15, 51, 59]}]));
test('signed raw wheel units and flags are retained without physical-unit conversion', () => {
  for (const value of [-2147483648, -4096, -1, 0, 1, 2147483647])
    assert.deepStrictEqual(core.decode(wheel(value, 7, 9)), [{id: 3, flags: 7, units: value, tail: 9}]);
});
test('every concatenated wheel packet remains ordered', () => assert.strictEqual(core.decode(Buffer.concat(Array.from({length: 18}, (_, i) => wheel(i)))).length, 18));
test('bounds and unknown reports fail atomically', () => {
  for (const bytes of [[], [4, 4], [77], [...keys(4), 77], Array(129).fill(0)]) assert.strictEqual(core.decode(bytes), null);
});
test('selected edges include release and mixed-report ordering', () => {
  const result = core.selection(core.decode(Buffer.concat([keys(4, 47), wheel(1), keys(44)])), [], [4, 47, 44]);
  assert.deepStrictEqual(result.after, [44]);
  assert.deepStrictEqual(result.edges, [{key: 4, down: true, reportIndex: 0}, {key: 47, down: true, reportIndex: 0},
    {key: 4, down: false, reportIndex: 2}, {key: 47, down: false, reportIndex: 2}, {key: 44, down: true, reportIndex: 2}]);
});
test('record cap is explicit and cleanup is idempotent', () => {
  const rows = []; let cleaned = 0, now = 1000;
  const record = core.recorder({records: 2, callbacks: 10, durationMs: 1000}, row => rows.push(row), () => now, () => {++cleaned; return [];});
  record.record('one'); now += 40; record.record('two'); record.record('discarded'); record.stop('again');
  assert.strictEqual(rows.length, 3); assert.strictEqual(rows[1].epochMs, 1040); assert.strictEqual(rows[1].relativeMs, 40);
  assert.strictEqual(rows[2].truncated, true); assert.strictEqual(rows[2].reason, 'record-limit'); assert.strictEqual(cleaned, 1);
});
test('callback and wall-time bounds terminate recording', () => {
  for (const kind of ['callback', 'duration']) {
    const rows = []; let now = 0;
    const record = core.recorder({records: 20, callbacks: 1, durationMs: 1000}, row => rows.push(row), () => now, () => []);
    assert(record.callback()); if (kind === 'duration') now = 1000;
    assert.strictEqual(record.callback(), false); assert.strictEqual(rows.at(-1).reason, kind + '-limit'); assert(rows.at(-1).truncated);
  }
});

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
  const source = 'const OBSERVER_CONFIG=' + JSON.stringify(config) + ';\n' + fs.readFileSync(__dirname + '/observer-core.js', 'utf8') + '\n' + fs.readFileSync(__dirname + '/input-observer.js', 'utf8');
  vm.runInNewContext(source, context);
  const invoke = (name, args, during = () => {}) => {
    const hook = hooks.get(name), call = {threadId: 7}; hook.onEnter.call(call, args); during(); hook.onLeave.call(call, new Pointer(0));
  };
  return {context, messages, update, invoke, hooks, device: new Pointer(deviceAddress),
    report(bytes, candidate = new Pointer(deviceAddress), during) {
      put(reportAddress, bytes); now += 1;
      invoke('report-callback', [candidate, null, null, null, null, new Pointer(reportAddress), new Pointer(bytes.length)], during);
    },
    expire: () => timer(), pointer: value => new Pointer(value),
    get attached() { return attached; }, get detached() { return detached; }, get cleared() { return cleared; }
  };
}
test('all guards checked before any attachment', () => {
  for (const option of ['badByte', 'badUUID', 'badArch', 'unverified']) {
    const f = fixture({[option]: true}); assert.strictEqual(f.attached, 0); assert(f.messages.at(-1).truncated);
  }
});
test('partial attachment failure cleans only acquired listeners', () => {
  const f = fixture({failAttach: 4}); assert.strictEqual(f.attached, 4); assert.strictEqual(f.detached, 3);
});
test('manual and duration cleanup detach exactly once and cancel timeout', () => {
  for (const expiry of [false, true]) {
    const f = fixture(); assert.strictEqual(f.attached, 6);
    if (expiry) f.expire(); else f.context.rpc.exports.stop(); f.context.rpc.exports.stop();
    assert.strictEqual(f.detached, 6); assert.strictEqual(f.cleared, 1); assert.strictEqual(f.messages.at(-1).truncated, expiry);
  }
});
test('cleanup failures remain explicitly reported', () => {
  const f = fixture({failDetach: true}); f.context.rpc.exports.stop(); assert.strictEqual(f.messages.at(-1).cleanupErrors.length, 6);
});
test('selected identity starts at selected key and records every wheel beyond old sample cap', () => {
  const f = fixture(); f.report(keys(51)); f.report(wheel(4096));
  assert.strictEqual(f.messages.filter(row => row.kind === 'report').length, 0);
  f.report(keys(4, 47, 44));
  for (let i = 0; i < 40; ++i) f.report(wheel(i - 20, i % 8));
  f.report(keys()); f.report(wheel(-12, 3));
  const reports = f.messages.filter(row => row.kind === 'report');
  assert.strictEqual(reports.length, 43); assert.deepStrictEqual(reports.at(-1).selectedHeldAfter, []);
  assert.strictEqual(reports.at(-1).reports[0].units, -12);
  assert.strictEqual(reports.filter(row => row.reports.some(item => item.id === 3)).length, 41);
  assert.strictEqual(reports.find(row => row.edges.length === 3).selectedHeldAfter.length, 3);
  assert(reports.every(row => Number.isInteger(row.epochMs) && Number.isInteger(row.relativeMs)));
  f.context.rpc.exports.stop();
});
test('release and held helper capture requested state and native before/after fields', () => {
  const f = fixture(); f.report(keys(47));
  f.invoke('held-state-helper', [f.device, f.pointer(8), f.pointer(47)], () => {f.update('heldKind', 8); f.update('heldOwner', 47);});
  const held = f.messages.find(row => row.kind === 'held-transition-return');
  assert.strictEqual(held.deviceBefore.heldKind, 0); assert.strictEqual(held.deviceAfter.heldKind, 8); assert.strictEqual(held.deviceAfter.heldOwner, 47);
  f.invoke('native-release', [f.device, f.pointer(47)], () => {f.update('heldKind', 0); f.update('heldOwner', 0);});
  const released = f.messages.find(row => row.kind === 'release-return'); assert.strictEqual(released.deviceBefore.heldKind, 8); assert.strictEqual(released.deviceAfter.heldOwner, 0);
  f.context.rpc.exports.stop();
});
test('foreign device cannot replace selected HID', () => {
  const f = fixture(); f.report(keys(44)); f.report(keys(4), f.pointer(0x55550000));
  assert.strictEqual(f.messages.filter(row => row.kind === 'device-selected').length, 1);
  assert.strictEqual(f.messages.filter(row => row.kind === 'report').length, 1);
  f.context.rpc.exports.stop(); assert.strictEqual(f.messages.find(row => row.kind === 'coverage').foreignCallbacks, 1);
});
test('identity change, decoder error and destruction stop with explicit partial coverage', () => {
  for (const kind of ['identity', 'decoder', 'destructor']) {
    const f = fixture(); f.report(keys(4));
    if (kind === 'identity') {f.update('hid', 0x77770000, 8); f.report(wheel(1));}
    if (kind === 'decoder') f.report(Buffer.from([99]));
    if (kind === 'destructor') f.invoke('device-destructor-a', [f.device]);
    assert.strictEqual(f.detached, 6); assert(f.messages.at(-1).truncated);
    const count = f.messages.length; f.report(wheel(1)); assert.strictEqual(f.messages.length, count);
  }
});
test('full adapter budget stops rather than silently sampling wheel reports', () => {
  const f = fixture({records: 8}); f.report(keys(4));
  for (let i = 0; i < 20; ++i) f.report(wheel(i));
  assert.strictEqual(f.messages.at(-1).reason, 'record-limit'); assert(f.messages.at(-1).truncated); assert.strictEqual(f.detached, 6);
});
console.log(`PASS ${checks} offline checks; no Frida session or Resolve process access`);
