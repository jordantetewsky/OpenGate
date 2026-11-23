# Saved Speed Editor mappings during ordinary Resolve use

Installed candidate: **3e9f096**, clean universal build, helper SHA-256
`a7476c92421224046eab2cf03739cbedb85a3031ad3f0f3691c9763da0fd0e75`.
Transaction:
`/Library/Application Support/CineWaltz/OpenGate/Transactions/98210D7E-ED3C-4626-BF70-9B2705D691B8`.
All 18 installed hashes and strict signature verified. Atomic exchange retains
the old loaded inodes and exact ab41bd5 rollback. Existing 2628793 rollback remains.
SpeedEditorProfiles.json and Arrangements.json are byte-identical. Workspace.json
changed while Resolve was running (after the transaction); its current layout was
preserved, not overwritten from staging. No capture was armed, project changed
by the installer, main merged or source pushed. A normal restart/physical input
check is required before reporting automatic activation or native ABI live accepted.
Receipt: `build/speed-editor-ambient-install-20261123/install-receipt.json`.

Requirement: the selected committed Speed Editor profile applies on ordinary
startup, Save, profile selection and device connection. Opening customization,
arming a recorder, reconnecting an already connected device, or rebooting the
device must not be an activation step. Unsaved editor drafts remain drafts.

## Implemented and installed; live acceptance outstanding

- Existing native HID devices can be adopted through their genuine registration
  method, on their original CFRunLoop and under the native device-tree lifetime
  lock. This preserves native mode and never re-runs device discovery. The
  existing report broker remains the only callback owner. Neutral input is
  required; held input is not fabricated. Registration cancellation is outside
  the broker mutex, including shutdown before the runloop executes queued work.
- Native catalog/action readiness is retried automatically with a finite
  250/500/1000/2000/4000/8000 ms schedule. A ready catalog with missing saved IDs
  is still retryable. A later workspace event starts a fresh episode. Successful
  discovery and shutdown stop retrying; the editor is not required to activate it.
- MOVE, ROLL, AUDIO LEVEL, Trim In/Out, Slip Source/Destination and Transition
  Duration have native begin/update/end adapters for the exact supported ARM64
  Resolve image. They use native target selection, transaction preparation and
  release. They are continuous functions, not repeated QAction approximations.
- Choosing one of these functions links Hold plus both held dial directions,
  or both mode directions. Replacing/removing/disabling changes the linked rows
  atomically through the existing profile owner. Context/modifier edits preserve
  the other scopes. Ordinary commands retain independent assignment rows.
- Native operation lifetime follows the same source device, profile epoch,
  physical press, effective modifier, wheel revision and native context. Release,
  mode exit, disconnect and profile/context changes end it. A modifier or native
  operation round trip between GUI polls also retires the old transaction.
- Actual native transaction identity is retained through its native shared handle
  and QObject lifetime. A replaced transaction cannot receive an old dial delta
  or cleanup. Incomplete END remains pending and is retried even after selecting
  the Native profile. Cancellation means native release, not undo/rollback.

Only supported native Edit/Cut targets are admitted by these operation adapters.
Source-viewer trimming is explicitly unavailable and ends before any custom
delta. Existing native exclusions and absent targets remain unavailable.
Windows has no physical runtime port; Windows build/live behavior and Intel
physical mapping remain outside verified support. The helper builds universally.

## Verification

- Assembled committed profile → captured-style raw report → gesture/context/
  modifier resolution → command/native-operation port: **663 checks, zero
  failures under optimized ASAN**. Covers all 43 physical keys and all eight
  continuous IDs; the native detector and operation calls are injected fixtures,
  so this is not a live ABI or timing claim.
- Report filter: **4,601 checks, zero failures**, including replay of 940 captured
  reports, all 43 keys and 296 wheel records. New continuous lifetime regressions
  also exercise between-poll modifier/native interruptions through the assembled
  fixture, rather than only testing an isolated event counter.
- Native operation adapter: normal and optimized ASAN fixtures pass. Native
  transaction replacement, address reuse, QObject destruction, reentrant release,
  exceptions and transition preparation are covered. All sixteen full-function
  guards match the exact retained image. No native operation was invoked live.
- Callback/adoption/routing fixtures pass optimized ASAN; original native callback
  forwarding, runloop scheduling/cancellation, mode preservation, device removal,
  existing registration races and shutdown remain covered.
- Command runtime, automatic readiness, admission, bindings and committed-profile
  publication fixtures pass. Readiness tests cover both late QAction creation and
  a late command identity without editor opening or profile reselection.
- Assembled profile UI checks pass with macOS display access: command selection,
  linked rows, immediate remove/reassign, scoped modifier inheritance and mode
  directions. The sandbox's missing-screen abort is not counted as a UI result.
- Universal helper compilation passes. Final clean build identity, installation
  hashes and any live acceptance must be recorded separately.
- Assembled Native-entry regression passes with display access. This verifies
  its fixture flow, not real Resolve GPU rendering or physical pointer behavior.

## Remaining whole-task gaps

**Mixed Native/custom gestures on the same physical key are still not admitted.**
Do not erase Native siblings, turn them into no-ops, or report the whole key active
merely because its custom command can be saved. Fully custom/disabled/unassigned
controls use the complete raw-input path; wholly Native controls stay native.

Native one-shot seams and additional original-gesture branches are now documented,
but they do not yet form one faithful source-bound executor for every Native
sibling. CLOSE UP has ordinary Y-position, Cut Live Overwrite preview and a
bitmap254 mode branch. The preview has current-device side effects and separate
cleanup; a plain END cannot replace it. ROLL/AUDIO double-hold is not ordinary
hold. Native SPLIT has no distinct double gesture and ordinarily produces two
singles. These are implementation boundaries, not requests for another key tour.

Unmodified native chord and selected-item behaviors must remain native. Reusable
keyboard/trackpad input for these operations and vertical clip movement are not
implemented by the Speed Editor adapter. Deferred diagram drag/drop remains
deferred. USB/Bluetooth startup/reconnect, actual gesture timing, active LEDs,
selection effects and ordinary profile switching still need installed acceptance.

## Ownership and evidence

`SpeedEditorReadiness` owns retry scheduling only. `SpeedEditorNativeAdoption`
owns verified native registration scheduling; `SpeedEditorReportLease` remains
the sole callback broker. `SpeedEditorReportFilter` remains the sole physical
ownership writer and stamps the resulting revision on button events.
`SpeedEditorContinuousRuntime` owns source-lease policy; the platform `Session`
owns the native edit transaction. The existing coordinator wires these ports.
`SpeedEditorOperationAssignments` owns linked-row edit policy; profiles remain
the sole settings writer. Shared JOG accumulation moved out of `WheelSteps` into
`SpeedEditorJogMotion`; the old inline calculation was removed. No alternate
profile store, callback controller or native undo stack was added.

Retained evidence:
- `build/speed-editor-native-operation-adapter-20261123/` and its
  `trim-slip-transition/` subdirectory.
- `build/speed-editor-button-ownership-20261120/late-registration-adoption/`.
- `build/speed-editor-button-ownership-20261120/mixed-native-gestures/`:
  `resolved-native-single-20261123`, `close-up-hold-20261123`, and
  `resolved-roll-audio-split-20261123`.
- `build/speed-editor-runtime-build-20261123.log`.

## Native-entry contract review

The numbered contract was reread. Items 1–11 retain the same production workspace
entry points: `PanelControls`/workspace state for launch and presets; native-return
and maximize/drag controllers for items 3–5 and 8–10; `WorkspaceHeaders` and the
existing band owners for 6–7; `PanelCallerMenu` for flat access; page sessions for
11. This pass does not change those ownership paths. Existing assembled coverage
is `tests/platforms/macos/native-entry-flow-tests.cpp`; its actual-pointer/native
GPU and Windows gaps under item 12 remain open.

For Speed Editor, the macOS `ControlService` constructs the one profile owner and runtime
on ordinary startup. Its existing customization entry shares that profile owner.
Save/select publishes committed changes; draft edits do not. The native-operation
and automatic activation checks above cover these changed paths. No fixture is
represented as acceptance of real Resolve painting or physical device behavior.
