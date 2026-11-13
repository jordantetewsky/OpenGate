# Speed Editor gesture signal boundary — 2026-11-13

Offline LLVM inspection of the installed Resolve ARM64 slice, SHA-256
`801848888e276e40cefcc89011155702ddf67bb6ecfccff4de60ff505685e2a9`.
No process attach, hook, installation, configuration write, or hardware action.
This supplements the November 12 ownership and hook-boundary notes; it is not
live acceptance or a claim that complete remapping is ready.

## Why raw enqueue suppression is insufficient

The chosen physical key must be data in the profile, not a hard-coded SMART
INSERT/APPND exception. More importantly, a custom single press with a Native
hold requires preserving the native interpretation of the other gestures.
Suppressing both raw selector edges removes the entire input from Resolve's
gesture detector, so it cannot implement that mixed assignment by itself.

The native report handler calls press and release directly: BL at `0x1009b2f00`
to `0x1009b30e0`, and BL at `0x1009b2e64` to `0x1009b0d64`. There is no virtual
dispatch slot at these calls. Native press/release still hold their device lock
when they call SyManager enqueue. Dispatching a GUI closure from the background
enqueue wrapper does not establish that this lock has been released.

Enqueue `0x1014869f4` locks receiver+0x158 using lock-vtable+0x18, argument 1;
calls `0x1011e8c8c`; clears byte returned-object+0x55e8; then changes the queue;
finally unlocks via lock-vtable+0x20. No unconditional native no-op selector was
found. Selector 4 has a conditional duplicate path and 0x70010000 has queue
mutation semantics. Substituting either or an invented selector is invalid.
An explicit suppression adapter would have to preserve that prefix and unlock
under exact ABI guards. Calling original then deleting its queue entry races
the consumer and is not a safe replacement.

## Later native signal boundary

The native `UiKeyDoublePressDetector` signal functions are:

| Signal | Native wrapper | Local signal index |
| --- | --- | --- |
| SinglePressed | `0x1058a5f94` | 0 |
| DoublePressed | `0x1058a5fa8` | 1 |

Both tail-call stub `0x108527b18`, which loads import slot `0x11d29bb30`.
The Mach-O bind table identifies this slot as `libQt5Core` symbol
`__ZN11QMetaObject8activateEP7QObjectPKS_iPPv` in `__DATA_CONST,__got`.
The exact ABI is:

```cpp
void activate(QObject *sender, const QMetaObject *meta,
              int localSignalIndex, void **arguments);
```

For these wrappers, meta is slid `0x11d4deec0`, arguments is null, and the
constructor installs sender vptr slid `0x11d4df648`. Detector result is signed
32-bit at +0x20, state at +0x14, native flags at +0x18, active timer ID at +0x1c,
and the immediate/late gate byte at +0x10. Guard meta and signal arguments before
reading any sender-specific field. Other Qt signals must pass through unchanged.

The signal boundary is after native interpretation, so a future guarded wrapper
can preserve Native emissions and consume only a specific custom/disabled
gesture. Native queueing, physical pressed-set bookkeeping, timer transitions,
and other gestures would continue. This is a candidate design, not yet a live
verified suppression implementation.

## Classification requires result and state

| Signal/result/state at emission | Meaning established by native paths |
| --- | --- |
| Single / 1 | First down with immediate gate false, or short release with flags 1 |
| Single / 3 / 2 | First press timeout while still held |
| Single / 3 / -1 | Released lone press whose double window expired |
| Double / 2 | Second down with flags 3, or second release with flags 7 |
| Double / 4 / 5 | Second press timeout while held; distinct double-and-hold |

Timer function `0x1058aabec` kills and resets its active timer before emitting.
Its state-0 timeout writes state 2 and result 3 at `0x1058aad3c–58`; state-1
timeout writes state -1 and result 3 at `0x1058aad7c–90`; state-3 timeout writes
state 5 and result 4 at `0x1058aad94–b0`. The same result 3 must never be treated
as an unconditional Hold event. Unknown combinations must remain Native.

Native detector flags differ by operation (1, 3, 7). APPND changes its +0x10
gate according to native context before calling the detector. Disabling a double
assignment at the signal boundary does not itself remove the native double
window or modify flags. Changing timing is a separate deliberate behavior change.

## Remaining blockers before custom activation

1. Prove sender-to-physical-key/device/context/epoch attribution. Object names
   recovered in the native-label note identify operation families, but a name
   alone does not prove the originating device or pending gesture generation.
   Pointer identity must not survive detector destruction without lifetime tracking.
2. Establish the native consumer's lock and nested-event-loop behavior before
   dispatching a custom command from this boundary. Use queued UI execution only
   after the native synchronous signal/input stack completes; do not invoke a
   command directly within the import interceptor.
3. Preserve native held-operation completion on release. A late detector signal
   does not cover every earlier physical mode/held-operation side effect.
4. Complete non-detector button/mode paths. The existing constructor scan covers
   30 of 43 physical button operation families. Three mode keys are separate;
   ten keys still lack this evidence. Generic architecture does not mean these
   unverified keys may silently use the same interception policy.
5. Profile changes must respect pending timers and native held operations. Use
   gesture ownership from admission, not whichever profile is current when a
   delayed signal arrives. Physical neutral alone does not prove settlement.
6. Import-slot lifecycle requires exact loaded-image/dlsym target guards, page
   protection validation, compare/exchange ownership, conditional restoration,
   in-flight draining, and pinned code lifetime. No exception may unwind across
   the native call. No live hook for this import has been performed.

These gaps are narrower than reimplementing the entire tap machine, but they
prevent declaring a general mixed Native/custom runtime ready for installation.

## Evidence locations and hashes

Recreated artifacts are under
`/private/tmp/opengate-speed-editor-ownership-20261113/`:
`Resolve.arm64`, `report.asm`, `press.asm`, `release.asm`, `enqueue.asm`,
`activity.asm`, `append-detector.asm`, and `detector-input.asm`.
The older `/private/tmp/opengate-speed-editor-trace` no longer exists.

| Byte range | Length | SHA-256 |
| --- | ---: | --- |
| `0x1058a5f94` signal wrappers | 40 | `08fddb56ca67ad3cd5a1c7725c79d0cbd824f29e205e1beaebd999841870504c` |
| `0x1058a9cdc` constructor | 96 | `fa0f34642641448f8f9a52cff9c904231ca351f2ace20932987e6bf2452c2939` |
| `0x1058a9e5c` input | 1304 | `98196ca46bb0817aed1751b0ed1b48482063c0d45e5d1379c4408b2f19ff7273` |
| `0x1058aabec` timer | 664 | `d6ce750c6863369b2d15aad7663554749c4955cb5570c0310cde82cacbff64d5` |
| `0x108527b18` import stub | 12 | `554dc93b69b14167dfde75e8266418452d92ccb17f62bc42fbd28d766c55fa87` |

## Implemented initial whole-button routing boundary

`SpeedEditorNativeRouting` owns only the native input adapter: the existing guarded
enqueue data slot and the dequeue slot `0x11d328228` (original `0x101486f3c`,
144-byte SHA256 `645a35143681fa33ef975fe80a042752c3708f04283193b4dc3df09d1f16f7e0`).
It always calls native enqueue, preserving the receiver activity write, locks,
allocation, queue order and eviction. It tags exact allocated queue-node identities
under a mutex shared by both adapters. Dequeue calls the original to remove each
node; owned nodes are consumed, and the next actual native node or native-empty
result is returned. No synthetic no-op selector is introduced.

The initial descriptor inventory is logical keys 1–6 / selectors 308–313: SMART
INSRT, APPND, RIPL O/WR, CLOSE UP, PLACE ON TOP, SRC O/WR. Both switch tables show
these go directly to paired enqueue without the special held/mode helpers. Mapping
selection is supplied by the saved-profile coordinator; there is no test-button or
zoom-command whitelist. Admission requires a custom Application single press and
all remaining gestures explicitly Unassigned/Disabled. Native mixed gestures,
context-specific mappings, modifiers, dial modes and other physical families are
excluded with profile-level reasons rather than guessed behavior.

New physical ownership additionally checks device vptr `0x11d2e94e8`, vendor
`+0x2dc == 0x1edb`, product `+0x2e0 == 0xda0e`, closing byte `+0x288 == 0`, and
neutral pressed count/held operation. Constructor `0x1009af3fc` installs that vptr
and copies HID vendor/product properties into those fields. Add handler compares
that exact pair at `0x1009b56e0..0x1009b5700`; its true branch selects string
`0x11ccd626e`, `DRSE connected. Performing authentication.` Product `0xda11`
selects the distinct DRRE path. Existing owned releases remain accepted when the
base destructor changes the vptr: `0x1009af61c` loops over device pressed count
`+0x88`, takes the raw key from tree-first `+0x78` / node `+0x1c`, and calls normal
release `0x1009b0d64` at `0x1009af650` before destroying the tree and device lock.
Thus ordinary device removal emits the paired releases instead of abandoning the
ownership table. No borrowed device pointer is dereferenced by deferred work.

Native queue clearing is mirrored only for metadata removal; native eviction of
the oldest matching selector on its seventh pending node removes the corresponding
tag. An unexpected mixed coalescing event preserves the exact unowned value
contribution after native pop and stops custom delivery. It never replays the
owned value into native dispatch. Whole-text direct B/BL scanning found no direct
calls to the enqueue/dequeue implementations; the clear helper `0x101486b94` has
one direct caller, inside enqueue at `0x101486a7c`. This is evidence for the leased
virtual boundary, not a mathematical proof against arbitrary raw field writers.

Source completion uses a one-shot observer on the verified native manager HID
runloop (`manager+0xa8 == CFRunLoopGetCurrent()`), at before-waiting/exit. GUI
polling waits for that flag and defers if a backtrace contains the native consumer
`0x102d06018..0x102d12a00` (which retains its global lock through dispatch). No
command runs in either native adapter or source-loop callback. Inactive queue
selectors and empty delivery polls take bounded fast paths without queue scans or
backtraces. Profile publication increments an epoch and cancels queued delivery;
already-owned release edges still drain. Terminal adapter failure also invalidates
pending delivery. Callback code and the native state remain process-pinned if a
shutdown cannot drain; no QObject or profile owner is retained by those callbacks.

`test-speed-editor-native-routing.sh` is an isolated synthetic native-queue fixture,
not a live hardware test. It covers selected keys 4/5, owned press/release/repeats,
source completion, stale-profile cancellation, terminal failures, native eviction
and purge, mixed coalescing, new-press metadata failure rollback, shutdown drain,
and Replay Editor pass-through. The supported binary identity and native caller
provenance are guarded in production. Physical device execution, live runloop
confirmation, command invocation and disconnect behavior still require the agreed
user acceptance test after installation; fixture success is not that acceptance.

### Receiver destruction guard

Final audit found a distinct native queue free path in SyManager destructor
`0x101485f90` (`0x101486028..0x10148606c`), outside enqueue/pop. The adapter therefore
also leases the exact nondeleting/deleting destructor slots `0x11d3281d0` and
`0x11d3281d8`, originals `0x101486368` and `0x10148636c`. Both are thin wrappers
around that same destructor; whole-text B/BL scanning found only those two callers
of its body. The loaded wrappers (24 bytes) and body (288 bytes) are hash guarded.
Before forwarding a destructor exactly once, the adapter removes that receiver's
node tags and cancels queued command delivery if tags, pending commands or held
sequences refer to it. The original cleanup runs outside the metadata mutex so it
cannot deadlock while waiting on a native worker. Already-owned physical releases
still drain; new admission stays stopped with `native-receiver-retired` instead of
guessing a new receiver generation. The fixture additionally verifies retirement,
allocator address reuse by an unrelated native event, and the subsequent release.
Native receiver lifetime still relies on the native owner's ordinary guarantee
that it does not invoke methods concurrently on an object being destroyed.
