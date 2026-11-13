# First physical command-routing candidate

Jordan requires the next installation to execute supported saved mappings, with
diagnostics alongside execution. An observation-only installation does not meet
that requirement. Installation is authorized while Resolve is running, using the
existing atomic replacement and rollback transaction; the new library loads after
Jordan quits and relaunches. Preserve the combined color/tear-off installation.

## Current saved test profile

Read without modification from the existing profile owner’s file:

- Close Up: Application Zoom Out. The other four gestures are explicitly unassigned.
- Place on Top: Application Zoom In. The other four gestures are explicitly unassigned.
- Smart Insert: Zoom Out plus custom double-press Full Extent Zoom.
- Append: custom dial mode with both directions unassigned.
- Trim In: custom dial mode without assignments.

The first two are candidates for whole-button routing. Custom double gestures,
held native gestures, mode buttons, modifiers and context-qualified commands are
not supported by this first physical boundary. These limitations must appear in
the editor; saved settings must not be rewritten to fit the implementation.
The adapter supplies verified eligible physical identities. Neither the resolver
nor command dispatcher hardcodes these two test buttons or the zoom commands.

## Responsibility boundaries

- `SpeedEditorProfiles` remains the sole persistence owner. It publishes only
  successfully committed active profiles after releasing its file lock.
- `SpeedEditorRuntimeBindings` resolves the existing profile schema without IO.
- `SpeedEditorRuntimeAdmission` determines eligibility and explains unsupported
  assignments. Eligibility is not a claim that physical routing is active.
- `NativeCommandDescriptors` copies exact saved/native identities from the native
  model, reusing shared model discovery with the command browser. It can initialize
  a hidden native editor when there is no existing one; it never assigns shortcuts.
- `NativeCommandDispatch` replaces the old zoom-only dispatcher. It executes a
  verified existing Application QAction on the GUI thread and checks enablement.
- `SpeedEditorCommandRuntime` coordinates committed profiles, immutable command
  tokens, platform admission and deferred execution. Profile changes invalidate
  queued tokens. Drafts cannot activate hardware changes.
- The macOS routing adapter owns native queue provenance and pointer leases.
  The macOS runtime supplies that port and workspace-readiness retries.
- Existing UI and service coordinators only receive the shared owner/status
  callback and wire the runtime. They do not contain native interception logic.

## Verification status

Passed before installation: profile publication (13 checks), runtime binding and
admission fixtures, exact native identity/descriptor/dispatch fixtures, input
customization fixture, and the assembled profile-to-QAction runtime fixture.
The assembled fixture uses real profile persistence and QAction dispatch with a
synthetic physical port. It does not establish live physical replacement.

Native adapter review and synthetic queue tests pass, including device identity,
source completion, queue eviction/coalescing, profile changes and receiver
destruction. The assembled native-entry fixture also passes. The feature universal
build passed before the final adapter lifecycle guards; the final combined universal
build, staging, transaction/rollback checks and installation are pending. Do not infer any of those from the fixture
results. Windows compilation/runtime verification remains unperformed.

The numbered native-entry contract was reread. This pass preserves the existing
workspace entry points, ordinary-launch hotkeys/menu, direct native dragging,
flat Panels, pinned bands, unsaved layouts and Native return. The new runtime
does not replace those owners. Their outstanding live acceptance gaps remain
open; input fixtures do not complete the assembled workspace contract.

## Live test after installation and relaunch

1. Open a project and select the existing saved custom profile.
2. Close the customization editor; focus the Edit timeline.
3. Press Close Up once: expect the same Zoom Out command as keyboard 1.
4. Press Place on Top once: expect the same Zoom In command as keyboard 2.
5. Check that neither press also performs the original Speed Editor action.
6. Select Native Speed Editor and confirm native behavior returns.
7. Switch back to the custom profile without rebooting the hardware and repeat.

Inspect runtime command diagnostics for exact command identity, physical key,
profile/token, consumption, dispatch result and input-adapter failure. An
`invoked` diagnostic proves QAction invocation, not a visible timeline change.
Jordan’s live observation remains necessary for acceptance.

## Installation receipt

Installed clean combined source `ce2404cd4098d66a9270b66886b847d413096881`,
universal helper SHA-256
`c0b7e8cec0d040fca670d82c999c27ccf6bdf89b32ecc3cc12fe6401ea450749`.
Combined command-runtime and native-routing fixtures passed; the final universal
build, strict signature, all 25 installed hashes and exact temporary-root rollback
passed. Installation used atomic directory exchanges while the running process
retained its previous mapped library. New runtime has not yet loaded or been live
accepted. The last loaded session still reports `450844f`, PID 6025.

Rollback transaction:
`/Library/Application Support/CineWaltz/OpenGate/Transactions/9159B507-965F-4489-B0D8-05E2DA2E7D96`.
Receipt: `build/speed-editor-command-routing-20261113/installation-receipt.json`.
Speed Editor profile hashes are unchanged. Workspace.json changed during the live
session between baseline capture and installation; its prior copy and modification
time are recorded, and the installer never writes settings paths. The live file
was preserved rather than replaced with the snapshot. No main merge or push of
this runtime candidate occurred; the accepted UX checkpoint remains on main.

## Live acceptance and main checkpoint — November 13

Jordan reports that the installed mappings worked and requests merging the tested
checkpoint. Loaded build is `ce2404c`, PID 11164, session
`bfaacade-f2f6-4eec-a8c5-2370d62b1c81`. At acceptance capture, diagnostics contain
31 `close_up` / `viewZoomSubZoomOut` and 32 `place_on_top` /
`viewZoomSubZoomIn` invocations. The session records Native with zero mapped
buttons, then the saved custom profile with two mapped buttons. No runtime input
failure was reported in this session. Copied evidence is in
`build/speed-editor-command-routing-20261113/live-remapping-acceptance.json`.

The log establishes exact command invocation and profile routing; Jordan supplies
the live behavioral acceptance. This accepts the two tested single-press mappings
and profile switching only. Other ordinary buttons remain fixture/static verified;
custom doubles, holds, modifiers, dial modes, contextual dispatch and Windows
remain incomplete. Merge the tested source unchanged; no new installation or
publication is needed for this source checkpoint.
