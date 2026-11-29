# Complete Speed Editor mapping pass

Latest November 28 scope: complete the full mixed Native/custom implementation
before another candidate installation or Jordan acceptance request. The current
[continuation ledger](speed-editor-mixed-native-continuation-20261128.md) records
the 43-key/gesture/context matrix and the still-failing production capability
gate. New fixture results, source-protocol work and installation/live evidence
are separate. The historical three-button checks below are not the completion
contract and are not a request for another partial user test.

November 28: repair `1549b74` is installed with exact 3e9f096 rollback; all 18
managed files/signature verified and settings unchanged. The full timeline suite
passes both baseline and repaired builds. Restart and live mapped-action checks
remain pending. This supersedes the installation state below, not the outstanding
mixed Native/custom gesture requirement. See the repair ledger for receipts.

Live assignment failures on loaded 3e9f096 are being repaired in
[assignment fidelity repair](speed-editor-mapping-repair-20261123.md): duplicate
native report subscription, lost assignment destination, canceled selection,
ESC Native wheel admission, and Mouse Pointer's nonfunctional menu-only route.
Earlier passing fixtures do not establish that these reported behaviors work.

Current implementation update: [ambient saved-profile activation and native
operations](speed-editor-ambient-runtime-20261123.md). Automatic existing-device
adoption/readiness and eight continuous native functions are implemented and
compiled; assembled runtime has 663 passing optimized ASAN checks. Mixed
Native/custom original gestures remain incomplete. This supersedes the older
unresolved-operation/adoption implementation notes below, not their live gaps.
Candidate 3e9f096 is installed with exact ab41bd5 rollback and 18 verified files.
Profiles are unchanged; installed hardware acceptance and complete-task acceptance
remain outstanding. The linked ledger contains the receipt and settings distinction.

Earlier November 23 installation: clean universal ab41bd5 includes the wheel
lifetime repair below plus the internal native operation observer. Eighteen
managed files and strict signature verified; profiles/settings unchanged; prior
working 2628793 rollback preserved. Resolve requires restart, capture remains
unarmed, and new native operation callbacks are not live accepted. See
`speed-editor-native-operation-observer-20261123.md` for the exact receipt and
remaining mixed-gesture/native-operation execution boundary.

## November 23: retire wheel commands when their assignment ends

The raw report owner now stamps wheel events with a per-device ownership revision.
The existing callback queue and command delivery checks reject stale revisions;
the existing wheel-step accumulator also drops the previous fraction. Releasing
a held-wheel action, changing modifiers, selecting another mode, or entering a
native held operation retires pending motion. A modifier/native operation that
starts and ends between GUI polls still invalidates old motion. Releasing a
latched mode button alone does not retire that mode. HID slot reorder and activity
on another device do not retire the current wheel assignment.

This intentionally discards any undelivered motion belonging to an ended
assignment, including a short held-wheel episode completed before GUI delivery.
It prevents edits from continuing after release or under a new assignment. It
does not undo already delivered commands or change native report forwarding.
Live feel/latency remains to be tested; no universal frame/dB conversion is inferred.

Verification: the new report-lifetime regression fails on the previous filter
for modifier changes, modifier round trips and native mode exit. Updated filter:
4,601 checks, zero failures, including 940 captured reports covering all 43 keys
and 296 wheel records. Assembled committed profile → report → context → command
runtime: 86 checks, zero failures under optimized ASAN. Callback routing also
passes optimized ASAN, including the small-stack regression.

Responsibility review: `SpeedEditorReportFilter` remains the only owner of
physical ownership; `SpeedEditorWheelSteps` owns fractional accumulation;
`SpeedEditorGestureRouter::Input` carries the immutable identity; the macOS
runtime adapter transports it through the existing port. The old epoch-only
wheel validity check is replaced, with no duplicate state writer/controller.
Focused behavioral tests reuse the existing report and whole-runtime fixtures.
Windows has no physical runtime caller of this port and remains unverified.

Native MOVE/ROLL/AUDIO LEVEL effects have been measured, but their callable GUI
transaction preparation/end/cancel interface remains unresolved. Native/custom
mixed gestures still require that interface; ordinary custom command mapping
tests are not evidence that this gap is closed. The installed build remains
2628793. No install, main merge, push or new live capture accompanies this change.

User scope: make the entire setup mappable through the existing saved-profile
editor, preserving native behavior where not overridden. No new capture of
nothing/one/multiple selected items is needed to identify physical input.
Those are command-effect acceptance cases, not prerequisites for input identity.

Required assembled flow:
1. Every physical button is identified independently of its current function.
2. Single, double, hold and held-wheel left/right assignments use the saved profile.
3. Any chosen supported button may select a persistent wheel mode; native mode
   selection exits it. A held-wheel mapping is temporary and returns on release.
4. A designated modifier changes other button/wheel assignments while held;
   release returns to ordinary mappings. Profile changes retire pending input.
5. Page/panel context follows the native keyboard model; custom command dispatch
   respects availability, selection and focus without changing the user's focus.
6. Native assignments retain native gesture timing and continuous operation
   lifecycles, including AUDIO LEVEL and TRANS DUR. No generic timing guess is
   inserted into unmapped input, and native commands must not fire alongside custom ones.
7. Runtime status, previews and saved assignments agree. Unsupported native
   execution paths remain explicit, never presented as active merely because
   their editor/model/fixture supports saving them.
8. Fixtures replay captured physical input and verify ownership and dispatch;
   installed live acceptance separately exercises ordinary use, context/selection,
   disconnect, profile switches, and return to Native.

Current evidence: 43 unique physical keys across the full and missing-button
captures. Name coverage and all native dispatch families still require source-
anchored catalog checks. Native ordinary wheel emits no navigation while pressed
key count is nonzero; therefore enlarging the six-button enqueue whitelist alone
cannot provide generic hold+wheel mappings. Native-held BEGIN/UPDATE/END provide
an additional proven boundary, with physical owner distinct from operation kind.

Production responsibilities to preserve:
- Profile/bindings: authoritative committed configuration and inheritance.
- Admission: eligibility for the platform's proven execution capabilities.
- Gesture interpretation: custom gesture state only, distinct from persistence.
- Native input adapter: physical identity, ownership, native bookkeeping and safe release.
- Command dispatcher: existing native command execution in its valid context.
- Runtime coordinator: wires profile, input and dispatch; does not implement them.

The last installation recorded by this branch was capture23095dd, with its recorder
OFF at the last acceptance check; this is not a fresh observation of the current
Resolve process. Accepted main6a137e2 and previous transactions are retained. The re-arm capture's wheel failure is still
an open issue; don't promote that candidate as transparent wheel acceptance.
No installation or full-mapping acceptance is claimed by this planning ledger.

## Resumed acceptance inventory — November 20

This inventory includes Jordan's UX notes as well as runtime work. A working
component does not close an assembled-flow or hardware acceptance item.

| User experience | Current evidence | Remaining acceptance |
| --- | --- | --- |
| Clicking the chassis or the selected key must not make the assignment area disappear | Diagram selection now stays selected on both; assembled selection/layout fixture passes at 100% and 150% | Live Resolve selection and scale stability |
| Resizing the diagram is intentional, via a remembered horizontal divider | Existing persisted vertical splitter and scalable diagram | Live restore at Jordan's chosen size; no selection-driven resize |
| Primary command on the top face, double command on the front face; wrap, then ellipsis, full tooltip; Disabled displayed | Existing diagram/assignment preview implementation and UI fixtures | Verify final native/context labels and actual active LED state with runtime |
| Readable command field, nearby remove button, Native/Disabled/Custom selector; immediate reassignment after removal | Existing assembled context/assignment fixture passes; profile save/replace runtime fixture passes | Live native model removal/reassignment without reopening |
| Native assignments show their actual command and reveal it in Commands; native Speed Editor category | Existing semantic catalog and gesture-specific naming/reveal tests | Catalog is incomplete; native held transactions are not interchangeable one-shot commands |
| Five action rows per Application/page/panel; both wheel directions together | Existing context assignment tree and fixture | Actual native context routing and inheritance at runtime |
| Context dropdown and context row synchronize the diagram | Live/manual provider, pre-editor focus capture, one preview state owner; 17 optimized ASAN checks pass | Live Resolve native focus and unavailable-context behavior |
| Convert any key to modifier, explain Shift/Control-like behavior; show affected keys on removal | Existing role UI/dependency warning | Arbitrary physical modifier operation, including same-report button combinations |
| Removed modifier groups disappear; restoring modifier restores saved assignments | Updated rows and tooltip preview; assembled UI fixture passes | Live acceptance; stored profiles remain unchanged by hiding |
| Chosen buttons, not hardcoded Smart Insert/Append, execute the active saved profile | Existing single-command acceptance is limited to six input families | All 43 raw identities, doubles, holds, modifiers and mode routing |
| Double-only CLOSE UP runs Full Extent Zoom without inserting clips | Paired-input suppression and native-detector-port fixture pass | Actual native detector + new raw ownership + command dispatch assembled live |
| Hold a key for temporary directional wheel commands; release restores behavior | Native held-operation evidence retained | Raw wheel ownership, scale/accumulation, modifiers, direction reversal, native restoration |
| Persistent custom mode, native Jog/Shuttle/Scroll exit, modifier alternate mode actions | Profile/schema support exists | Physical runtime integration and mode transition tests |
| Native Audio Level/Transition Duration/Roll and IN/OUT chords remain intact when unmodified | Captures and native implementation evidence retained | Mixed native/custom ownership and live effects with actual selection |
| Native single/hold can coexist with a custom double on one key | Not implemented by whole-button suppression | Verified per-gesture native execution/lifecycle; must not advertise as working |
| Configurable repeat while held | Version 4 profile setting, Hold-row checkbox/rate, native hold onset, bounded scheduler; assembled runtime/profile fixtures pass | Live rate/feel and cancellation; no replay bursts after stalls |
| Separate context-shortcuts panel and live input animation panel, rendering only while visible | Independent flat panel entries and lazy surfaces; shared resolver and visibility-scoped raw activity observation implemented | Assembled caller flow passes, including Color-first opening and actual page switching; live Resolve acceptance remains |
| Drag commands onto single/double key zones with previews | Explicitly deferred by Jordan until assignment flow works | Keep deferred; wheel-direction drag is also deferred |
| Switch profiles without rebooting the device | Accepted limited single-command profile switching | New raw callback startup/reconnect and both USB/Bluetooth acceptance |

### Current input-boundary decision

The six-key native queue adapter cannot handle arbitrary modifiers: native chord
filtering can discard a second key before it reaches that queue, and mode/held
families take other paths. The next adapter filters only custom-owned keys in a
copied raw report before native interpretation. Unowned bytes retain their native
path. Custom-owned keys deliberately stay outside Resolve's native pressed set;
the mapper owns those complete episodes. Ownership is latched through release
even when a profile changes. This departure was described to Jordan before coding.

Raw parser/callback evidence is retained under
`build/speed-editor-button-ownership-20261120/`. Filtering wheel records before
event creation avoids reinterpreting old queued native movement as custom input.
Native event destruction itself invokes wheel payloads; dropping/deleting a queued
event is not a safe substitute. The lifecycle audit is retained under
`build/speed-editor-hold-wheel-evidence-20261114/wheel-lifecycle-20261120.json`.

Registration currently proves only new device callbacks. Adoption of an already
connected unwrapped device, USB/Bluetooth parity, native jog sensitivity, mixed
native/custom gestures, and live cancellation remain explicit gaps. This work
does not authorize closing the user's Resolve session or installing a partial build.

### Verification so far (November 20)

- Native event forwarding: 27 checks, zero failures. Exact return-site matching
  now also handles negative image relocation without accepting nearby addresses.
- The old six-key native queue routing controller and its fixture have been removed;
  raw report ownership is now the only production custom-input path.
- Gesture router: zero failures for cancellation, duplicate edges, device isolation,
  stale callbacks, bounded delivery and bounded recognizer storage. Native bridge
  compiles and rejects a non-Resolve process; this is not live timing acceptance.
- Command runtime and existing admission fixtures: zero failures.
- Assembled customization fixture: zero failures, including removed-modifier
  hiding/restoration and sticky chassis/key selection at both tested scales.
- Exact-context adapter: 28 optimized ASAN checks and identity fixture pass;
  integrated through native priority and qualified command dispatch.

### Integrated evidence — November 21

- Whole raw report → committed profile → gesture/modifier/context resolution →
  QAction fixture: **74 checks, zero failures under optimized ASAN**, including
  repeat rate, no catch-up bursts, release/wheel/modifier/context/disconnect cancellation.
- Report filter: **4,595 checks** plus replay of **940 captured records** covering
  all 43 physical IDs and 296 wheel records. Native recognizer timing is substituted
  in the assembled fixture; actual Resolve detector timing is not live accepted.
- Shared report broker/wheel integration: optimized ASAN pass. Capture/rearm,
  input-activity, native wheel access and native-context fixtures pass.
- Probe coordinator: **10,041 checks, zero failures** with macOS watcher access.
  The sandbox run could not receive its watcher event; no capture was armed.
- Native labels/category: **301 checks, zero failures**. Sixteen whole-operation
  descriptors, fourteen exact extra gesture names, 38/43 named operation families.
  Five direct-handler families and unresolved gestures remain qualified, not guessed.
- Profile editor with repeat assignment/replacement/disable: pass with display access.
- Final full helper built for **arm64 and x86_64**, including cross-page monitor
  ownership, quit cleanup, refresh cadence, final wheel guards, 38/43 naming and
  shared active-assignment discovery.
  Physical mapping remains ARM64/exact-image only. This build was not installed.
- Numbered Native-entry assembled fixture: zero failures with display access.
  Separate monitor caller-flow fixture passes under optimized ASAN: first opening
  from Color, actual Edit/Color switching, flat entries, modifier/context labels,
  physical pulse/wheel animation, hide/minimize suspension, retained-window recall
  and balanced observer leases. Existing caller-flow cases also pass.

The supported runtime boundary is complete custom ownership of a control. A custom
double with the same key's original Native single/hold remains **unimplemented**.
The native release path requires pressed-tree membership, and native held actions
have additional UI setup/cleanup. Raw replay cannot substitute for that lifecycle.
Evidence: `build/speed-editor-button-ownership-20261120/mixed-native-gestures/`.

Organization review: shared core owns physical report decoding/filtering, profile
inheritance, native-recognizer sessions, bounded wheel steps/delivery/repetition,
and presentation. macOS owns verified native callbacks, modes and context access.
The old enqueue routing implementation and borrowed-observer branch were removed.
The callback broker is the sole registration owner; capture and mapping acquire
independent leases. `OwnedPanelSurfaces` replaces the coordinator's repeated
input/color special cases and registers monitors through existing panel sessions.
Application-wide monitors use the main window as their existing session owner,
so page changes do not hide them; native page-owned panels retain their original
owner. No second visibility controller was added. Profiles remain the sole settings
writer. Runtime dispatch and monitor projection
reuse `SpeedEditorRuntimeBindings`; monitors do not execute commands.

Windows receives default unavailable live providers and retains manual context UI;
Windows compilation and live behavior have not been verified. No new installation,
main merge, push or publication has occurred. Do not infer current loaded state.

The last installation recorded in this branch remains the November 14 capture
candidate. No November 20 installation, main merge, publication or hardware
acceptance has occurred. Do not infer the currently loaded build from this ledger.

### Remaining native gesture boundary

The bounded lifecycle follow-up found that native hold cleanup resolves the current
UI target rather than retaining the original target; it can reject the original
key owner or leave held state uncleared if the target disappears. A native held
transaction cannot safely be reconstructed by calling only its update function.
Physical registration identity is already captured; another full button tour
would not resolve this gap.

A second approach, intercepting only native double callbacks, was also checked.
CLOSE UP's native detector has no double callback. SMART INSERT can execute its
single action on first down in some contexts, and its double slot includes
reconciliation. Queued selector/value records and zero-argument detector signals
do not preserve physical registration/profile epoch. A generic late replacement
would therefore leave either unwanted edits or ambiguous cancellation.

Evidence is retained under `build/speed-editor-button-ownership-20261120/` in
`mixed-native-gestures/lifecycle-followup/` and `resolved-slot-alternative/`.
These are bounded static findings, not observed live execution. Remaining proof
requires a native operation's complete preparation/end/cancel and target lifetime,
including release or page/project target disappearance while held. Whole-control
custom mapping fixtures do not close that requirement.

### Follow-up: dormant context admission and prepared observation

The admission review found one remaining removed-modifier edge: a Native key
with only retained modifier assignments inside a page context could be reported
as unsupported. The existing binding model now enumerates effective assignments through its own
resolver. Native-only classification, command catalog discovery, and context
requirements share that enumeration. Dormant modifiers and former button roles
therefore cannot trigger unavailable catalogs or unnecessary context requirements.
Restoring a modifier reactivates its stored validation and command; no profile
data is deleted. All 74 whole-runtime checks pass under optimized ASAN, including
remove/re-enable/remove through raw reports, unavailable context, a platform with
no context provider, and a failing catalog containing only dormant commands.
The focused admission, binding and command-runtime fixtures also pass. The older
command-runtime assertion was updated to require exclusion of dormant commands,
matching the new assembled removal/reactivation coverage.

A focused CLOSE UP lifecycle observation is prepared, not armed, under
`build/speed-editor-button-ownership-20261120/mixed-native-gestures/lifecycle-observation/`.
The guarded script, runbook and coverage checker passed syntax and 23 offline
checks. It has a fifteen-minute ceiling and bounded records, never invokes native
operations, and detaches its owned entry listeners on stop/error. Frida listeners
are active instrumentation and add timing overhead; these checks are not a live
ABI or lifecycle result. Local Frida device discovery succeeded without attachment.
The next capture requires the user at the physical device, Native selected, and
a disposable timeline; no full button recapture is needed.

### Registration boundary review

Native-to-custom profile switching retains the shared callback registration and
publishes new mappings; a wrapped device does not require a reconnect. Startup
still has an unobserved ordering gap: ControlService starts after a two-second Qt
delay, so an already-registered device can predate interception. The focused native
re-registration method preserves the HID device, buffer and context without
changing mode or runloop, but safe late adoption lacks a verified current-callback
owner, native object lifetime/runloop lease and in-flight delivery synchronization.
Calling the broader device discovery path would destroy/recreate the device and
reset Jog, so it is not an acceptable adoption shortcut. No such calls were made.
Evidence: `build/speed-editor-button-ownership-20261120/late-registration-adoption/findings.json`.

Native command naming now covers 38/43 operation families, including verified
Dissolve and Smooth Cut menu labels. Further context-specific evidence is recorded
for CUT, TIMELINE, VIDEO ONLY, STOP/PLAY and RIPL DEL. These have distinct state or
page-dependent paths; family labels must not imply universal transferable commands.

Follow-up organization review: active assignment discovery moved into the existing
`SpeedEditorRuntimeBindings` resolver. The recursive raw-JSON command scan and
blanket stored-context gate were removed; immutable command projection and
admission consume resolved outcomes instead. The runtime coordinator changed only
its discovery argument to the complete profile. No persistence writer or secondary
inheritance model was added. The new dormant-mapping checks reuse the assembled
raw-report fixture and its requested-command catalog; acquisition counters and
controlled catalog failures make stale command discovery observable. Shared APIs compile through the macOS helper;
Windows build/live verification remains outstanding.

### November 22: native MOVE/audio measurement requested

The next capture now includes native SPLIT/MOVE and AUDIO LEVEL with the wheel.
[Measurement contract](speed-editor-move-audio-capture-20261122.md) records the
operator flow, actual-result API sampling, raw input correlation and limits.
Future requested work: latch MOVE as a mode while clips are selected; establish a
separate clip-up/down-track mode; retain the native response measurements for
trackpad gestures; use native Audio Level behavior where it already meets the need.
Native MOVE does not yet prove vertical clip movement. Capturing these paths does
not itself implement a safe latched operation or resolve mixed Native/custom taps.
No capture armed, installation or production runtime changes in this preparation.

### November 22: capture reusable operation lifecycles, including ROLL

Jordan clarified that MOVE, ROLL and AUDIO LEVEL should become reusable native
operations in the command catalog. A context-aware keyboard key plus three/four-
finger trackpad movement, a Speed Editor hold plus dial, and a latched mode should
ultimately drive the same owned native operation. This capture extension observes
GUI begin callbacks, transaction/page/operation snapshots, native update values,
end requests and cleanup returns, with partial/cancel evidence kept explicit.
It adds ROLL raw11 and neighboring clip/source-frame snapshots to distinguish
rolling an edit from translating a clip. No reusable executor or trackpad input
path is implemented by this observation pass; safe begin/end/cancel remains open.

Operation-capture preparation verified: 49 offline checks pass (16 input, 13 native
lifecycle, 5 image guards, 10 API outcomes, 5 offline stage coverage); installed
arm64 image hash and all 14 guarded sites match. The bundle and read-only outcome
payloads are generated but unarmed. No Resolve attachment or installation occurred.
Delayed END provenance and ROLL neighboring/source-boundary observations have
explicit regressions. This is capture readiness, not native operation acceptance.
