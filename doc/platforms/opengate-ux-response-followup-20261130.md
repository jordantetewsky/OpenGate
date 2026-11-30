# UX response follow-up — November 30, 2026

Jordan authorized building the remaining UX improvements and pushing main or isolated
branches to GitHub. This candidate starts at local main `35e3991`. Jordan subsequently authorized installation;
`2285c9c` is now installed as recorded below. Saved presets and the isolated Keyboard/Speed
Editor work are preserved. The follow-up is not merged into main.

## Changes and responsibility review

- `droppolicy.h` owns geometric drop selection. Add as Tab is confined to the central
  third of the content area. The prior title-strip tab target is removed; four edge
  splits, neutral approach space, blue previews and four-pixel retention remain.
  A header consuming all content cannot become a tab target through inverted bounds.
- `panellayoutupdate.h` owns compatible presentation updates: it preflights the entire
  existing tree before changing split axes, weights or tab selection. Ordered leaf
  identity and split/tab container kinds must match. It neither reparents nor creates
  widgets and has no persistence writer. Incompatible trees return to reconstruction.
- `NativeArrangement` owns the docked layout; `PanelGroup` owns floating groups.
  Both now call the same helper under their existing transaction guards, then apply
  existing visibility/header and proportion mechanisms. The unconditional rebuild
  for presentation-only differences is replaced in both production call sites.
  Structural fallback, including delayed nested Mixer acquisition, remains intact.
- `TimelineSceneUpdates` owns native scene observation. One items enumeration now
  supplies both the item count and proxy discovery, removing the duplicate enumeration
  per observed layout. No item cache or changed lifetime policy was introduced.
- `TimelineContentViewport` coordinates native resize and presentation mapping.
  Its added code only marks layout stages; it does not own their measurement logic.
- `TimelineLayoutTiming` owns bounded CPU stage summaries, reusing `LatencyStats`.
  It reports preparation, native resize, remapping, observer work and total CPU time.
  Existing layout calls drive collection; no polling, repaint loop or per-move logging
  was added. This is diagnostic coverage, not proof of smooth display presentation.

Actual diff review: no new settings/state-file writer, duplicate layout owner,
platform API in shared core, or parallel drag controller. The reusable fixture helper
uses existing widgets and tests atomic rejection as well as accepted updates. Native
and floating callers both have retention assertions. Container updates are in the
focused shared helper rather than the already large coordinators. Timeline telemetry
is isolated rather than accumulated in the viewport. Existing selection signals remain
connected so the current-widget tracking survives a guarded presentation update.

## Evidence

Before implementation, the center-policy regression failed at three surface sizes;
the real retained-preset fixture failed both scoped/managed retention assertions.
After implementation:

| Check | Result / local evidence |
| --- | --- |
| Geometric drop policy, edge distinction, collapsed content | PASS — `build/center-policy-after.log` |
| Shared layout, tab reorder, atomic compatible updates | PASS — `build/shared-layout-followup.log` |
| Native/floating stack docking and floating proportions | PASS — `build/stack-docking-followup.log` |
| Real retained preset actions, scoped and managed | PASS — `build/inplace-preset-after.log` |
| Assembled Native entry and restart | PASS — `build/native-entry-followup.log` |
| Restore ordering, rollback boundaries, stale callbacks | PASS — `build/restoration-followup.log` |
| Timeline viewport, resize, native input and painting | PASS — `build/timeline-viewport-followup.log` |
| Unified Native header, drag and vacancy reclaim | PASS — `build/unified-followup.log` |
| Universal arm64/x86_64 runtime, warnings as errors | PASS — `build/ux-followup-build.log` |

Qt GUI fixtures ran with WindowServer access. They use hidden windows and cannot
establish native GPU frame pacing. Both platform entry points use the shared core;
Windows compilation and live runtime verification remain outstanding.

Read-only installed logs for `5d93354` showed 16 preset dispatches, median 661.84 ms,
maximum 866.66 ms. Dispatch is not end-to-end visible transition time. Recent timeline
CPU paint summaries were often a few milliseconds, while event-turn delays were
sometimes substantially longer. These observations do not identify display refresh
rate or prove that maintaining two workspace modes causes lag. Compatible updates
remove unnecessary reconstruction; structurally different/older presets can still
use full restoration and may still blink. No speedup percentage is claimed.

## Full Extent Zoom

Jordan clarified that refitting mostly follows using Full Extent and then dragging
a divider. Blackmagic's Resolve 20 Beginner's Guide describes Full Extent as keeping
the whole timeline fitted automatically, unlike Custom Zoom. That is consistent with
native persistent fit mode. Static review found no Fit/Full Extent dispatch in the
resize path; it is not a live proof that no command ever repeats.

Source: https://documents.blackmagicdesign.com/UserManuals/DaVinci-Resolve-20-Beginners-Guide.pdf

The optional separate Fit Once command was offered but not selected. Preserve native
behavior for this candidate; do not silently override Resolve's zoom mode. No native
command interception or extra command dispatch was added.

## Numbered Native-entry acceptance mapping

Reread `opengate-native-entry-flow-acceptance.md`. This follow-up does not replace it.

| Clause | Actual entry point and evidence / gap |
| --- | --- |
| 1 | PanelControls startup and workspace restoration; assembled entry/restart pass; live cold startup still requires acceptance. |
| 2 | WorkspaceArrangements Save As/Update; retained preset fixture exercises real actions and built-in protection. |
| 3 | Original UI / Restore Workspace through native binding; assembled return restores owners; compatible restore now retains containers. |
| 4 | Existing panel commands and temporary expansion; assembled Native expansion remains covered; no new motion implementation. |
| 5 | NativePanelTitleDrags / NativePanelDrag; unified fixture covers native-origin entry; actual pointer feel remains live. |
| 6 | WorkspaceHeaders and PinnedWorkspaceHeader; existing primary ownership/clearance unchanged; unified fixture. |
| 7 | Existing band toggles and expansion viewport; assembled band combinations covered. |
| 8 | Existing sessions, visibility and Native return; entry plus native/floating docking fixtures preserve ownership. |
| 9 | Flat PanelCallerMenu and existing visibility/navigation owners; assembled inventory retained, real cross-command navigation not newly accepted. |
| 10 | TimelineContentViewport resize and existing expansion; timeline fixture passes, new CPU layout diagnostics available; GPU/frame pacing unresolved. |
| 11 | Existing per-page lifecycle; assembled supported entry/return covered; all real pages, Fusion and Windows remain separate. |
| 12 | Assembled sequence and restart tested; remapped physical keys, GPU rendering, Relay/Deliver and real pointer gestures still need live acceptance. |

## GitHub and preservation

The following were pushed to Jordan's `personal` remote, not upstream `origin`:

- `checkpoint/main-ux-20261130`: exact local main `35e3991`.
- `integration/ux-baseline-main-20261130`: `f4d4bdc`.
- `feature/unified-native-workspace-20261129`: `e8228c8` (preserved separately).

Remote main contains two remote-only commits, including an earlier Keyboard/Speed
Editor integration, and a read-only merge preview exposed overlapping source conflicts.
Remote main was not force-pushed or silently replaced. The current follow-up is being
saved on `feature/ux-response-followup-20261130` for independent review.

Preservation recheck: all 18 installed payload hashes and all 127 protected keyboard
source snapshot paths unchanged. Live acceptance requires loading the candidate in a
fresh Resolve process; no installation or current-session mutation was performed.

## Authorized installation

Jordan requested installation after the build and GitHub backup. Resolve was closed;
no session was terminated or launched. Installed source `2285c9c644b9284badaac44a280f3f2c47bb16e6`
at 2026-11-30T09:47:59.932976+00:00. Universal runtime SHA-256:
`abaf1d26e3093241b9947ece104496f7058f004498629a4b5cdf64fb83551391`.

All 18 installed payload files match the staged inventory; strict bundle signature
verification passed. All 144 protected settings/profile files match their preinstall
hashes, including saved presets. The staging fixture performed the exact install and
rollback and restored baseline bytes. Both the installed recovery checkpoint and the
retained old directories were verified against the `5d93354` baseline.

Transaction: `/Library/Application Support/CineWaltz/OpenGate/Transactions/5442FF09-5008-4D50-B955-6E3D9E1507CC`.
Local receipt: `build/ux-response-install-20261130/installation-receipt.json`.

This is installation verification, not loaded-runtime or live UX acceptance. Open
Resolve to load the candidate; preset blinking and actual divider frame pacing remain
live checks. Native Full Extent mode is unchanged.
