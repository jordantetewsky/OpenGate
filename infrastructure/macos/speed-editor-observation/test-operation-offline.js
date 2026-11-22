'use strict';
const assert = require('assert');
const {fixture} = require('./mock-frida');
let checks = 0;
function test(name, run) {run(); ++checks; console.log('PASS ' + name);}
function harness(name = 'move') {
  const f = fixture(), operation = f.config.operations.definitions.find(item => item.name === name);
  const button = Buffer.alloc(13); button[0] = 4; button.writeUInt16LE(operation.rawKey, 1); f.report(button);
  const ownerAddress = 0x500000000n, detectorAddress = 0x500001000n, slotAddress = 0x500002000n, deltaAddress = 0x500003000n;
  for (const address of [ownerAddress, detectorAddress, slotAddress, deltaAddress]) f.put(address, Buffer.alloc(0x400));
  const write = (address, value, type = 'i32') => {
    const bytes = Buffer.alloc(type === 'i32' ? 4 : 8);
    if (type === 'ptr') bytes.writeBigUInt64LE(BigInt(value)); else if (type === 'double') bytes.writeDoubleLE(value); else bytes.writeInt32LE(value);
    f.put(address, bytes);
  };
  write(ownerAddress + BigInt(operation.detectorOffset), detectorAddress, 'ptr');
  write(detectorAddress, BigInt(f.config.operations.detectorVptr), 'ptr'); write(detectorAddress + 0x20n, 3);
  write(slotAddress + 0x10n, ownerAddress, 'ptr');
  const state = (kind, transaction, page = 2) => {
    write(ownerAddress + 0x18n, transaction, 'ptr'); write(ownerAddress + 0x4cn, page); write(ownerAddress + 0x50n, kind);
  };
  state(-1, 0);
  const owner = f.pointer(ownerAddress), delta = f.pointer(deltaAddress);
  return {...f, operation, owner, delta, state, write, ownerAddress, detectorAddress,
    begin(during = () => state(operation.operationKind, 0x700000000n)) {
      f.invoke(operation.beginGuard, [f.pointer(1), f.pointer(slotAddress)], during);
    },
    update(integer = -2, fraction = -0.25, during) {
      write(deltaAddress, integer); write(deltaAddress + 8n, fraction, 'double');
      f.invoke('shared-ui-update', [owner, delta], during);
    },
    releaseKey() {button.writeUInt16LE(0, 1); f.report(button);},
    rows(kind) {return f.messages.filter(row => row.kind === kind);},
    stop() {f.context.rpc.exports.stop();}
  };
}
test('MOVE ROLL AUDIO expose actual begin transaction and distinct native identities', () => {
  for (const name of ['move', 'roll', 'audio-level']) {
    const h = harness(name); h.begin();
    const before = h.rows('operation-begin')[0], after = h.rows('operation-begin-return')[0];
    assert.strictEqual(before.ownerBefore.transaction, '0x0'); assert.strictEqual(before.beginObserved, false);
    assert.strictEqual(after.beginObserved, true); assert.strictEqual(after.beginActivated, true);
    assert.strictEqual(after.ownerAfter.operation, h.operation.operationKind); assert.strictEqual(after.operation, name);
    assert.strictEqual(after.originalOwner.transaction, '0x700000000'); h.stop();
  }
});
test('begin callback without native transaction creation is explicitly unsuccessful', () => {
  const h = harness(); h.begin(() => {});
  const row = h.rows('operation-begin-return')[0]; assert.strictEqual(row.beginActivated, false);
  assert(row.flags.includes('begin-did-not-establish-expected-transaction')); h.stop();
});
test('preexisting unchanged native transaction is not mistaken for new BEGIN', () => {
  const h = harness(); h.state(15, 0x700000000n); h.begin(() => {});
  const row = h.rows('operation-begin-return')[0]; assert.strictEqual(row.beginObserved, false);
  assert(row.flags.includes('begin-returned-existing-transaction')); h.stop();
});
test('signed integer/fraction GUI update and nested missing target retain original owner', () => {
  const h = harness(); h.begin(); h.update(-17, -0.375, () => h.invoke('ui-target-resolver', []));
  const update = h.rows('operation-update')[0], returned = h.rows('operation-update-return')[0];
  assert.deepStrictEqual({...update.nativeDelta, rawHex: undefined}, {integer: -17, fraction: -0.375, rawHex: undefined, units: 'native'});
  assert.strictEqual(update.operationId, h.rows('operation-begin-return')[0].operationId);
  assert.strictEqual(returned.ownerAfter.transaction, update.originalOwner.transaction);
  const target = h.rows('operation-target-return')[0]; assert.strictEqual(target.available, false);
  assert(target.flags.includes('native-target-missing')); h.stop();
});
test('END receipt and nested cleanup distinguish native transaction clearing', () => {
  const h = harness('roll'); h.begin();
  h.invoke('shared-ui-end', [h.owner, h.pointer(3)], () => {
    h.invoke('family-cleanup', [h.owner], () => h.state(-1, 0, -1));
  });
  const clean = h.rows('operation-cleanup')[0], end = h.rows('operation-end-request-return')[0];
  assert(!clean.flags.includes('cleanup-without-observed-end-request'));
  assert.strictEqual(end.transactionCleared, true); assert.strictEqual(end.ownerAfter.operation, -1);
  assert(!end.flags.includes('after-observed-transaction-close'));
  assert.strictEqual(end.ownerBefore.transaction, '0x700000000'); h.stop();
});
test('cleanup without END is observed without claiming a cancellation API', () => {
  const h = harness('audio-level'); h.begin(); h.invoke('family-cleanup', [h.owner]);
  assert(h.rows('operation-cleanup')[0].flags.includes('cleanup-without-observed-end-request'));
  const returned = h.rows('operation-cleanup-return')[0]; assert(returned.flags.includes('transaction-still-present'));
  assert.strictEqual(returned.transactionCleared, false); assert(!('cancelled' in returned)); h.stop();
});
test('delayed MOVE END preserves the active AUDIO episode and its observed BEGIN', () => {
  const h = harness('audio-level'); h.begin();
  const original = h.rows('operation-begin-return')[0];
  h.invoke('shared-ui-end', [h.owner, h.pointer(19)]);
  const end = h.rows('operation-end-request')[0];
  assert.strictEqual(end.operation, 'audio-level'); assert.strictEqual(end.requestedOperation, 'move');
  assert.strictEqual(end.operationId, original.operationId); assert(end.flags.includes('end-request-for-different-operation'));
  h.update(); const update = h.rows('operation-update')[0];
  assert.strictEqual(update.operationId, original.operationId); assert.strictEqual(update.beginObserved, true);
  assert.strictEqual(update.operation, 'audio-level'); h.stop();
});
test('late BEGIN after physical release remains explicitly flagged', () => {
  const h = harness('audio-level'); h.releaseKey(); h.begin();
  const row = h.rows('operation-begin')[0]; assert(row.flags.includes('begin-after-release'));
  assert.strictEqual(row.physicalKey.held, false); assert(Number.isInteger(row.physicalKey.lastReleaseEpochMs)); h.stop();
});
test('missing BEGIN and changed native context are distinguishable', () => {
  const h = harness(); h.state(15, 0x700000000n); h.update();
  const missing = h.rows('operation-update')[0]; assert.strictEqual(missing.beginObserved, false);
  assert(missing.flags.includes('update-without-observed-begin')); h.stop();
  const normal = harness(); normal.begin(); normal.state(15, 0x700000000n, 17); normal.update();
  assert(normal.rows('operation-update')[0].flags.includes('context-changed')); normal.stop();
});
test('missing BEGIN after operation change or closed episode gets distinct partial identity', () => {
  const h = harness(); h.begin(); const original = h.rows('operation-begin-return')[0].operationId;
  h.state(11, 0x700000001n); h.update();
  const audio = h.rows('operation-update')[0]; assert.strictEqual(audio.operation, 'audio-level');
  assert.notStrictEqual(audio.operationId, original); assert.strictEqual(audio.provenance.previousOperationId, original);
  assert(audio.flags.includes('operation-changed-without-observed-begin'));
  h.invoke('family-cleanup', [h.owner], () => h.state(-1, 0, -1));
  h.state(11, 0x700000002n); h.update();
  const next = h.rows('operation-update')[1]; assert.notStrictEqual(next.operationId, audio.operationId);
  assert(next.flags.includes('after-closed-operation-without-observed-begin')); h.stop();
});
test('ROLL alternate result4/UIkind14 is excluded from ordinary ROLL evidence', () => {
  const h = harness('roll'); h.write(h.detectorAddress + 0x20n, 4); h.begin(() => h.state(14, 0x700000000n)); h.update();
  assert.strictEqual(h.rows('operation-begin').length, 0); assert.strictEqual(h.rows('operation-update').length, 0); h.stop();
});
test('owner destruction retires capture before any post-free reads', () => {
  const h = harness(); h.begin(); h.invoke('owner-destructor', [h.owner]);
  const stopped = h.messages.at(-1); assert.strictEqual(stopped.reason, 'selected-operation-owner-destruction'); assert(stopped.truncated);
  const count = h.messages.length; h.update(); assert.strictEqual(h.messages.length, count);
});
test('owner episode storage is explicitly bounded', () => {
  const h = harness();
  for (let i = 0; i <= 8; ++i) {
    const address = 0x600000000n + BigInt(i * 0x1000); h.put(address, Buffer.alloc(0x100));
    h.write(address + 0x18n, 0x77770000n, 'ptr'); h.write(address + 0x4cn, 2); h.write(address + 0x50n, 15);
    h.invoke('shared-ui-update', [h.pointer(address), h.delta]);
  }
  assert.strictEqual(h.messages.at(-1).reason, 'operation-owner-limit'); assert(h.messages.at(-1).truncated);
});
console.log(`PASS ${checks} operation lifecycle mock checks; no native process access`);
