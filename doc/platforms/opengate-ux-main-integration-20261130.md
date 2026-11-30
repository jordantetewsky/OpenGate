# Curated UX/UI baseline — November 30, 2026

Jordan approved integrating the current UX/UI baseline into local `main`, excluding
inherited Keyboard/Speed Editor experiments. This is a source integration, not an
installation, publication, or claim that every responsiveness issue is resolved.

## Scope and provenance

Main base: `6a137e29665cd2397ada140857f7499fecaa46c0`.
UI source: `feature/unified-native-workspace-20261129` at `e8228c8`.
Transfer only the UI delta after `513ffc5`, excluding the device-access annotation
and its Speed Editor ABI fixture. Do not merge that feature branch wholesale.
The original feature branch and keyboard worktree remain isolated.

Included: shared native/OpenGate header clearance and door appearance, content-edge
docking, cursor-anchored deliberate tear-off, bidirectional multi-tab reorder,
90 ms reversible expansion within a grouped workspace, retained compatible preset
restoration, dependency-ordered acquisition of nested Mixer before Timeline,
and the existing menu/resize/raster reuse optimizations.

Only `panelcontrols.h` and `timelinecontentviewport.h` overlap the inherited
experiment source changes. PanelControls conflict resolution retains main's
page-based panel registry and its Color Manager/Input Customization identification,
while applying the UI drag-coordinate and preset staging arguments. The timeline
viewport receives only paint timing instrumentation; the experiment's pointer-command
API is excluded. Every other changed production module matches the UI feature tip
byte-for-byte. No keyboard assignment, command-routing, device interception,
profile, monitor, or native-command descriptor changes were imported.

## Verification of the assembled integration

Universal macOS runtime compilation passed with the existing input customization
preview flag, for arm64 and x86_64, with warnings treated as errors. This was a
working-tree build before the source commit; `build/ux-merge-verification.json`
records the exact production hashes for comparison after committing.

All eight suites passed on this integration tree:

| Fixture | Evidence in this worktree |
| --- | --- |
| Shared layout, tab pointer reorder, divider callbacks | `build/ux-merge-layout.log` |
| Retained/full presets and delayed nested Mixer acquisition | `build/ux-merge-presets.log` |
| Assembled Native entry and process restart | `build/ux-merge-native-entry.log` |
| Retained panel sessions and same-window expansion | `build/ux-merge-sessions.log` |
| Timeline viewport, render cache and geometry follow-up | `build/ux-merge-timeline.log` |
| Unified native header, clearance, docking and reclaim | `build/ux-merge-unified.log` |
| Shortcut dispatch and expansion motion | `build/ux-merge-commands.log` |
| Restoration preflight, ordering, rollback and cancellation | `build/ux-merge-rollback.log` |

The first sandboxed layout/preset runs compiled but aborted because WindowServer
was unavailable; reruns with WindowServer access passed. These are fixture results,
not proof of native GPU frame pacing or live mouse behavior.

## Numbered Native-entry contract review

Reread `opengate-native-entry-flow-acceptance.md` before integration. The actual
entry points and current evidence are:

| Clause | User action / production entry point | Evidence and limits |
| --- | --- | --- |
| 1 | Startup and unsaved restore through PanelControls / workspace restoration | Assembled Native-entry fixture and fresh-process restart pass; real first-launch/GPU acceptance remains open. |
| 2 | Save As / Update via WorkspaceArrangements and existing preset policy | Assembled entry and retained preset fixtures exercise real actions; built-in protections retained. |
| 3 | Use Original Resolve UI / Restore Workspace | Assembled entry restores exact owners; preset fixture crosses scoped/managed layouts. |
| 4 | Panel hotkey / temporary maximize in Native | Command fixture and Native-entry maximize pass; native-only unleased expansion retains its existing temporary host route. |
| 5 | Native title drag / placement control | NativePanelTitleDrags and NativePanelDrag feed existing session acquisition; unified fixture verifies native-origin transition. |
| 6 | Main Panels header and primary toolbar ownership | Shared WorkspaceHeaders / PinnedWorkspaceHeader; unified fixture verifies identity, clearance and primary ownership. |
| 7 | Toggle Workspace Toolbar / Page Navigation | Assembled entry and expansion fixtures verify combinations and usable content bounds. |
| 8 | Detach / hide / recall / native return | Existing session and native visibility owners remain authoritative; assembled entry, sessions and unified fixtures pass. |
| 9 | Flat Panels inventory / shared visibility commands | Existing PanelCallerMenu and toolbar doors remain; assembled entry and command fixtures pass; live cross-command navigation is not newly accepted. |
| 10 | Maximize / restore / resize | Same-window grouped expansion, commands and timeline fixtures pass; native GPU painting and perfectly smooth divider motion remain open. |
| 11 | Page departure / return | Shared page/session lifecycle retained; assembled fixture covers supported entry/return, not all real pages; Fusion and Windows live checks remain separate. |
| 12 | Full assembled interaction sequence and live validation | Fixture sequence plus restart pass. User reports tabs work and presets are faster, especially newly saved ones; no new installation or complete live acceptance is claimed. |

Both platform entry points were checked: macOS forwards to shared PanelControls;
Windows `managedworkspace.cpp` constructs that same coordinator. The shared interface
changes use that common path; macOS native chrome stays in its adapter. Windows
compilation and runtime acceptance were not performed here.

## Remaining work

1. Presets: remove visible blinking and further reduce full reconstruction cost.
   Newly saved compatible layouts often reuse owners; age alone does not determine
   eligibility. Do not rewrite old saved presets without a separate migration plan.
2. Docking: agree and implement center-based tab acquisition versus distinct edge
   splitting. The merged policy still intentionally permits tabbing on title strips;
   that explains part of the user's near-edge tab complaint and remains follow-up.
3. Dividers: improve actual frame consistency. CPU fixture timing is not displayed FPS.
4. Full Extent Zoom on resize: the requested behavior is explicit command-only fit,
   with divider/panel resizing preserving the user's timeline zoom. Source inspection
   found no Fit/Full Extent command dispatch in the resize path. TimelineContentViewport
   resizes the existing native view with `setGeometry`; `NoAnchor` temporarily controls
   Qt view anchoring, not Resolve's time-scale mode. Native fit-mode recalculation is
   a hypothesis, not a confirmed diagnosis. Compare manual zoom and last-command-fit
   behavior in Native and managed layouts before changing it. No zoom workaround or
   automatic compensating command was added in this integration.

## Preservation and organization review

All 18 installed payload hashes still match the `5d93354` installation receipt;
all 127 preserved Keyboard/Speed Editor source paths still match the isolation
snapshot. The live installation and rollback transaction were not modified.
No push/publication is part of this scope.

The actual production diff was reviewed for responsibilities, state ownership,
dependencies and file growth. Grouped expansion moved out of ManagedPanelSession
into GroupedPanelExpansion, replacing its separate expanded floating-window path.
Geometry interpolation belongs to PanelGeometryTransition, not the coordinator.
Header clearance and preset retention eligibility are focused components; retention
has no live state owner. Qt's tab reorder remains authoritative through PanelTabBar.
Header churn and redundant scene-layout work were removed from continuous paths.
Existing session/layout/persistence owners remain; no duplicate settings writer or
parallel workspace controller was added. PanelControls grows by 24 net lines of
wiring; the large coordinator was not given animation or retention implementations.

The per-module responsibility statement prepared before edits follows.

- `src/core/dockdestination.h`: Resolve the visible docking destination under the pointer.
- `src/core/dockscopetargets.h`: Expose split and tab section edge targets.
- `src/core/docktitlebounds.h`: Calculate visible panel title and content hit bounds.
- `src/core/droppolicy.h`: Classify geometric docking intent.
- `src/core/floatinghost.h`: Present and move the retained floating panel host.
- `src/core/groupedpanelexpansion.h`: Temporarily expand a grouped panel within its existing workspace window.
- `src/core/grouppanelheader.h`: Place one panel title and its controls in the appropriate group header.
- `src/core/nativearrangement.h`: Own the page arrangement tree and its native panel leases.
- `src/core/nativedocksurfaces.h`: Register native page and panel docking surfaces.
- `src/core/nativepaneldecoration.h`: Insert the native panel placement control.
- `src/core/nativepaneldrag.h`: Continue a native-origin drag through panel acquisition.
- `src/core/nativepaneltitledrags.h`: Recognize drags from eligible native title surfaces.
- `src/core/nativerootlayout.h`: Lease and restore the native page layout.
- `src/core/nativeworkspacebinding.h`: Bind existing panel sessions to native workspace actions.
- `src/core/panelcontrols.h`: Wire the Edit-page panel, restoration, header and command components.
- `src/core/panelexpansion.h`: Save and restore temporary expanded presentation geometry.
- `src/core/panelexpansioncontroller.h`: Sequence one reversible panel expansion transaction.
- `src/core/panelgeometrytransition.h`: Animate geometry on an existing presentation surface.
- `src/core/panelgroup.h`: Coordinate retained panels in a floating group.
- `src/core/panellayoutsurface.h`: Render the shared split and tab arrangement tree.
- `src/core/panelsession.h`: Own one retained panel session and restore its native slot.
- `src/core/paneltabbar.h`: Adapt coalesced pointer movement to Qt tab reorder behavior.
- `src/core/pinnedworkspaceheader.h`: Place and show the retained native workspace toolbar.
- `src/core/tabtearoff.h`: Recognize deliberate drags outside the tab strip.
- `src/core/timelinecontentviewport.h`: Present and route input to the existing native timeline view.
- `src/core/timelinepainttiming.h`: Collect bounded CPU paint timing summaries.
- `src/core/timelinepresentationprobe.h`: Record read-only timeline presentation evidence.
- `src/core/timelinescenerenderer.h`: Cache and render timeline scene presentation pixels.
- `src/core/timelinesceneupdates.h`: Schedule native timeline damage and geometry reconciliation.
- `src/core/toolbardoors.h`: Expose panel visibility and drag actions in toolbar accessories.
- `src/core/workspacearrangements.h`: Present saved workspace menu actions through the existing owner.
- `src/core/workspaceheaderclearance.h`: Reserve space for the existing main title and header region.
- `src/core/workspaceheaders.h`: Present the shared workspace title-bar controls.
- `src/core/workspacerestoration.h`: Sequence workspace restoration and rollback.
- `src/core/workspaceretention.h`: Determine whether a preset can reuse the current workspace owner.
- `src/core/workspaceviewport.h`: Calculate the usable workspace content bounds.
- `src/platforms/macos/nativechrome.mm`: Adapt native macOS window chrome and clipping.
- `src/platforms/macos/responsiveness.h`: Measure Qt event dispatch and paint timing.

This integration introduces no additional responsibilities beyond the already reviewed UI changes. It preserves the extracted geometry transition, grouped expansion, tab adapter, header clearance, and retention boundaries; PanelControls only wires those interfaces. Any conflict resolution must preserve main’s Keyboard/Speed Editor implementation.

Follow-ups: preset blinking; center-versus-edge docking intent; divider presentation consistency; diagnose unsolicited timeline full-extent zoom without changing command behavior speculatively.
