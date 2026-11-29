# Speed Editor assignment fidelity repair — November 23

Required behavior: a saved mapping determines what the selected button/gesture,
modifier and context do. A custom action replaces its native action; it must not
run in tandem. The earlier working single-press behavior is the baseline for all
43 buttons and their gesture/dial assignments.

## Reported and observed failures

Loaded build 3e9f096, PID 88417, session
8892faff-fb56-46d1-84d7-ad5922812627. Jordan reports CLOSE UP inserts clips alongside
Zoom Out; PLACE ON TOP has respected Zoom In; ESC does not respect Undo; assigning
Mouse Pointer fails; choosing assignments can lose the Application destination.
The reports are acceptance failures, regardless of invocation counters.

The saved profile has custom/disabled assignments in all five CLOSE UP slots.
Its failure therefore cannot be attributed to untouched Native sibling rows.
ESC has custom Undo, cleared double/hold, and Native held-wheel directions; the
current admission rejects the entire button for those two Native directions.

Runtime logs show controlGoToMousePointer invoked repeatedly on PLACE ON TOP and
an input.action.triggered signal in Edit Timeline. That proves signal delivery,
not playhead movement. Retained evidence is in
`build/speed-editor-mapping-repair-20261123/runtime-evidence.json`.
The existing capture was stopped at 13:21:09.355Z with zero reported drops; no
additional reproduction or capture is required from Jordan for these diagnoses.

## Repairs and ownership

`SpeedEditorReportLease` is the sole native report callback broker. IOKit stores
a context-keyed callback set. Adding our immutable Session context left Resolve's
original context subscribed; both could receive the physical press. Registration
now removes the original context and any retired wrapper contexts before adding
the current wrapper, while leaving unrelated subscribers alone. Immutable retired
contexts still reject delivery snapshots copied before unregistration. This
replaces the faulty additive registration; no parallel report controller exists.

The fixture now models IOKit's context-keyed set and copied delivery snapshot,
instead of an inaccurate single replaceable callback. Late adoption, replacement,
unrelated subscribers, unregister and late delivery are tested. Native-before-
wrapper timestamps in the retained trace corroborate the duplicate-route finding.
Apple source evidence: IOKitUser commit323ead896d04424f87184d8f6ff0cce811aab106,
`hid.subproj/IOHIDDevice.c`. This is API-source evidence, not installed IOKit binary
verification.

`SpeedEditorCustomization` coordinates the existing profile editor. Selecting a
panel-specific command no longer selects that panel as the mapping destination.
Its qualified command identity and the user's selected destination remain separate.
Catalog label refreshes no longer cancel a command selection in progress. There
is still one profile owner and one selected-context owner; no new settings writer.

ESC admission now accepts custom press/double/hold outcomes when both held-wheel
directions remain Native across every reachable context and modifier layer.
`SpeedEditorReportFilter` still owns the physical episode. The new
`SpeedEditorNativeWheelInhibition` is an atomic read projection of that ownership,
not a second profile/ownership writer. It persists across profile changes until
physical release and clears on registration retirement.
`SpeedEditorEnqueueLease` is the one shared lease/forwarder for the existing native
enqueue slot; the observer's old enqueue thunk was removed and its lease caller
migrated. Only selector557 at the verified ordinary-wheel origin is inhibited
while owned ESC is held. Native fractional processing and selectors605/307 remain
intact. No device pressed-count or native key-state memory is fabricated. A native
held ESC yields a custom latched wheel mode and resumes it on release. Shared
admission defaults this capability off; only the verified macOS adapter opts in.

`TimelineInputRouter` owns pointer-coordinate preparation. Both keyboard shortcuts
and mapped device dispatch now reuse its existing native-origin alignment, including
queued cursor reads. `TimelineContentViewport` exposes this existing responsibility;
`TimelineShortcutCoordinates` locates the focused timeline; the macOS runtime wires
preparation before native dispatch. No cursor warp, synthetic key or command replay
is introduced. This repairs a missing prerequisite, not the Mouse Pointer handler.

Native examination also found the menu slot
UiMainMenuSlots::controlGoToMousePointer_triggered at1055539dc is a single RET.
The proven native key route reaches UiTiSequenceScene::HandleGoToMousePointer at
10499fb6c and reads the live cursor when invoked without a mouse event.
`MacNativePointerCommand` now owns the verified native begin/reset pair for the
focused timeline or viewer. It rejects an already active native scrub, validates
current native target ownership and pairs cleanup on the same surviving QObject.
Saving while customization owns focus retains the verified command capability;
execution still requires the appropriate native surface. The runtime routes this
identity to that adapter rather than the empty menu slot. No native global state
is written directly. See retained `go-to-mouse-pointer-dispatch-20261123.json` and
`pointer-command-20261123/guards.json` under the button-ownership evidence directory.

## Verification status

- Report routing and native report fixtures pass with the realistic callback set.
- Optimized AddressSanitizer report-routing fixture passes.
- Assembled profile UI passes with desktop access, including keeping Application
  or another chosen panel when assigning a contextual command and preserving an
  in-progress selection across catalog updates.
- Whole custom runtime: 679 checks, zero failures, also under optimized
  AddressSanitizer, including the saved ESC/Undo
  profile with Native wheel siblings, profile switching and unchanged settings.
  These remain injected command/
  detector fixtures; they do not prove native effects or installed hardware behavior.
  The added Mouse Pointer flow uses a saved profile, raw PLACE ON TOP input,
  native begin/reset, immediate removal/reassignment and profile-switch cancellation;
  its fixture verifies no menu-action or original-button execution.
- Pointer adapter: 27 checks pass, including AddressSanitizer, target/dispatcher
  destruction, reentrancy, prior native scrub preservation and cleanup failures.
- Focused keyboard/device pointer-command checks pass at all ten fixture scales.
  Earlier broad timeline runs had varying rendering/cursor assertion failures;
  their cause was not established. The November 28 comparison passes the full
  suite on both unchanged 08240c0 and this repair, with desktop access. Logs are
  retained in the baseline worktree and `build/speed-editor-mapping-repair-20261123/timeline-final.log`.
- ESC gate: 36 checks; native forwarding: 27; input probe: 10,041; captured
  report filter: 4,601; admission and shared callback routing pass. Both new
  enqueue/dial code hashes match the exact supported Resolve image.
- The universal helper compiles with callback, ESC, context, coordinate and native
  Mouse Pointer repairs. Installed native effects remain an acceptance gate.
- Windows has no Speed Editor physical runtime adapter. Shared UI/coordinate
  interfaces retain both callers; Windows compilation/live verification is open.

## November 28 installation

Clean universal build `1549b74` was installed through the existing atomic
installer under transaction `BCFFE20C-210B-4602-9EFB-C773AF6D1676`. All 18 managed
files and the strict signature verified. The actual old 3e9f096 directories/inodes
are retained and checked byte-for-byte; the earlier rollback remains available.
SpeedEditorProfiles.json, Workspace.json and Unbound.json are unchanged.
The staged installer/rollback test also restores its baseline byte-for-byte.
Build and install receipts are in `build/speed-editor-mapping-install-20261128/`.

Installed helper SHA256:
`05aa8dd5b629225ce181bfa0923925120c0d42326b6b0abb9ee746f822a54f21`.
The manifest enables input customization and records a clean source tree.
All 11 native function guards in the new pointer/enqueue adapters independently
match the installed supported Resolve arm64 image.

Resolve was not quit or relaunched. Loaded-build verification and actual command
effects require the next restart; no live acceptance, main merge or push is
claimed. The current saved profile provides direct checks: CLOSE UP should run
Zoom Out without insertion; PLACE ON TOP should move to the mouse pointer in a
valid timeline; ESC should Undo once. Its Edit Inspector override remains intact.
Native/custom original gesture execution remains incomplete beyond individually
verified paths. This installation repairs the reported custom mappings, not that
entire outstanding capability.

## Native-entry review

The numbered contract was reread. Workspace entry, direct dragging, flat Panels,
pinned bands, unsaved persistence and Native return retain their existing entry
points. This repair touches input coordinate preparation under clauses9–12 but
not layout ownership. Pointer fixture success does not close live GPU/native
handler acceptance. Ordinary-launch hotkeys and the command submenu remain in
scope of the existing acceptance ledger; no new acceptance is inferred.

## November 28 continuation

The installed repair above is preserved. New implementation and the concrete
all-key/gesture/context acceptance gap are tracked in
[the continuation ledger](speed-editor-mixed-native-continuation-20261128.md),
with exact-image family/source evidence in
[native family boundaries](speed-editor-native-family-boundaries-20261128.md)
and [preview cancellation boundaries](speed-editor-close-up-boundary-20261128.md).
The required production-capability mixed-default gate remains failing. The
provisional original-SPLIT fixtures do not establish its physical source policy
or lift the general Native/custom restriction. No new candidate is installed.
