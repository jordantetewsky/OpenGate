'use strict';
// Observes GUI operation episodes through verified native entry/return sites.
// Owns copied episode metadata only; the input adapter owns listeners, identity,
// clock, bounds and cleanup. No operation calls or target/transaction writes.
const OperationObserver = (() => {
  function install(config, port) {
    const owners = new Map(), scopes = new Map();
    let serial = 0;
    const definitions = config.operations.definitions;
    const offsets = config.operations.ownerOffsets;
    const text = value => value.toString();
    const isNull = value => value === null || value === '0x0';
    const current = owner => owners.get(text(owner));
    const definition = snapshot => definitions.find(item => item.operationKind === snapshot.operation);
    function snapshot(owner) {
      return {owner: text(owner), transaction: text(owner.add(offsets.transaction).readPointer()),
        page: owner.add(offsets.page).readS32(), operation: owner.add(offsets.operation).readS32()};
    }
    function episode(owner, operation, before, origin = 'observed-begin-invocation') {
      const previous = current(owner);
      if (!previous && owners.size >= config.operations.maxOwners) {
        port.stop('operation-owner-limit', true); return null;
      }
      const state = {id: 'operation-' + (++serial), name: operation.name, key: operation.rawKey,
        definition: operation, owner: text(owner), original: before, last: before,
        beginObserved: false, endDepth: 0, closed: false,
        provenance: {origin, previousOperationId: previous ? previous.id : null,
          previousOperation: previous ? previous.name : null,
          partialReason: origin === 'observed-begin-invocation' ? null : !previous ? 'no-observed-begin' :
            previous.name !== operation.name ? 'operation-changed-without-observed-begin' : 'after-closed-operation-without-observed-begin'}};
      owners.set(state.owner, state);
      return state;
    }
    function stateFor(owner, operation, before, origin) {
      const state = current(owner);
      return state && state.name === operation.name && !state.closed ? state : episode(owner, operation, before, origin);
    }
    function flags(state, before, entering = true) {
      const result = [];
      if (!state.beginObserved) result.push('without-observed-begin');
      if (state.closed && entering) result.push('after-observed-transaction-close');
      if (before.page !== state.original.page) result.push('context-changed');
      if (!isNull(before.transaction) && !isNull(state.original.transaction) && before.transaction !== state.original.transaction)
        result.push('transaction-replaced');
      if (before.operation !== state.definition.operationKind) result.push('operation-kind-mismatch');
      return result;
    }
    function emit(kind, invocation, more = {}) {
      const state = invocation.episode;
      port.record(kind, {operationId: state.id, operation: state.name, owner: state.owner,
        callId: invocation.callId, phase: kind.endsWith('-return') ? 'return' : 'enter',
        thread: invocation.threadId, beginObserved: state.beginObserved,
        provenance: state.provenance, originalOwner: state.original, ownerBefore: invocation.before,
        selectedDevice: port.device(), ...more});
    }
    function begin(invocation, kind, owner, state, extra = {}) {
      if (!port.callback()) return false;
      invocation.episode = state; invocation.owner = owner; invocation.kind = kind;
      invocation.callId = port.nextCallId(); invocation.before = snapshot(owner);
      const stack = scopes.get(invocation.threadId) || [];
      stack.push(invocation); scopes.set(invocation.threadId, stack);
      emit(kind, invocation, {flags: flags(state, invocation.before), ...extra});
      return true;
    }
    function leaveScope(invocation) {
      const stack = scopes.get(invocation.threadId) || [];
      const index = stack.lastIndexOf(invocation); if (index >= 0) stack.splice(index, 1);
      if (!stack.length) scopes.delete(invocation.threadId);
    }
    function returned(invocation) {
      if (!invocation.episode) return;
      const state = invocation.episode, after = snapshot(invocation.owner);
      const extra = flags(state, after, false);
      if (isNull(after.transaction)) {state.closed = true; extra.push('transaction-empty');}
      else if (invocation.kind === 'operation-cleanup' || invocation.kind === 'operation-end-request') extra.push('transaction-still-present');
      state.last = after;
      emit(invocation.kind + '-return', invocation, {ownerAfter: after, flags: extra,
        transactionCleared: !isNull(invocation.before.transaction) && isNull(after.transaction)});
      leaveScope(invocation);
    }
    for (const operation of definitions) port.attach(operation.beginGuard, function (args) {
      if (!port.selected() || args[0].toInt32() !== 1 || args[1].isNull()) return;
      const owner = args[1].add(0x10).readPointer(); if (owner.isNull()) return;
      const detector = owner.add(operation.detectorOffset).readPointer();
      if (detector.isNull() || !detector.readPointer().equals(port.address(config.operations.detectorVptr)))
        throw Error('operation detector identity mismatch');
      const result = detector.add(0x20).readS32(); if (result !== operation.beginResult) return;
      const before = snapshot(owner), previous = current(owner);
      const state = episode(owner, operation, before); if (!state) return;
      const key = port.keyState(operation.rawKey), extra = [];
      if (previous && !previous.closed && previous.beginObserved) extra.push('previous-operation-still-open');
      if (!key.held) extra.push(key.lastReleaseEpochMs !== null ? 'begin-after-release' : 'begin-without-observed-held-key');
      begin(this, 'operation-begin', owner, state, {detectorResult: result, physicalKey: key, flags: extra, beginInvoked: true});
    }, function () {
      if (!this.episode) return;
      const after = snapshot(this.owner), state = this.episode;
      state.beginObserved = !isNull(after.transaction) && after.operation === state.definition.operationKind &&
        after.transaction !== this.before.transaction;
      state.closed = isNull(after.transaction); state.last = after;
      if (state.beginObserved) state.original = after;
      emit('operation-begin-return', this, {ownerAfter: after, beginActivated: state.beginObserved,
        flags: state.beginObserved ? [] : [!isNull(after.transaction) && after.transaction === this.before.transaction ?
          'begin-returned-existing-transaction' : 'begin-did-not-establish-expected-transaction']});
      leaveScope(this);
    });
    port.attach('shared-ui-update', function (args) {
      if (!port.selected() || args[0].isNull()) return;
      const before = snapshot(args[0]), operation = definition(before);
      if (!operation) return;
      const state = stateFor(args[0], operation, before, 'partial-update'), delta = args[1];
      if (!state) return;
      if (delta.isNull()) throw Error('missing native update record');
      const fraction = delta.add(8).readDouble();
      begin(this, 'operation-update', args[0], state, {nativeDelta: {
        integer: delta.readS32(), fraction: Number.isFinite(fraction) ? fraction : null,
        rawHex: port.hex(delta.readByteArray(16)), units: 'native'},
        flags: [...flags(state, before), ...(!state.beginObserved ? ['update-without-observed-begin'] : []),
          ...(state.provenance.partialReason ? [state.provenance.partialReason] : []),
          ...(!Number.isFinite(fraction) ? ['non-finite-native-fraction'] : [])]});
    }, function () {returned(this);});
    port.attach('shared-ui-end', function (args) {
      if (!port.selected() || args[0].isNull()) return;
      const heldKind = args[1].toInt32(), operation = definitions.find(item => item.heldKind === heldKind);
      if (!operation) return;
      const before = snapshot(args[0]), actual = definition(before), previous = current(args[0]);
      // A queued END names the requested device operation, not necessarily the
      // GUI operation still owned by this object. Preserve that actual episode.
      const state = actual ? stateFor(args[0], actual, before, 'partial-end-request') :
        previous && !previous.closed ? previous : stateFor(args[0], operation, before, 'partial-end-request');
      if (!state) return;
      if (begin(this, 'operation-end-request', args[0], state, {nativeHeldKind: heldKind, requestedOperation: operation.name,
        flags: [...flags(state, snapshot(args[0])), ...(state.name === operation.name ? [] : ['end-request-for-different-operation'])]})) ++state.endDepth;
    }, function () {if (this.episode) {this.episode.endDepth = Math.max(0, this.episode.endDepth - 1); returned(this);}});
    port.attach('family-cleanup', function (args) {
      if (!port.selected() || args[0].isNull()) return;
      const before = snapshot(args[0]), operation = definition(before);
      const state = operation ? stateFor(args[0], operation, before, 'partial-cleanup') : current(args[0]);
      if (!state) return;
      begin(this, 'operation-cleanup', args[0], state, {flags: [...flags(state, before),
        ...(state.endDepth ? [] : ['cleanup-without-observed-end-request'])]});
    }, function () {returned(this);});
    port.attach('ui-target-resolver', function () {
      const stack = scopes.get(this.threadId); if (!stack || !stack.length) return;
      this.parent = stack[stack.length - 1];
    }, function (result) {
      if (!this.parent) return;
      emit('operation-target-return', this.parent, {target: text(result), available: !result.isNull(),
        flags: result.isNull() ? ['native-target-missing'] : []});
    });
    port.attach('owner-destructor', function (args) {
      const state = current(args[0]); if (!state) return;
      port.record('operation-owner-destruction', {operationId: state.id, operation: state.name,
        owner: state.owner, ownerBefore: snapshot(args[0]), originalOwner: state.original,
        beginObserved: state.beginObserved, flags: state.closed ? [] : ['owner-destroyed-before-observed-transaction-close']});
      owners.delete(state.owner); port.stop('selected-operation-owner-destruction', true);
    }, function () {});
    return {status: () => Array.from(owners.values(), state => ({operationId: state.id, operation: state.name,
      owner: state.owner, beginObserved: state.beginObserved, closed: state.closed, lastOwner: state.last}))};
  }
  return {install};
})();
if (typeof module !== 'undefined') module.exports = OperationObserver;
