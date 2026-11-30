# Nested panel regression candidate — November 30

Branch: `fix/nested-panel-regressions-20261130`, based on `21621c3`.
Jordan paused the main merge after reporting nested Media Pool tilde failure,
difficulty docking beside a whole vertical stack, and a missing Source scrub bar
that appeared to follow tilde. Main and the installed `2285c9c` remain unchanged.

## Evidence and limits

The supplied 04:57 screenshot shows Source picture and transport buttons without
the scrub bar; Program still has its scrub bar. This identifies the missing
control, not the precise native callback. The 04:51 recording shows local-panel
targets winning where a whole-stack side target was intended. Installed expansion
logs record dispatch/bounds/restore success; those events do not prove that native
contents actually expanded or painted correctly.

The docking regression reproduced eight failed side hits before the change.
A Source fixture that hides its transport during the actual parent-change boundary
reproduced loss on expansion and return. The latter demonstrates an uncovered
transfer failure mode; it does not prove Resolve used that exact callback in the
reported session. The macOS adapter previously excluded the expanded child from
its clipping setup. Matching docked-cell clipping is a candidate correction for
the Media Pool presentation failure, not live root-cause confirmation.

## Responsibility and behavior review

- `dockscopetargets.h` remains the sole selector of leaf versus containing section.
  It now reserves the outer eight logical pixels of a vertical stack for its full
  left/right sides, across the full height and child headers. The premature leaf
  header return is removed. Leaf edges remain reachable farther inward; existing
  inset section handles and center-only Add as Tab remain. Shared native and
  floating callers use this same resolver.
- `sourceplayerpresentation.h` owns Source presentation at ownership boundaries.
  Its scoped transfer guard captures only the previously visible path to the
  selected transport page, restores hidden flags changed during that synchronous
  transfer, and skips changed viewer/transport selections and Cinema Viewer.
  Return takes a new snapshot, preserving intentional changes while expanded.
  A repair emits one diagnostic event, with no timer or continuous observation.
- `GroupedPanelExpansion` remains the temporary layout borrower inside the same
  OS window. It wires the Source guard around each transfer and uses the existing
  native clipping interface for its child overlay. It gains no settings owner,
  layout controller or per-frame work.
- The macOS window adapter now admits the exact expanded-child object to its
  existing clipping operation. The platform interface is unchanged; the Windows
  implementation already accepts arbitrary child surfaces. Windows compilation
  and runtime verification are outstanding.

Actual diff review: no production responsibility moved between owners and no
parallel controller was introduced. The replaced path is the header's immediate
return before stack selection. Source transport preservation belongs beside the
existing Source presentation reconciliation, not in the oversized session or
panel coordinator. Native clipping stays in the OS adapter. No persistence writer,
new animation, input hook, polling, forced viewer selection or repaint loop was
added. Fixtures reuse the existing session harness; macOS NSView inspection is in
a platform-specific test helper.

## Verification

| Check | Result / evidence |
| --- | --- |
| Whole-stack sides, headers, leaf edges, center tabs; native and floating | PASS — `build/stack-edges-after.log`; before failures in `build/stack-edges-before.log` |
| Source transport visibility on expansion/return; deliberately hidden control; native mode selection | PASS — `build/expansion-after.log`; before failures in `build/expansion-before.log` |
| Actual expanded macOS NSView clipping property | PASS — shared session fixture with platform readback |
| Assembled caller flow, nested split/tab Media Pool and Source expansion, intermediate geometry, return | PASS — `build/caller-flow.log` |
| Assembled Native entry, bands, maximize/restore, save protection, restart and Native return | PASS — `build/native-entry-flow.log` |
| Universal arm64/x86_64 runtime compilation and strict code signature | PASS — `build/nested-regressions-build.log` |
| Protected Keyboard/Speed Editor worktree | All 127 baseline files unchanged |
| Installed helper | Unchanged SHA-256 `abaf1d26e3093241b9947ece104496f7058f004498629a4b5cdf64fb83551391` |

The verification artifact was compiled from the working changes against `21621c3`
and identifies itself as `21621c3-dirty`. Its SHA-256 is
`4a29ab62bd59116b01d18f542571a026a07d650ff73e78f239655a4e03e53bf4`.
This is a development verification build, not a new installation receipt.

## Numbered entry contract and remaining acceptance

Reread `opengate-native-entry-flow-acceptance.md` and the task audit.

| Clauses | Actual entry points and evidence / remaining gap |
| --- | --- |
| 1–3 | PanelControls startup, workspace Save/Update actions, restart and Original UI restoration: existing assembled Native-entry fixture passes. Live cold startup/preset acceptance is not renewed here. |
| 4 | Existing expand command -> PanelExpansionController -> ManagedPanelSession -> GroupedPanelExpansion: nested Source/Media Pool and return fixtures pass. Ordinary-launch physical backtick/hotkey behavior remains a live check. |
| 5, 8 | Native title-drag callback -> scoped arrangement and existing group insertion: assembled Native entry and stack insertion pass, including exact Native ownership return. Real pointer feel still needs acceptance. |
| 6–7 | Existing header/footer ownership and Panels actions: assembled fixture exercises each band combination and content-viewport bounds. Native rendering is not established by proxies. |
| 9 | Existing flat panel menu and doors remain in the assembled flow; center Add as Tab is explicitly checked. Command submenu/remapped keyboard navigation was not live-tested in this pass. |
| 10 | Existing tilde entry and same-window overlay now have transport and native-clipping checks. Actual Media Pool painting and Source scrub-bar survival after repeated live tilde remain OPEN. |
| 11 | No page-state or OS interface changes; shared ownership return passes. Cross-page GPU behavior, Windows and other versions remain unverified. |
| 12 | Assembled synthetic flow/restart passes. Real pointer gestures, GPU rendering, remapped keys and Relay/Deliver still need live acceptance. |

Resolve was running during this work. No app termination, installation, live
project modification, main merge or publication occurred. Loading and testing the
new helper requires a fresh Resolve session after a separately authorized install.
Do not describe these regressions as live-fixed until that check is complete.

## Authorized installation

Jordan explicitly requested installation after the implementation/status review.
Installed clean source `5cbc8894b983d198d07084dce0b3624d47f6e602` at
2026-11-30T10:20:27.845528+00:00 while Resolve was closed. The universal build
preserves the installed input-customization feature configuration. Runtime SHA-256:
`e85056281a1d92ccd9a284134284100f003c4b7f77b5011505013a8b96ab2ed8`.

All 18 installed payload hashes and the strict bundle signature verify. All 144
protected settings/profile files remain unchanged. The staging test installed and
rolled back the exact payload, restoring baseline bytes; installed checkpoint and
retained prior directories both match the previous `2285c9c` installation.
The protected Keyboard/Speed Editor worktree's 127 baseline files remain unchanged.

Rollback transaction:
`/Library/Application Support/CineWaltz/OpenGate/Transactions/1F92B19A-E56C-45FF-9113-187D32B5BE9C`.
Receipt: `build/nested-regressions-install-20261130/installation-receipt.json`.

This supersedes the earlier not-installed status in this document. No Resolve
launch, loaded-runtime verification, live tilde/GPU acceptance, main merge or
publication is claimed. Open Resolve to load this build and verify Source scrub-bar
survival, nested Media Pool tilde, and whole-stack left/right docking.

## Main merge approval and remote reconciliation

After installation Jordan explicitly approved merging this work into main. This
supersedes the earlier merge hold; it is not a blanket acceptance of every native
GPU, frame-pacing or Windows behavior.

The installed source is `5cbc889`; `4e9dfae` adds its installation record. Both
follow-up commits after local main `35e3991` and their receipts are included.
GitHub main `7c43cc8` diverged through the older `eeb884a` README change and a
keyboard-only port. Its original combined source `cee2ef8` is already an ancestor
of local main. Of its 69 source/infrastructure/test paths, 57 match that combined
source exactly; the other 12 adapt it to the then-older main (metric-only scaling,
older command context, omitted color/timeline instrumentation and build options).
Those adaptations must not replace the newer accepted implementations.

Reconciliation preserves all 69 production/test/build paths at the installed
source's newer revisions, the current detailed planning/audit documents, and
imports the remote README wording plus its keyboard handoff document. Both remote
commits remain in merge ancestry. No force push is required. The staged source,
tests and build infrastructure compare identically with `5cbc889`; this reuses its
four passing fixture suites and clean universal build without claiming a new live
runtime test. The installed payload and isolated feature worktrees are unchanged.
