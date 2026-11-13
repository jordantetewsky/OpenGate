# Resolve Speed Editor native trace — 2026-11-11

## Scope and identity

Offline analysis of the installed Resolve arm64 executable. No live input hook,
project edit, device takeover, firmware change or installation was performed.
Addresses below are unslid virtual addresses, not runtime callable pointers.

- Original: `/Applications/DaVinci Resolve/DaVinci Resolve.app/Contents/MacOS/Resolve`
- Universal SHA-256: `d14f64e789f214fbfccbd9cad54b2e61b90d4bd202a9eb0105a74011306cbea5`
- arm64 UUID: `423A1472-54B0-39CE-9124-697B0D504821`
- Thin SHA-256: `801848888e276e40cefcc89011155702ddf67bb6ecfccff4de60ff505685e2a9`
- Local evidence: `/private/tmp/opengate-speed-editor-trace/`

Method: Mach-O section/function-start parsing, chained-pointer rebasing, LLVM
arm64 disassembly and instruction-level data-flow review. Stripped functions
must not inherit llvm-objdump's misleading nearest exported symbol labels.
The first REA/Ghidra whole-image analysis timed out at 330 seconds; that failure
is not evidence about target behavior. A longer attempt reached the client's 450-second deadline without an analysis
result. The session was subsequently closed; no Ghidra decompilation result is
claimed. Focused LLVM evidence supplied the findings below.

## Findings ledger

| Question | Evidence | Status |
| --- | --- | --- |
| Where does input enter Resolve? | HID registration `0x1009afb5c`, callback `0x1009b7a84`, report handler `0x1009b2b8c` | Static path recovered |
| Where is key identity mapped? | Constructor `0x1009aa990` initializes 106 raw uint16→logical int entries in tree `0x11d8bee88` | Hardcoded initializer creates runtime translation tree |
| Where are native behaviors mapped? | Press/release switch paths plus mode and held-state handlers | Partially recovered; not one complete editable command table |
| Can input be intercepted after decoding? | Press `0x1009b30e0`, release `0x1009b0d64`, queued dial `0x1009b06bc` | Candidate boundaries identified; no runtime hook verified |
| Can arbitrary native commands be invoked? | SyManager queues selectors; UI consumer routes them into native editing controllers | Hardware command path recovered; complete arbitrary-command invocation not established |
| Can native keyboard categories be extended? | Existing OpenGate registry is separate from native UiActionManager/editor models | Unresolved; displayed rows alone would not suffice |
| Does ROLL select an edit without seeking? | Begin/update/end recovered; downstream edit-target selection not yet located | User-observed behavior remains to be independently verified |

## Transport and key translation

Device callback registration uses device+0x318 as IOHIDDeviceRef, a 128-byte
buffer at device+0x320, and the device as callback context. Report 4 contains
six little-endian uint16 key IDs. Resolve compares current and previous sets,
then invokes press for newly present keys and release for removed keys.
The translation tree stores raw key at node+0x1c and logical key at node+0x20.
It is a key-identity translation, not evidence of arbitrary command rebinding.

Report 3 carries dial data. Parser `0x1009a6e98` reads flags, signed 32-bit
movement scaled by 4096, and an additional byte. The handler posts a Qt event;
queued callback `0x1009b956c` verifies that the device remains registered before
calling `0x1009b06bc`. Report 10 uses a separate handler and must not be confused
with the main dial report.

Logical translation `0x1009b3f24` also consults cached debug configuration
Local.Debug.SimulateSpeedEditor / Local.Debug.SimulateReplayEditor. The replay
simulation branch remaps CLOSE_UP and PLACE_ON_TOP. Their live flag values have
not been observed; this does not diagnose Jordan's APPND issue.

## Native action and mode dispatch

Normal SMART_INSRT (raw1), APPND (2), CLOSE_UP (4), PLACE_ON_TOP (5) dispatch
selectors 308, 309, 311 and 312 respectively, with press/release arguments.
They are paired hardware operations; calling one selector once is not proof of
an equivalent keyboard command.

The common path resolves context through `0x102ad26f8` / `0x102ad8600`, gets
SiteManager through `0x102b0bcb0`, finds a receiver with `0x102b0e800`, and calls
that receiver's virtual slot+0x50. SiteManager identifies the owner, not the
concrete receiver implementation. Its receiver vector is at owner+0xa0. Subsequent
analysis identified the receiver as SyManager: virtual+0x50 at `0x1014869f4`
queues events and virtual+0x58 at `0x101486f3c` dequeues them. UI consumer
`0x102d06018` dispatches those selectors through its jump table.

SHTL (28), JOG (29), SCRL (30) have native mode behavior, not the same ordinary
press dispatch. Mode setter `0x1009b2240` tracks mode at device+0x90, updates
hardware via the device virtual slot+0x50, resets dial/controller state and
updates LEDs. That device virtual slot is a different object/interface from
the context receiver slot above. SCRL additionally has a contextual branch.

## ROLL lifecycle

Raw/logical ROLL key 11 enters press case `0x1009b37b8`, which calls
`0x1009b3b4c(device, 3, 11)`. This helper:

1. Checks the held-operation owner, rejecting a conflicting held key.
2. Stores owner key 11 at device+0xa4 and selects JOG mode 1.
3. Stores held-operation kind 3 at device+0xa0.
4. Dispatches selector 298 with operation kind 3 to begin.

Main dial handler `0x1009b06bc` recognizes the held state, accumulates movement
with fractional remainder at device+0x98, and dispatches selector 307 with
integral signed deltas. Its report-mode and additional counter gates still
apply. Release clears owner/held state and dispatches selector 306 with kind 3.
Thus ROLL is a stateful begin/update/end operation, not nearest-edit navigation.
The UI consumer reaches UiTiEditKeyboardEditor, independently confirmed by RTTI.
ROLL begins through `0x10469e634` / `0x10469e63c`, using a gesture named ROLL.
Callback `0x1046c2084` reaches `0x10469e800`, creating a Keyboard Roll transaction.
Empty edit-target state invokes `0x1046c7ea0(4)`: it reads an anchor from timeline
state, compares distances to candidate clip boundaries through `0x1045c5a20`,
constructs a trim-target object and selects it through `0x10493296c`. This is a
separate edit-target construction path. Absence of playhead movement remains
unproven because downstream selection has view-display side effects.
Detailed data flow: `roll-native-trace-report.json` beside the assembly evidence.

Relevant files: `device-key-press.asm`, `device-key-release.asm`,
`hold-state-audit.asm`, `main-dial-audit.asm`, `mode-set.asm`,
`report-handler.asm`, `queued-dial-callback.asm`,
`key-translation-initializer.json`, `rebased-pointers.json`, `index.json`.
Raw button identities were also independently corroborated against the local
Magic Automa 4.6.14 packaged HID decoder; that corroborates key numbering only.

## Implementation implications and remaining work

The native baseline should delegate to the real native path. Removing one
custom override should restore that path for the key, not install a substitute
macro. However, press/release handlers also maintain held-key and mode state;
suppressing an entire handler indiscriminately can break bookkeeping. Determine
the exact override boundary and paired lifecycle before installing a hook.

Expose verified native operations under Speed Editor Commands in both native
command-browser tabs, with distinct identities for ROLL and nearest-edit
navigation. Keyboard assignment requires correct release/continuous input
semantics in addition to a catalog row. The native registration and persistence
interface remains to be recovered. Coordinate with the color agent, whose UUID
swatch commands have the same native-catalog integration question.

Next evidence needed: concrete context-receiver method; ROLL edit-target and
playhead handling; native UiActionManager category/command registration and
lifetime; version/ABI validation; controlled runtime observation; assembled
panel/profile/input acceptance. No production implementation is claimed here.


## Native keyboard panel lifetime

Native opener `0x10553bf68` constructs UiActionsEditorDialogImp on the stack,
initializes/runs it, then destroys it. A retained panel cannot borrow that pointer
after the opener returns. The object span is 0x108 bytes, with 8-byte alignment
sufficient by the observed stack layout. Constructor `0x1052159a0` creates native
widgets/controller; initialization `0x1052189a4` populates current preset state
and finally invokes virtual exec at +0x1a8. The wrapper's exec performs focus
restoration around QDialog::exec; no further editor-specific initialization was
found there. Native Save and reject remain native methods.

The preview factory uses separately owned storage and native construction. Only
during initialization, its instance vtable is replaced by an RTTI-preserving
copy whose exec slot returns without entering the modal loop. RAII restores the
original table before reparenting the actual dialog as a tab child. Exact image,
code ranges, class metadata, and all primary vtable slots are checked first.
The existing clip-image verifier was extracted and reused. No global executable
or vtable patch is made. This is implemented and compiled, not live-validated.
Native finished queues the same app notification used by the ordinary opener.
Evidence and limits: `keyboard-dialog-lifetime-report.json`.

## November 12 command model identity review

Focused offline review reverified thin SHA-256
`801848888e276e40cefcc89011155702ddf67bb6ecfccff4de60ff505685e2a9`.
`keyboard-data-build-model.asm` obtains a category QObject objectName at
`0x105207fc0` and stores its QString in role `0x166` (358) at
`0x1052080e4–0x1052080e8`. This is category identity, not command identity.

Bounded LLVM disassembly of command helpers `0x10520a5a0–0x10520b414` and
`0x10520b414–0x10520b588` shows command leaf labels in EditRole/ToolTipRole.
`0x10520b504–0x10520b528` stores `QVariant(qulonglong(recordPointer))` in
role `0x165` (357). Never persist that value. The 80-byte record contains a
QString at +0x18 copied from the originating QAction objectName
(`0x10520a6f8`, stack+0xa0, `0x10520aa48–0x10520aa4c`), with a persistent
model index at +0x40. These are static findings, not verified runtime ABI/lifetime.

Before a command-ID reader is exposed to shared core, observe representative
category/leaf role types on the verified native editor, compare the record's
identity against the originating QAction, and establish invalidation during
model rebuild/destruction. No live model read, pointer dereference, device access
or alternate-key test was performed. Profile persistence preserves opaque imported
command IDs but never invents them from labels or exposes raw pointers.

## November 12 native tap timing review

Jordan requested reusing native Speed Editor gesture behavior instead of assuming
a generic single-tap delay. This review is offline instruction/data-flow evidence,
not measured hardware latency. The thin image SHA-256 was rechecked and still
matches the identity above. No process attach, live command, configuration write
or device access occurred.

The recovered class is **UiKeyDoublePressDetector**, independently identified by
Qt metadata at `0x11d4deec0` / string data `0x11d8286f8`. Its two signals are
`SinglePressed` (`0x1058a5f94`) and `DoublePressed` (`0x1058a5fa8`). This is part of
the native hardware command path, not an unrelated mouse double-click detector:
the existing UI selector consumer reaches APPND (`0x1046af678`), CLOSE_UP
(`0x1046a90f0`), PLACE_ON_TOP (`0x1046a92e8`) and ROLL (`0x10469e63c`); those
handlers construct this detector and pass press/release booleans to
`0x1058a9e5c`. Their constructor flags differ: APPND uses 3, CLOSE_UP and
PLACE_ON_TOP use 1, and ROLL uses 7.

Timing comes from `0x1058aae84`. The string decoder `0x1058ab688` produces
`Local.Debug.DoublePressTimeout`. The cached initializer `0x1084f2058` converts
a nonempty configured value with `atoi`, otherwise uses **250 milliseconds**.
The input handler passes that interval to `QObject::startTimer(int, TimerType)`
at `0x1058a9fbc` and, for flags 7 on the second press, `0x1058aa1d0`.
This establishes an internal debug override; it does not establish a supported
end-user preference or the running instance's configured value.

The native detector is not one blanket rule that delays every single press.
With its constructor-default byte at +0x10 set to 1, the recovered paths are:

| Constructor flags | First short press/release | Second press before pending timeout | Second release / timeout |
| --- | --- | --- | --- |
| 1 | Release cancels the timer and emits SinglePressed, result field +0x20 = 1 | Starts another first press | Holding the first press through timeout emits SinglePressed, result 3 |
| 3 | Release leaves the timer started by the first press pending | Cancels that timer and emits DoublePressed, result 2 | No second hold timer in this path; lone first press timeout emits SinglePressed, result 3 |
| 7 | Release leaves the first timer pending | Restarts the timer from the second press | Second release emits DoublePressed, result 2; second timeout while pressed emits DoublePressed, result 4 |

These are detector emissions, not a claim that every signal immediately edits
the timeline. Callers inspect the result field and context. For example, ROLL's
single callback `0x1046c2084` starts Keyboard Roll only for result 3, while its
double callback `0x1046c20b8` distinguishes results 2 and 4. Result 3 can also
come from a released first press waiting for a second, so treating that numeric
value alone as universal physical "held" state would be incorrect. APPND also
changes the +0x10 gate in its own handler; when that gate is false, the detector
has an immediate first-press signal path at `0x1058a9fc4–0x1058a9ffc`.

The transition function `0x1058aa374` additionally expires released states after
more than twice the configured interval. This is a stale-state check against an
elapsed clock, not evidence of an unconditional 500 ms single-action delay.
The separate comparison against 499 ms at `0x1058aa014` gates interval diagnostic
logging, not the principal double-press timeout.

The timer handler `0x1058aabec` kills its active timer before dispatching. This
review does **not** establish a repeat-at-N-per-second behavior or a reusable
generic Hold action. ROLL's continuous dial updates and paired release still use
the native lifecycle documented above. Next verify per-command cancellation,
hold-plus-dial interaction, event-loop timing and actual native/custom ownership
before activating hardware remapping. Preserve native pass-through timing; do
not add a second generic detector in front of it based on the 250 ms default.

Evidence: `gesture-constructor.asm`, `gesture-input.asm`,
`gesture-transition.asm`, `gesture-timer.asm`, `gesture-timer-period.asm`,
`gesture-timer-config.asm`, `gesture-timer-config-key.asm`,
`gesture-signal-single.asm`, `gesture-signal-double.asm`, `roll-state.asm`,
`append-native.asm`, `close-up-native.asm`, `place-on-top-native.asm`,
`ui-command-consumer.asm`, and newly bounded
`gesture-roll-single-callback.asm` / `gesture-roll-double-callback.asm` in the
existing evidence directory. Symbol imports independently identify QElapsedTimer,
QObject timer operations and atoi. The metadata/configuration strings were
decoded from the same verified image, not inferred from evidence filenames.

## November 12 guarded command identity adapter

The command identity finding above now has a bounded read-only platform adapter,
`NativeCommandIdentity::snapshot(QAbstractItemModel*)`. It returns owned QString
IDs keyed by QPersistentModelIndex and a status; a nonempty status invalidates
the entire result. This is implementation plus synthetic fixture coverage, **not
runtime acceptance** of the private ABI or a claim that the running native
catalog has been inspected. The earlier requested live comparison with actual
QActions, model rebuilds and destruction remains outstanding.

Additional static lifetime evidence comes from `keyboard-data-ctor.asm`:
`0x1052075c8–0x1052075cc` constructs the command QStandardItemModel with the
UiActionsEditorData owner as its QObject parent; `0x1052075d8` stores that model
at owner+0x50. The owner has a list sentinel at +0x10, count at +0x20, vtable
`0x11d4b1480`, and QMetaObject `0x11d4b0ef8`. The command model is the two-column
model bound by the dialog path through `0x105201e84`. A list node is three
eight-byte fields (previous, next, ActionEntry). The rebuild path
`0x1052079c0–0x1052079ec` unlinks/empties the owned list before freeing records
at `0x105207f5c–0x105207f6c`; a Qt role alone is therefore insufficient proof
that its record is live. The decoded UiActionsEditorData QMetaObject exposes
DataChanged but no property or invokable getter for these identities. This is a
bounded negative finding for that metaobject, not an assertion that every native
interface was inspected.

The macOS implementation requires the Qt GUI thread, the exact native model and
direct parent classes, the expected metaobject/vtable and owner model field, and
the existing factory's cached exact-image verification. It additionally verifies
loaded code bytes for these ARM64 ranges:

| Address | Bytes | SHA-256 |
| --- | ---: | --- |
| `0x10520798c` | 6104 | `f41fb42a2ccc394ef7e7962ca094ac31ae654d7275c399cd161bc537155625ff` |
| `0x10520a5a0` | 3700 | `0a328d933cdf68da786b07858278b283c8f8a29b686b6abc5a7a94cb1b53cbbd` |
| `0x10520b414` | 372 | `9516e2f0cc38e20c96a38d92618143588803d14d4a3179a38b14184104878691` |

Private memory reads reuse `MacNativeImageVerification::copyMemory`
(current-task `mach_vm_read_overwrite`). The list is bounded at 32768 entries,
requires sentinel closure, backlinks, unique nodes and unique records, and is
rechecked with the owner and copied record bytes after capture. The Qt tree walk
has the same node bound and a depth bound of 64. Each returned leaf must have a
ULongLong role 357 belonging to the captured owner list, a nonempty persistent
index field, and the native label matching that row. Duplicate command IDs fail
the snapshot. Final Qt index/role validation and QPointer owner/model checks
precede returning copied identities. No private pointer is returned or persisted.

QString contents are copied through the reader using the verified Qt 5 ARM64
24-byte QArrayData header and checked signed data offset. IDs are limited to 512
UTF-16 units and labels to 4096; malformed headers, unreadable storage, embedded
NULs, invalid surrogate pairs and header changes fail closed. The code neither
constructs a QString around native storage nor changes its reference count.
One owner-list capture plus one tree walk supplies the complete returned mapping,
avoiding a separate list scan for every command. Shared code owns invalidation
and retains only copied IDs and normal Qt persistent indices. Windows and other
unsupported architectures return an explicit unavailable status.

Responsibilities are separated into the public platform result contract,
macOS model/image validation and projection, the injected bounded record decoder,
and the unsupported-platform adapter. There is no second profile store,
dispatcher or hardware-event owner. This adds the first native identity reader;
it does not replace an existing persistence path. The focused test reuses the
existing macOS headless harness and covers owned-copy independence, malformed or
unreadable records, incorrect ownership/backlinks, cycles/count bounds, rebuild
unlinking, changed owner/list/record data, malformed QString storage, wrong role
types, foreign role pointers, mismatched row labels, duplicate identities and Qt
persistent-index invalidation. Remaining live checks are catalog completeness,
representative ID/QAction correspondence, native rebuild/destruction behavior,
and latency on the real catalog. Hardware dispatch remains outside this adapter.

Validation: `bash infrastructure/macos/test-native-command-identity.sh` compiled
and passed with `native command identity failures=0` (November 12). This was a
headless synthetic model/memory fixture, with no Resolve attach, installation,
device access or visible native editor acceptance. Windows compilation was not
performed on this macOS host.

## November 12 recovered operation names and read-only category

Additional offline disassembly of the same thin image links the native selector
handlers to their detector object names: SMART INSERT (`0x1046aefd0`, string
`0x11ce6d601`), APPND (`0x1046af678`, string `0x11ce6d60e`), RIPPLE OVERWRITE
(`0x1046afcbc`, string `0x11ce6d614`), CLOSE UP (`0x1046a90f0`, string
`0x11ce6d625`) and PLACE ON TOP (`0x1046a92e8`, string `0x11ce6d62e`).
The ROLL transaction's native name is `Keyboard Roll` (`0x10469e800`, string
`0x11ce6d542`). This supports operation names without substituting vaguely
related keyboard commands. CLOSE UP callback `0x1046c3800` also references
`Change Y Position` and `Live Zoom`, but context/device conditions prevent
promoting those strings to universally assignable gesture functions.

`SpeedEditorNativeCommands` now describes these six operations and the already
traced Shuttle/Jog/Scroll mode selectors. The stable `speed-editor.native.*`
identities are profile descriptor IDs, **not** native QAction/registry IDs or
callable entry points. Whole press/release operations and mode selectors accept
only a press assignment; the complete Roll begin/dial/end operation accepts a
hold assignment. Directional native labels describe inherited behavior without
authorizing incomplete lifecycle substitutions. Unrecovered gestures retain
honest `Native [gesture] — [physical key]` labels. All other legends remain
unpromoted until native function evidence exists. This metadata does not prove
that Roll preserves playhead position or that any new hardware assignment runs.

`DeviceNativeCommandModel` presents these descriptors under a supplemental
Speed Editor category beside the borrowed native tree. It keeps original native
source indexes and values, rejects writes, and resets its proxy mappings when
the source structure changes or disappears; it neither inserts into the native
registry nor clones the native command catalog. Browser integration remains
responsible for resolving native rows against the original identity catalog and
supplemental rows against these descriptor IDs.

Validation: a headless QCoreApplication fixture compiled warning-clean against
Resolve's Qt libraries and passed 52 descriptor/model checks, including source
insert/remove/move/reset/layout/column changes, source destruction, read-only
behavior and recursive filtering. Reusable checks are in
`tests/core/input-customization/nativecommandschecks.h` and
`nativemodelchecks.h`. No installation, hardware activation or live acceptance
was performed by this investigation; Windows compilation remains unverified.
