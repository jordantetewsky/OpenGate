'use strict';
// Executes only pure code and a fake Frida memory/process adapter. No attachment.
const assert = require('assert');
const {fixture} = require('./mock-frida');
const core = require('./observer-core');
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
    const f = fixture(); assert.strictEqual(f.attached, 14);
    if (expiry) f.expire(); else f.context.rpc.exports.stop(); f.context.rpc.exports.stop();
    assert.strictEqual(f.detached, 14); assert.strictEqual(f.cleared, 1); assert.strictEqual(f.messages.at(-1).truncated, expiry);
  }
});
test('cleanup failures remain explicitly reported', () => {
  const f = fixture({failDetach: true}); f.context.rpc.exports.stop(); assert.strictEqual(f.messages.at(-1).cleanupErrors.length, 14);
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
    assert.strictEqual(f.detached, 14); assert(f.messages.at(-1).truncated);
    const count = f.messages.length; f.report(wheel(1)); assert.strictEqual(f.messages.length, count);
  }
});
test('full adapter budget stops rather than silently sampling wheel reports', () => {
  const f = fixture({records: 8}); f.report(keys(4));
  for (let i = 0; i < 20; ++i) f.report(wheel(i));
  assert.strictEqual(f.messages.at(-1).reason, 'record-limit'); assert(f.messages.at(-1).truncated); assert.strictEqual(f.detached, 14);
});
console.log(`PASS ${checks} offline checks; no Frida session or Resolve process access`);
