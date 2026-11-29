# Native physical family boundaries — 2026-11-28

This is exact-image static evidence, separate from fixture effects and live
acceptance. The current thin Resolve 21.1.1.0010 arm64 image hashes
`801848888e276e40cefcc89011155702ddf67bb6ecfccff4de60ff505685e2a9`.
The retained 22 family bodies (3,211 instructions) and all nine SPLIT adapter
code guards match that image. No native function was executed, capture armed,
profile changed, installation performed, or Resolve launched for this audit.

## SPLIT has a physical source policy as well as a GUI gesture

Raw identity47 selects the case at `0x1009b37a0`, which calls the native held
selector with kind19. Its second jump table selects `0x1009b3db4`. That path
calls `0x1009b2240(device, 1, true)` before sending selector366 and recording
native held kind19. The mode setter sends selector605 **before** comparing the
current mode with the requested mode. Thus native SPLIT stops even when already
in Jog, and switches Shuttle to Jog immediately. Native release clears the held
state and pressed-tree entry; it does not restore the previous wheel mode.

Before the GUI detector recognizes hold, relative wheel input already follows
selector307 because native held kind19 is nonzero. It does not follow ordinary
selector557. `0x10469ed04` records the delta at owner+0x1b0 and considers active
transactions, preview and LIVE states. With an idle owner and no transaction,
preview or LIVE state it normally has no operation to update. Discarding input
is not a universal equivalent for every reachable native owner state.

The existing custom wheel override requests relative Jog without selector605
and restores the previous mode. It is correct for its custom temporary-mode
responsibility, but is not an original-SPLIT source policy. Forwarding stop605
at every custom-owned rawdown would also be wrong: a custom single would stop
playback alongside its assigned action. Protocol mode transitions, deferred
native outcome effects and eventual original native mode state need explicit
coordination. This is implementation work; no external capture is needed to
establish these static distinctions.

`MacSpeedEditorOriginalSplit::Command` implements the resolved native single
body and guarded detector cancellation. Its shared resolver delegates hold and
dial operations to the existing native MOVE session. The focused fixture has
36 checks, zero failures under optimized ASAN (the preceding 31-check adapter
fixture also passed normally). Production resolution leaves effectful Native
SPLIT gestures unavailable until the source protocol is implemented; only its
verified Native double NoAction is enabled. Provisional assembled fixtures
explicitly inject source-protocol readiness and cannot establish that capability.
Those results do not establish the missing physical source policy or full Native/custom parity.

## Direct physical bodies

The following retained native bodies are actual callable implementation seams,
not command-name aliases. Their guards, source/context preconditions and shared
wheel projection still need production integration before general admission.

| Physical family | Native body | Distinction preserved by the body |
| --- | --- | --- |
| CUT | `0x1046b70b8(owner)` | LIVE/Replay branch, Edit/Cut target differences |
| DIS | `0x1046b7174(owner)` | LIVE/Replay branch and actual transition target |
| SMTH CUT | `0x1046b7230(owner)` | LIVE/Replay branch and Smooth Cut target |
| VIDEO ONLY | `0x1046b0120()` | Opposite AUDIO ONLY bitmap chooses media state1 or3 |
| RIPL DEL | `0x1046b0290(owner)` | Native temporary owner+0x334 distinguishes Cut behavior |
| SYNC BIN | `0x1046afea4(owner, pressed)` | Dispatches enum1 only on down, preserving native context |
| STOP/PLAY | `0x1046b9588()` | Cut range-state branch `0x103b34e64`→`0x103ba6a00`, stop branch, event2 play toggle |

These rawdown families have no independent native hold/double detector.
When mixed assignments defer their native press for custom double arbitration,
a long press must still execute the original single once if it resolves Native;
labeling Native hold as unconditional NoAction would lose that action. Ordinary
held-wheel behavior retains pressed-key suppression of selector557 but permits
native Shuttle598/605. Swallowing the entire report is not equivalent. Source
bitmap queries must observe the physical source and effective native sibling
ownership, including held modifiers, without fabricating native pressed entries.

The first three bodies share the LIVE/Replay alternate `0x1046aff4c`; executing
only their ordinary Edit/Cut aliases would omit a reachable branch. This remains
static research/integration work, rather than evidence that a fresh capture is
indispensable.

## Other family boundaries

- AUDIO ONLY single and ordinary Speed Editor hold select media state2 or3 via
  opposite VIDEO ONLY bitmap, then call `0x1058d1944(int)`. Its alternate hold
  creates an AudioLevel transaction when selected-device predicate
  `0x1009b7284`→`0x1009b0240` is true: product0xda11 or cached override
  `0x11d8bf870`. Speed Editor0xda0e alone does not prove that override is false.
- FULL VIEW changes detector flags1/3 and gate0/1 according to live fullscreen
  state. A key-only, fixed double-enable Boolean does not preserve that native
  recognition policy. Its single slot dispatches enum14; the double slot has
  distinct Edit/Cut viewer and event1 behavior.
- ESC single posts a genuine Escape down/up lifecycle and can enter shared
  preview cleanup `0x1046b066c`; native double dispatches enum0 Undo. A QAction
  alias does not reproduce the single or cancellation boundary.
- ROLL flags7 double result2 and double-hold result4 differ. Result4 enters UI
  kind14 through `0x10469e250`; this is not the existing ordinary ROLL adapter.
- AUDIO LEVEL flags7 double result2 dispatches enum15; double-hold result4 sets
  an alternate operation state. Every physical edge also updates Cut state via
  `0x103b439d8`. Ordinary AudioLevel transaction support does not cover these.
- IN/OUT native single callbacks inspect the opposite pending timer for paired
  Clear Both. `0x10469be04` additionally handles active native trim/roll targets.
  Independent Clear In/Clear Out commands cannot stand in for the chord.
- SMART INSERT, APPEND, RIPPLE OVERWRITE, CLOSE UP, PLACE ON TOP, SOURCE
  OVERWRITE and nine CAM keys share kind6/7 preview cleanup. The source
  reservation and missing-target cancellation boundary described in
  [the CLOSE UP audit](speed-editor-close-up-boundary-20261128.md) therefore
  affects fifteen keys. This is separate from straightforward one-shot work.

The machine-readable 43-key matrix, current-image comparisons, retained source
references and focused disassembly are under
`build/speed-editor-complete-mapping-20261128/native-families/`. In particular,
`split-wheel-onset-findings.json` and `raw-key-cases.json` retain the rawdown
jump-table evidence. The latter lists normal canonical identities; native
alternate keymap `0x1009b3f24` must not be silently assumed absent.


## Source-bound stop completion boundary

The mode setter's `notify=true` path acquires the native thread-context lock,
checks context+0x46c0, obtains the current SyManager and queues selector605 with
value0. The context enter/get/leave functions are `1012f0a34`, `1012f0cd4` and
`1012f0c40`. They establish native lock/context ownership; they do not themselves
stop playback. The mode comparison follows this path, so an equal Jog mode must
not skip the stop request.

SyManager's enqueue `1014869f4` and pop `101486f3c` each have one DATA vtable slot
(`11d328220` and `11d328228`). A focused direct-branch scan of the current entire
`__text` finds no direct callers bypassing those virtual entries. The queue owns
24-byte nodes containing two links and selector/value, with no physical source
or assignment epoch. After six matching selectors are pending, enqueue deletes
the oldest matching node even when value coalescing is disabled. Consequently,
605 ordinals, queue length or a later unrelated605 cannot identify completion of
a specific source request. The mutex at SyManager+0x158 is nonrecursive. Calling
original enqueue/pop while retaining that mutex would deadlock.

There is a concrete nonintrusive-code-patch route for identity correspondence:
serialize the existing enqueue/pop brokers outside the native queue mutex, bind
a scoped source ticket to its actual appended node, and identify the actual
head before pop. Eviction must retire the exact ticket before allocator address
reuse. Native owner destruction also needs retirement; the two destructor DATA
slots `11d3281d0/1d8` are the only direct callers of its actual destructor. The
list destructor's other direct callers are constructor cleanup. Queue clear
`101486b94` is called only inside enqueue and removes a different selector family.
These facts support implementation work; they do not mean a correspondence
broker has been implemented or installed.

Completion of native selector consumption alone is insufficient. The primary
consumer `102d06018` may execute a context-specific branch synchronously or post
a real `UiColorPanelTransportEvent` to the GUI. The second consumer `102d02d94`
uses the same native reader slot but has a separate inline event factory. The
existing armed observer only recognizes the primary reader. Native postEvent
uses import slot `11d29bee8`; the primary factory tail call retains caller LR
`102d077c0`, and the second posts with LR `102d03074`. Both event factories keep
the real selector/value payload. No payload tagging or invented605 value is
justified.

The actual stop effect is inline in `UiColorPanelImp::customEvent`,
`102d18fac..102d19d7c`, at DATA slot `11d3bfaa0`. It includes per-page stop, rate
and last-selector bookkeeping, alternate playback target handling and UI reset.
The callable per-page stop helper `102d1a094` is only part of that behavior. A
queued continuation behind the event establishes posting order, but not native
completion if the handler enters a nested event loop. Exact completion can be
bound to the actual native event pointer at postEvent and to return from the
unchanged customEvent entry. Event destructor DATA slots `11d3d5038/40` provide
undelivered-event retirement: their verified bodies only call the base QEvent
destructor and, for the deleting variant, operator delete. They have no wheel
payload invocation. Receiver destruction, native exceptions, nested dispatch,
node/event pointer reuse and stale source/context tickets still require actual
implementation and assembled regression coverage.

The remaining source API must receive the real report registration generation,
input epoch and press episode plus an eligibility token owned by the shared
runtime. It must run source mode changes through the existing report broker and
commit permanent Jog through the existing wheel override owner. Selecting the
current native device from the GUI is not an equivalent source binding. This
source protocol remains unimplemented; the full Native/custom experience is not
admitted. The source protocol evidence does not require another button capture.
Its concrete addresses, direct-reference lists and nine additional exact-image
guards are retained in `native-families/source-protocol-findings.json` and
`source-protocol-guards.json` under the build evidence root above.

A subsequent activation audit found a race in the simple outer-serialization
proposal: a native call already past an exchanged data slot may still mutate
the queue outside that mutex. It cannot be enabled without proved quiescence.
Two stronger identity boundaries are statically exposed: enqueue's successful
virtual unlock (`11d2b9b60`, return site `101486b58`) sees the exact new tail
while the native queue mutex remains held; pop and eviction pass their exact
node to the native operator-delete import (`11d2b69c0`, return sites
`101486fa8` and `101486b0c`). These would permit exact correspondence even for
calls already inside native code, preserving each original call. They have not
been hooked or implemented. The shared mutex-unlock slot is also used by native
device locks, so existing strict pointer guards must recognize an owned lease
explicitly if this route is used.

The bounded consumer-sharing prerequisite is implemented: the native consumer
bridge now owns original reader/pop/unlock forwarding, and a shared consumer
lease owns the three DATA slots. The operation observer subscribes to the bridge
and retains its separate detector-observation lease. Its old independent reader,
pop and unlock ownership was removed. The existing observation fixture plus
independent subscriber coexistence checks passes normally and with optimized
ASAN; disarming capture leaves the delivery subscriber active. No source ticket
or new transport interposition is installed by this extraction.

### Source correspondence implementation checkpoint (not enabled or live accepted)

The later lock-owned identity approach is now implemented in focused platform
modules. `speededitornativenodeownership.h` observes the exact appended node
before the existing queue mutex unlock, and its exact removal before unchanged
native delete. `speededitornativetransport.h` owns bounded correspondence from
runtime eligibility through that node and its actual posted native event.
`speededitornativetransportdispatch.h` forwards the verified reader, event and
lifetime boundaries. `speededitornativetransportlease.h` owns their DATA leases.
The existing enqueue broker remains the sole enqueue owner. Its reusable slot
reference owner moved unchanged to `nativesharedpointerlease.h`; the old nested
implementation and its callers were replaced. The native frame save/restore
ABI is shared in `speededitornativeframe.h`, replacing duplicated assembly.

This implementation does not change native queue payloads, fabricate native
transport events, drain the native queue, or borrow an unrelated605. At the
actual pop of an expired owned605 node, its copied selector becomes the verified
empty result before native consumer dispatch. An already posted native event is
checked again immediately before its actual native handler. Its destructor is
forwarded unchanged. Node eviction, node/event reuse, native owner destruction,
consumer reentry and handler exceptions retire the corresponding request.
Primary-consumer completion without a Qt event is recorded as native processing
returned; it does not assert that playback changed. Secondary completion requires
its actual posted event. An unobserved enqueue is unavailable, not an invented
NoAction acknowledgment for the setter's separate context-gated branch.

`speededitororiginalsource.h` joins the shared runtime's `SourceRequest` with the
existing report registration runloop and provisional wheel-mode authority. It
uses the actual input generation, episode and shared eligibility; it never picks
a GUI-selected device. Existing report routing alone provisions, commits and
rolls back Jog. Permanent commit occurs only after the exact native processing
receipt and current physical/context eligibility. Destruction cancels each
provisional token and retains correspondence/leases until any already queued
native work is retired. A queued runloop task must acknowledge retirement once
it cannot execute; source teardown cannot guess that an in-flight setter stopped.
This scheduling acknowledgment is being verified with the report-broker owner.

Verification at this checkpoint: native transport correspondence74 checks and
actual callback dispatch20 checks pass with optimized AddressSanitizer. The
source coordinator's initial30 checks pass with optimized AddressSanitizer;
additional queued-task retirement regressions are being added. These tests use
real routing/correspondence implementations with simulated native effects. They
do not establish native hardware effects. Native forwarding27 checks and the
ESC wheel fixture36 checks still pass after the frame/slot extraction. The
supported image was rechecked for all newly used ranges; transport lease guards
include the two complete consumers, event factory, actual handler, native event
and queue-owner destructor thunks and postEvent import stub.

Effectful SPLIT and the remaining Native families stay gated. This source
protocol is a prerequisite, not proof that their physical source bitmap,
pre-hold wheel behavior and branch-specific lifecycle now coexist correctly.
A further required mode-intent gap was identified: an unowned native function
such as ROLL may select permanent Jog while a custom mode has saved Shuttle.
The existing wheel override must observe and commit that real native intention,
otherwise a later profile change can incorrectly restore stale Shuttle. Explicit
mode buttons alone do not cover this path. Source-scoped provisional Jog must
remain distinct from such unowned native selection. No installation, Resolve
launch, runtime capture or user profile change occurred for this checkpoint.

### Verified mode-intent exit and explicit Native NoAction receipt

Further focused static analysis resolved `1012f0c40 -> 1012f0c54`: its final
virtual unlock restores caller x19/x20 before tail forwarding. The context
manager constructs its +0x28 lock through `1001080dc` at `1012f060c`, so this
uses the same nonrecursive mutex unlock slot as queue/device locks. With caller
LR `1009b22d4`, the saved registers identify the physical native device and
requested mode for every successful notify=true branch, including native gates
which do not enqueue605. Current-image guards for the setter, context-manager
constructor and both exit helpers are retained in
`native-families/native-mode-intent-guards.json`.

The shared mutex slot owner moved from node correspondence into
`speededitornativemutexlease.h`. Queue identity and the read-only mode-intent
projection subscribe independently. `speededitornativemodeintent.h` projects a
revision and requested mode for an immutable registration/device; it never
changes a native mode. Its snapshot must be taken under the actual native device
lock with actual mode and Scroll alternate state. Existing wheel ownership must
consume this in every reconciliation, including profile cleanup. Source-scoped
provisional setters suppress this projection so they cannot prematurely commit
permanent native intent. Integration of the projection into that authority is
being completed by the wheel-mode module owner.

The exact exit also supplies an explicit `NativeNoAction` receipt for a managed
source scope: source device and requested Jog must match, there must be no
attempted enqueue, the shared enqueue DATA entry and original target must still
match, and the unchanged native setter must return successfully. The verified
body has no other successful exit from its notification block. Missing exit,
foreign forwarder, wrong device/mode, a started enqueue without an owned node,
or contradictory queued action all fail. `Emission::None` still fails; absence
alone remains insufficient. This supersedes the earlier checkpoint's remaining
unimplemented no605 branch. Correspondence now passes95 optimized ASAN checks;
source orchestration passes37 before the cleanup acknowledgment extension.

The shared native frame helper now provides a caller-LR fast path for unrelated
Resolve unlock, operator-delete and postEvent calls. These paths use x16/x17 only,
leave arguments/LR/stack untouched and tail-forward directly without a C++
observer or mutex. Only verified native caller PCs build the128-byte frame.
The immutable original/PC tables remain pinned for in-flight entries after lease
release. An actual compiled ARM64 fixture passes8 optimized ASAN checks for both
paths, argument/callee-register/LR preservation and immutable table rejection;
its generated disassembly confirms the unrelated branch precedes stack writes
and any BL. No performance measurement is inferred from this inspection.
The mode-intent projection passes13 optimized ASAN checks. A fresh verification
of37 literal native guard ranges matches the unchanged supported image hash in
`native-families/implementation-guards.json`.

Source cleanup now uses the report routing completion acknowledgment rather
than a void cancellation call. The coordinator retains pending metadata and its
native leases until both native-node/event retirement and mode-cleanup completion
are acknowledged. Failed cleanup scheduling remains an explicit logged/status
failure; it never means the saved native mode was restored. Queued source work
also needs its scheduler retirement acknowledgment, since a callback could
already be inside the native setter. A scheduling exception cannot fabricate
that acknowledgment. The source coordinator passes48 optimized ASAN checks,
including pending cleanup after node removal, failed cleanup status, callback
retirement before execution and a late callback after scheduler exception.
`cancelPending()` is provided for the runtime's release boundary, before the
report registration is relinquished. Registration-retained cleanup remains the
report broker's responsibility. Effectful SPLIT resolver outcomes now truthfully
require the source protocol whenever its explicit capability is supplied; the
production default remains disabled. Its focused fixture passes41 optimized
ASAN checks. No installed/loaded/live acceptance status changed.

### Native physical-source continuation (2026-11-28)

`SpeedEditorNativeDeviceAccess` now owns the existing verified callback-loop,
device identity and nonrecursive-lock boundary. WheelMode delegates that access
and retains calibration/mode/alternate behavior; the old identity/preflight/lock
implementation was removed from WheelMode. PhysicalPolicy reuses the same
boundary, with no additional device lifetime, pressed-state or profile owner.
The wheel fixture remains shared and passes188 optimized ASAN checks after this
extraction.

`speededitornativephysicalpolicy.h` reads the original native DOWN context/TLS
gate, global suppression, guarded native logical remapper, Replay masks and
locked native pressed-key/chord policy. The remapper configuration keys decode
to `Local.Debug.SimulateSpeedEditor` and `Local.Debug.SimulateReplayEditor`;
SMTH CUT can therefore mean logical67 rather than17. The native Replay predicate
is relevant for logical28–30 **and97**. Its known fallback virtual entry is
100c01e80→100c01d24; a dynamically supplied external provider is explicitly
unknown, never invoked through an unverified vtable. Existing-device initial
observation requires actual pressed-tree membership; after native forwarding,
actual absence can establish no native pressed ownership. Neither reads private
state by writing synthetic keys nor executes the raw native DOWN handler.
The focused injected-reader fixture passes648 optimized ASAN checks; this does
not execute Resolve's actual TLS/remapper/predicate bodies. The production
report coordinator now supplies the reader and reconciles unowned keys after
native forwarding. Native original effectful capabilities remain gated.

Two remaining assembled boundaries are explicit. First, owned keys omitted from
native reports are absent from the native pressed tree; two owned Native-winning
outcomes cannot independently infer admission from that empty tree. Their
existing filter episode metadata must supply a coherent logical projection.
Second, native parser1009b2e38–2f04 uses sorted symmetric difference1009b7f18
of old/new raw key sets: UP and DOWN interleave in ascending raw-key order.
A new DOWN prediction made before an earlier native UP still sees stale native
tree state. Combined key/wheel packets with an unknown gate also require correct
ownership arbitration rather than blindly yielding a custom dial. These are
unimplemented routing boundaries, not claims that more user captures are needed.
Retained `report-parser.asm` and `key-set-difference.asm` establish the ordering;
new focused current-image `physical-down-full.asm`, `physical-pair-table.asm`,
`physical-triple-table.asm`, `physical-remapper.asm` and fallback predicate views
are under the existing `close-up-boundary` evidence utility directory. They were
produced with the explicitly recorded ordinary LLVM fallback, not REA runtime.

ModeIntent now exposes read-only explicit selection receipts. At the already
verified notify TLS-exit seam, x29 is the native mode setter's frame and its saved
caller LR at+8 identifies the physical mode-selector common path1009b3958.
A separate atomic selection stamp in the existing registration projection
survives a later held-function Jog request in the same report. Missing/foreign
frames cannot manufacture selection; managed source scopes suppress it.
Seventeen optimized ASAN checks cover these receipts. A receipt establishes an
explicit native request, not hardware write success; actual mode/alternate
readback remains the existing wheel authority's responsibility.

Native source correspondence also binds the immutable mode-intent revision and
source device alongside core and provisional-lease eligibility. A real unowned
native mode request therefore retires the exact pending605/posted event before
another report has reconciled the wheel lease. The transport fixture now passes
105 optimized ASAN checks, including revision-only retirement with both original
eligibility atomics still true. Source orchestration remains48 checks. Guard
verification is recorded in `native-families/physical-source-guard-audit.json`.
Installation, loaded-image and hardware acceptance remain unchanged/unverified.

Follow-up resolves the earlier dynamic-predicate uncertainty: Fairlight loader
100bf4970 allocates a136-byte **Resolve-owned** wrapper at100bf4b08, constructs
it with the same100bfd864 and stores its secondary interface at11df75ac0 before
passing it into the DLL. The queried provider is therefore the known wrapper,
not a DLL-provided vtable. PhysicalPolicy now accepts either existing heap or
static wrapper only when vptr11d2f23c0 and slot+118→100c01e80 match. The guarded
body100c01d24 ignores its receiver and can be called without retaining or
re-dereferencing the borrowed wrapper. An absent or foreign wrapper remains
unknown. This supersedes the preceding paragraph's supposed external-provider
implementation gap; no Fairlight runtime capture or adapter is necessary.

The original report parser also admits only one active native device:
1009b2bc0–2bf4 ignores this source if manager+0xa0 names another device with
nonzero pressed-count(+88) or held-kind(+a0). PhysicalPolicy now projects this
existing gate on the verified native callback loop, without changing manager
selection or retaining the other device. Its fixture passes656 optimized ASAN
checks including active/idle/unreadable predecessor sources. Initial observation
still uses actual pressed membership. Fifty literal guard ranges match the
supported image in the updated physical-source audit.

The mode-writer lock audit exposes a further unresolved boundary. Physical
native callers hold device+30, but GUI helper1009b76a0 only reads manager+0xa0
and tail-calls the setter. Its GUI callers can write mode without that lock.
The full supported-image direct-branch audit is retained in
`native-families/mode-writer-callers.json` (35 relevant branches). In addition,
GUI AUDIO hold slot1046c5f64 calls Jog with **notify=false**, skipping the TLS
receipt entirely. Same-mode Scroll toggles+c0 and returns without the LED path;
hardware failure has another return. Therefore neither notify exit nor LED
entry is a universal writer-completion seam. The capture comment no longer
claims all native writers share the device lock. A pending intent cannot be
classified as failed merely because its subsequent write has not happened yet,
and an after-return receipt alone does not serialize an unrelated new GUI write
against an OpenGate temporary write. A verified common setter boundary and
lock-order/reentrancy treatment remain native integration work. No inline code
patch, new runtime capture, installation or claim of completed source protocol
was made for this unresolved boundary.
