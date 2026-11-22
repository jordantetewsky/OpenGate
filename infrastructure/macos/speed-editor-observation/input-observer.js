'use strict';
// Frida adapter only. Generated bundle contains verified guard metadata and pure
// ObserverCore. Loading it arms listeners; this source never attaches by itself.
// No native calls, replacement, writes, device reset, or report suppression.
if (typeof Process !== 'undefined') (() => {
  const config = OBSERVER_CONFIG, selectedKeys = Object.keys(config.selectedKeys).map(Number);
  const listeners = [], pending = new Set();
  const keyStates = new Map();
  let operations = null;
  let timer = null, slide = null, device = null, hid = null, retired = false, held = [], callId = 0;
  let foreignCallbacks = 0;
  const ptrText = value => value ? value.toString() : null;
  const same = (a, b) => !!a && !!b && a.equals(b);
  const hex = bytes => Array.from(new Uint8Array(bytes), value => value.toString(16).padStart(2, '0')).join('');
  const at = address => slide.add(address);
  const recorder = ObserverCore.recorder(config.limits, send, Date.now, () => {
    if (timer !== null) { clearTimeout(timer); timer = null; }
    const errors = [];
    for (const listener of listeners.splice(0).reverse()) try { listener.detach(); } catch (error) { errors.push(String(error)); }
    return errors;
  });
  function stop(reason, truncated = false) {
    if (!recorder.status().stopped) recorder.record('coverage', {
      selectedDevice: ptrText(device), selectedHid: ptrText(hid), selectedHeld: held,
      pendingCalls: Array.from(pending), foreignCallbacks, retired,
      operations: operations ? operations.status() : []
    });
    recorder.stop(reason, truncated);
  }
  function safe(fn) {
    return function (...args) {
      if (recorder.status().stopped) return;
      try { return fn.apply(this, args); } catch (error) { stop('observation-error: ' + String(error), true); }
    };
  }
  function snapshot() {
    if (!device || retired) return {available: false, retired};
    const offsets = config.device.offsets;
    if (!device.readPointer().equals(at(config.device.vptr))) throw Error('selected device vptr changed');
    if (!same(device.add(offsets.hid).readPointer(), hid)) throw Error('selected HID identity changed');
    return {available: true, device: ptrText(device), hid: ptrText(hid),
      closing: device.add(offsets.closing).readU8(), mode: device.add(offsets.mode).readS32(),
      heldKind: device.add(offsets.heldKind).readS32(), heldOwner: device.add(offsets.heldOwner).readS32(),
      pressedCount: device.add(offsets.pressedCount).readU64().toString()};
  }
  function choose(candidate) {
    const offsets = config.device.offsets;
    if (candidate.isNull() || !candidate.readPointer().equals(at(config.device.vptr)) ||
        candidate.add(offsets.vendor).readU32() !== config.device.vendor ||
        candidate.add(offsets.product).readU32() !== config.device.product || candidate.add(offsets.closing).readU8())
      throw Error('unverified native Speed Editor device');
    const identity = candidate.add(offsets.hid).readPointer();
    if (identity.isNull()) throw Error('missing native HID identity');
    device = candidate; hid = identity;
    recorder.record('device-selected', snapshot());
  }
  function begin(invocation, kind, data) {
    if (!recorder.callback()) return;
    invocation.callId = ++callId; invocation.kind = kind; pending.add(invocation.callId);
    invocation.before = snapshot();
    recorder.record(kind, {...data, callId: invocation.callId, thread: invocation.threadId,
      deviceBefore: invocation.before});
  }
  function end(invocation) {
    if (!invocation.callId) return;
    pending.delete(invocation.callId);
    recorder.record(invocation.kind + '-return', {callId: invocation.callId, thread: invocation.threadId,
      deviceBefore: invocation.before, deviceAfter: snapshot(), selectedHeld: held.slice()});
  }
  function preflight() {
    if (config.imageVerified !== true) throw Error('prepare observer with exact on-disk image verification first');
    if (Process.arch !== 'arm64' || Process.pointerSize !== 8) throw Error('requires arm64');
    const image = Process.mainModule, base = image.base;
    if (image.path !== config.path || image.name !== 'Resolve') throw Error('wrong main module');
    if (base.readU32() !== 0xfeedfacf || base.add(4).readU32() !== 0x100000c) throw Error('wrong Mach-O CPU');
    const count = base.add(16).readU32(), size = base.add(20).readU32();
    if (count > 256 || size > 65536) throw Error('Mach-O command bounds');
    let offset = 32, uuid = null;
    for (let index = 0; index < count; ++index) {
      const command = base.add(offset), id = command.readU32(), length = command.add(4).readU32();
      if (length < 8 || offset + length > 32 + size) throw Error('bad Mach-O command');
      if (id === 0x1b) {
        if (length !== 24 || uuid !== null) throw Error('bad UUID command');
        uuid = hex(command.add(8).readByteArray(16));
      }
      offset += length;
    }
    if (uuid !== config.uuid) throw Error('Resolve UUID mismatch');
    slide = base.sub(config.preferredBase);
    // Validate ALL ranges before the first Interceptor.attach patches any bytes.
    for (const guard of config.guards) {
      const address = at(guard.address), range = Process.findRangeByAddress(address), bytes = guard.hex.length / 2;
      if (!range || !range.protection.includes('x') || address.add(bytes).compare(range.base.add(range.size)) > 0)
        throw Error('non-executable/out-of-range ' + guard.name);
      if (hex(address.readByteArray(bytes)) !== guard.hex) throw Error('code guard mismatch ' + guard.name);
    }
  }
  function attach(name, onEnter, onLeave = function () { end(this); }) {
    const guard = config.guards.find(item => item.name === name);
    listeners.push(Interceptor.attach(at(guard.address), {onEnter: safe(onEnter), onLeave: safe(onLeave)}));
  }
  try {
    preflight();
    attach('report-callback', function (args) {
      const length = args[6].toInt32(), candidate = args[0];
      if (length < 1 || length > config.limits.reportBytes) {
        if (same(device, candidate)) stop('selected-report-length-out-of-bounds', true);
        return;
      }
      if (device && !same(device, candidate)) { ++foreignCallbacks; return; }
      const bytes = args[5].readByteArray(length), reports = ObserverCore.decode(new Uint8Array(bytes), config.limits.reportBytes);
      if (!reports) { if (device) stop('selected-report-undecodable', true); return; }
      if (!device) {
        if (!ObserverCore.selectedReport(reports, selectedKeys)) return;
        choose(candidate);
      }
      if (retired || !reports.some(report => report.id === 3 || report.id === 4)) return;
      const selection = ObserverCore.selection(reports, held, selectedKeys); held = selection.after;
      for (const edge of selection.edges) {
        const state = keyStates.get(edge.key) || {held: false, lastPressEpochMs: null, lastReleaseEpochMs: null};
        state.held = edge.down;
        if (edge.down) state.lastPressEpochMs = Date.now(); else state.lastReleaseEpochMs = Date.now();
        keyStates.set(edge.key, state);
      }
      // Every wheel record for this selected device survives, including records
      // after release. No wheel sampling cap or outcome-unit interpretation.
      begin(this, 'report', {reports, rawHex: hex(bytes), selectedHeldBefore: selection.before,
        selectedHeldAfter: selection.after, edges: selection.edges});
    });
    attach('held-state-helper', function (args) {
      if (!same(device, args[0]) || retired) return;
      const kind = args[1].toInt32(), owner = args[2].toInt32(), before = snapshot();
      if (!selectedKeys.includes(owner) && !selectedKeys.includes(before.heldOwner)) return;
      begin(this, 'held-transition', {requestedKind: kind, requestedOwner: owner, selectedHeld: held.slice()});
    });
    attach('native-release', function (args) {
      if (!same(device, args[0]) || retired || !selectedKeys.includes(args[1].toInt32())) return;
      begin(this, 'release', {key: args[1].toInt32(), selectedHeld: held.slice()});
    });
    for (const name of ['device-destructor-a', 'device-destructor-b', 'device-destructor-c']) attach(name, function (args) {
      if (!same(device, args[0])) return;
      recorder.record('device-destruction', {deviceBefore: snapshot()});
      retired = true; stop('selected-device-destruction', true);
    }, function () {});
    operations = OperationObserver.install(config, {attach, address: at, hex, stop,
      selected: () => !!device && !retired, device: snapshot,
      keyState: key => ({...(keyStates.get(key) || {held: false, lastPressEpochMs: null, lastReleaseEpochMs: null})}),
      record: (kind, data) => recorder.record(kind, data), callback: () => recorder.callback(),
      nextCallId: () => ++callId});
    timer = setTimeout(() => stop('duration-limit', true), config.limits.durationMs);
    rpc.exports = {stop: () => { stop('manual-stop'); return recorder.status(); }, status: () => recorder.status()};
    recv('stop', () => stop('manual-message'));
    recorder.record('armed', {limits: config.limits, selectedKeys: config.selectedKeys, uuid: config.uuid,
      arm64SHA256: config.sha256, preflightSHA256Verified: config.imageVerified === true,
      limitations: ['Interceptor listeners patch entries and add timing overhead.',
        'Field snapshots are unsynchronized; no frames, dB, or latched semantics are inferred.',
        'Capture starts when a selected key first identifies one native HID device.']});
  } catch (error) { stop('preflight-or-attach-error: ' + String(error), true); }
})();
