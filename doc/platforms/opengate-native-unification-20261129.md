> Historical feature-branch ledger. For the curated main integration, current
> installation and remaining issues, see [November 30 integration](opengate-ux-main-integration-20261130.md).
> Combined Keyboard/Speed Editor references below describe that isolated branch;
> those experiments are excluded from the curated main integration.

# Native workspace unification — first implementation slice

**Live status: `c94cd0f` is installed; smoothness and hover accuracy are not accepted.**
Transaction `93E33584-3927-4C4A-9F38-2F88232E2503` retains exact `e635f63`
recovery. All 18 installed hashes and 144 protected settings verified at install.
Runtime session `969c53c7-4e98-48e4-8ccf-e5fe7bf26e3a` (PID 30841) confirms
continued drag delay: destination lookup medians 5.31/5.40 ms across two drags,
p95 8.99/8.68 ms; native input age reached 258.47 ms and a main-loop gap 327 ms.
These samples identify remaining work, not one proven cause for all latency.
Jordan likes the existing blue previews but reports awkward target acquisition
and disagreement between pointer position and hover activation. Preserve that
visual treatment. Physical-display snapping versus outer-workspace docking
remains an unanswered clarification; no new screen snapping is implemented.

Jordan's direction is one native Resolve workspace enhanced by OpenGate. The
native workspace must have the OpenGate header, floating windows, hide/recall,
docking and reclaimed vacant space together. This is an implementation checkpoint,
not a completed one-UI redesign or a demonstrated latency improvement.

## Preservation

Branch `feature/unified-native-workspace-20261129` starts from `9e42e08` plus all
127 changed/untracked paths in `keyboard-speed-editor-colors-20261112`.
Snapshot commit `513ffc5` preserves that exact working source, including the
deletion and new keyboard/Speed Editor modules and fixtures. Copy hashes and the
original status are in `build/unification-baseline/`. The original worktree,
installed runtime, rollback and user settings were not modified.

Separate commit `56e8787` marks two parameters `[[maybe_unused]]` in the borrowed
native-device access adapter. They are intentionally unused outside arm64; the
unchanged snapshot otherwise fails universal compilation under `-Werror` on
Intel. This annotation changes no native call, assignment, profile or routing.

## Implemented behavior

- The existing main-window OpenGate Panels header stays available in the native
  workspace. A reversible layout-margin lease reserves the measured native
  title/project-header region without replacing the native layout or panels.
- The native page registers its content edges even with no visible panel leaves.
  Actual layout margins and reserved bands delimit the drop region; desktop and
  header/footer space do not become targets.
- Edge drops use the existing `NativeWorkspaceBinding::dockSelection` and
  native-remainder arrangement. The remaining original native layout stays
  visible with its real controls. Existing restoration returns exact owners.
- Native leaf hit testing uses the leaf's own geometry instead of its parent's
  full bounds. A rejected content-boundary hit cannot fall through into a panel
  behind the reserved header. Floating/group section selection retains its path.
- Header hide/show calls continue through the existing visibility owner. The
  assembled fixture checks that hiding a native source reclaims space, recalls
  the same native control, and hides/recalls an edge-docked placement in place.

The existing native visibility/space-reclamation mechanisms are reused; this
does not claim that every unknown Resolve container now collapses correctly.
It adds content-edge placement to an empty page, not arbitrary free positioning
inside unknown native containers. It does not load the default arrangement on a
native-origin drag, clone native controls or create another layout/state owner.

## Responsibility and diff review

`WorkspaceHeaderClearance` owns only reversible top-margin reservation and uses
the existing OS inset query. `WorkspaceHeaders` wires that lease into its existing
scheduled refresh; `PanelControls` adds only the page-provider callback.
`WorkspaceViewport` computes native content bounds including vacant space.
`NativeDockSurfaces` retains its existing registry and resolves native content and
leaf targets. `DockScopeTargets` owns leaf/section geometry; `DockDestination`
continues native window-order selection before delegating to it.
`NativeWorkspaceBinding` maps the page target into its existing native-remainder
transfer. The old leaf-only admission restriction and native parent-bounds hit
path are replaced. No second visibility, persistence, keyboard or grouping owner
was added; no native input replay or polling loop was added.

Both platforms use the changed shared core. Their existing native top-inset
adapters were inspected. Windows compilation and runtime are unverified.
Behavior checks reuse the native-entry and header fixtures via focused helpers;
the production coordinator did not acquire their implementations.

## Verification

- New assembled native-unification fixture: passes all four content edges,
  native header clearance, real native-control identity, hide/reclaim/recall,
  empty-page edge docking and exact native restoration.
- Existing native-entry flow: passes, including bands, maximize, saved layout
  restoration, native gestures and fresh-process unsaved restart.
- Existing header fixture plus clearance lifecycle checks: passes, including
  idempotence, native margin changes, layout replacement and page departure.
- Existing first-open/restart fixture: passes.
- Existing assembled stack-docking flow: passes.
- Native keyboard preset fixture: zero failures.
- Preserved Speed Editor whole-runtime fixture: 1,321 checks, zero failures.
- Preserved mixed Native/custom assignment acceptance fixture: 7,203 checks,
  1,756 failures, matching the failure count already recorded in the keyboard
  continuation ledger. This unfinished feature is not closed by unification.

The first sandbox runs compiled but could not access WindowServer; successful
hidden Qt runs used normal WindowServer access. These are assembled fixture
results, not real Resolve GPU/pointer/hardware or comparative latency evidence.
The combined runtime builds with input customization enabled for arm64 and
x86_64; `lipo` confirms both slices and strict ad-hoc signature verification
passes. Runtime SHA-256:
`46d8550819bd8a0adb20aa4a6d0ab79846461724211b082d235fedeeaac9acb4`.
The build manifest identifies `56e8787-dirty`; exact production file hashes and
suite outcomes are in `build/unification-baseline/verification.json`. This is a
local runtime build, not an installer or an installed release.

Final preservation check: all 127 original paths and the original worktree's
Git status match the pre-work snapshot byte-for-byte. The isolated branch has
only the separately documented Intel parameter annotation in device code.

## Numbered contract mapping and remaining scope

1–2: existing startup, workspace list and Save/Update entry points remain.
3: native restoration remains available and is tested after each new edge drop.
4: native keyboard presets and temporary maximize remain on their existing paths.
5, 8: direct native title/control drag feeds the existing floating host attachment
callback; native-source hide reclaims the fixture's native layout space.
6–7: main Panels remains accessible; the native margin lease reserves header
clearance, and existing pinned toolbar/footer visibility and maximize are retained.
9: the same flat Panels inventory provides hide/recall in both placements.
10–11: existing native rendering, minimum-size and per-page requirements remain.
12: assembled fixtures cover the new flow and existing restart; real pointer
gestures, GPU painting, Relay/Deliver, remapped physical input and Windows remain
live/platform gates. Ordinary native keyboard dispatch is separately verified;
no command-submenu implementation changes occurred in this slice.

Visible mode terminology/transitions, full native sizing/vacancy parity,
core-edge behavior after a scoped native arrangement already exists, and measured
interaction latency remain further unification work. Do not label this slice
complete unification or propose it as a live-accepted installation.

## User-requested combined installation

Jordan requested installation with the keyboard/Speed Editor work on November 29.
The runtime was rebuilt from clean `37d2187` with input customization enabled,
then staged against installed `1549b74` through the existing atomic installer.
The temporary-root installation and exact rollback passed. All 18 installed files
and the strict bundle signature verify; all 144 protected Unbound, OpenGate and
Resolve preference files are unchanged. The exact previous installation is
retained and its contents verified under transaction
`9B42E62C-ABF7-4667-8AFA-382685A0CB4B`.

Installed runtime SHA-256:
`c9d1c38d5b44f769b4f8fa9957b2086c7b04f9041304423c26e110f845cbb250`.
Receipt: `build/native-unification-install-20261129/install-receipt.json`.
This clean installed build supersedes the earlier local dirty build identity.
The existing command-menu fixture also passes. The keyboard snapshot and all
recorded mixed Native/custom limitations above remain part of this candidate.

Resolve was closed at installation. No launch, input capture or project change
was performed. Loaded-build verification and real pointer/GPU/physical-input
acceptance are pending. No main merge, push or publication.

Suggested first test: open Edit, select the existing Original Resolve UI command,
check Panels/header access, hide/recall a panel, drag it into a floating window,
and dock it at a native content edge. Check that the header/footer remain clear,
the remaining native controls stay usable, and recalling a hidden placed panel
retains its location. Then exercise the existing saved keyboard/Speed Editor
assignments. The mode labels still exist; no latency improvement is yet claimed.

## Startup failure and recovery

The first user launch of `37d2187` aborted during Waveform Monitor startup after
about nine seconds. Resolve's log records `NSInvalidArgumentException` from
`-[OS_dispatch_source objectForKey:]`; the exact triggering change is unresolved.
The loaded build/session are confirmed, and launch logs were preserved before
recovery in `build/native-unification-launch-failure-20261129/`.

Restored exact `1549b74` via the retained transaction. All 18 prior payload hashes,
strict signature and all 144 current settings hashes verify. Rollback did not
revert the one settings file changed during the failed launch. The previous
keyboard implementation is now active; newer keyboard source, profiles and the
unification branch remain preserved. No failed changes were discarded.

One recovery launch reached Ready, entered Resolve's main loop and showed the
Project Manager. API status is running/reachable; loaded build `1549b74`,
PID 25104/session `02fdd387-e89d-46b5-80d6-f0c1b09bc107`. Jordan confirms the
Project Manager is accessible. No project editing or physical-input acceptance
is inferred. Do not reinstall `37d2187` without repairing and live-validating
startup; its earlier fixture/build results do not override this failure.

## Startup repair candidate

The new clearance refresh evaluated `nativeWorkspaceTopInset(page)` before the
clearance owner rejected hidden pages. On macOS that measurement called
`winId()`, which creates a native window when none exists. A focused regression
reproduced both unwanted creation through the assembled header refresh and
through the adapter directly. Both checks failed on the rejected source.

`WorkspaceHeaders` now measures only a visible page with a layout. The macOS
geometry adapter reads `internalWinId()` instead of creating a view. The existing
Show/Resize scheduling applies clearance when the workspace appears; Hide
releases it and page return reapplies it. No new lifecycle controller, state
owner, timer, input hook or setting was added. The old creating measurement path
was removed. Both existing callers (header refresh and native root layout) use
this same adapter. The Windows adapter already reads only Qt geometry; Windows
compilation/runtime remain unverified.

The header fixture now passes the previously failing checks plus first show,
hide and return. Unified native placement, native entry/restart, first-open/
restart and native keyboard presets also pass. The unchanged Speed Editor whole
runtime passes 1,321 checks. A separate ARM64 forwarding fixture exercises the
actual production assembly at `-O0` and `-O2`: 215 checks pass in each build,
covering matched/unmatched routing, arguments, integer/vector callee-saved state,
stack/link registers, original return values and exact forwarding counts.

Source comparison found no proven keyboard startup ABI defect. The failed log
contains no Speed Editor command events; source transport hooks acquire only
when a source gesture is prepared. Native mode observation does acquire during
startup and remains a possible isolation target if the repaired header still
fails. No keyboard production code was disabled or changed by this repair.
All 127 original keyboard worktree hashes and its status still match the snapshot.

The recorded exception is still not causally attributed. Static address mapping
places it at `0x1001ffccc` (slide `0x4e84000`), after `objectForKey:` on a native
global object table. This does not establish which path invalidated that object.
The premature-window defect is reproduced and repaired; resolving the recorded
Resolve crash requires a new live launch. Numbered acceptance clauses 1, 6–7
and 12 therefore retain a live startup gate, alongside the existing hardware,
GPU, pointer, Windows and full-unification gaps above. The working installed
`1549b74` remains untouched while the combined candidate is built and staged.

Jordan's subsequent clarification keeps the existing OpenGate header as the
approved design. The current implementation already shares `PinnedWorkspaceHeader`,
`ToolbarDoors` and the native title-bar Panels control; there is no second header
to copy or redesign. The extended unified fixture verifies the exact same toolbar
and Source door objects at 900/1440/original widths, after each content-edge drop
and after Native return. Visible toolbar button rectangles (including the project
title) do not intersect. These checks pass; the user's reported live Native
overlap remains a visual acceptance item until a project is opened.

Repair runtime `aa7cc15` is compiled clean for arm64/x86_64 with input
customization enabled and strict signature verified. SHA-256:
`f541ecdc84960d1b24dbe7e2529965914d9ce8c708091d80afd60d7cd0268db0`.
The staged package and exact rollback rehearsal pass; baseline 18 installed files
are unchanged and 144 preference files are protected. Stage/evidence directory:
`build/native-startup-repair-install-20261129/`. The later header-identity checks
and contract clarification change tests/docs only, not this runtime's source.

### Repair installation and observed launch

After confirming Resolve was still at Project Manager, quit normally and
verified the process exited. Installed the repaired package through atomic
transaction `ED52CAFA-FA54-47A2-866D-57AC08164A75`. All 18 installed hashes and
strict bundle signature verify; all 144 preference hashes captured immediately
before installation are unchanged. The transaction retains exact `1549b74`.

The Resolve connector initially returned stale running status after quit;
process absence and the old clean-shutdown receipt contradicted it. Launched
through the application and observed Project Manager. The new active receipt
confirms build `aa7cc15`, PID 26366, session
`1b7cc6c4-bea1-4677-8a08-417e6a35fabc`. Resolve logs Ready and the process remains
running beyond the previous startup-failure point. This is one observed repaired
startup, not proof of all launch scenarios or zero errors. Saved evidence is in
`build/native-startup-repair-install-20261129/live-startup/`.

No project was opened or edited. Jordan was asked which project to use for the
live header check; that selection is pending. Header identity/non-overlap is
verified in fixtures, but the reported native button overlap cannot be declared
resolved from Project Manager. No hardware input/capture or profile edit occurred.

### Project evidence and refresh investigation — November 29

Jordan subsequently opened `timeline 117 testing` and supplied eight screenshots
and two desktop recordings (8:16:18 Premiere, 8:17:03 Resolve). They supersede
the preceding pending-project status. The fixture's same-object/non-overlap
assertions did not establish a full-width header: its toolbar was outside the
native page tree, whereas Resolve retains it inside the shrinking native
remainder. Blank native viewer space also survives hiding both monitors. The
managed OpenGate layout has the desired per-panel titles and scale/placement
controls; NativePanelDecoration currently supplies only placement. These are
acceptance failures, not deliberate feature reductions.

Drop selection currently offers edge strips up to 40 logical pixels wide, a
central tab target up to 160 x 96, and separate section handles. Only a selected
target is shown; the compass is hidden. Native workspace-edge precedence can
choose a whole-workspace split near a panel edge. Findability and scope selection
need actual pointer-path acceptance; direct fixture calls to known coordinates
are insufficient. The approved visual target remains the existing dark OpenGate
header with stable full-width placement and panel titles/controls.

Timing evidence from the recorded Resolve session is preserved in
`build/ui-comparison-20261129/recorded-session-timings.json` (397 records).
Three completed drops in the recording took 145.63, 147.71 and 292.23 ms. The
292.23 ms drop includes 109.15 ms in save's menu-update phase and 54.28 ms in its
header-binding phase; the 145.63 ms drop includes 93.76 ms in menu updates.
These scopes include multiple operations and are not GPU/pointer-to-screen
measurements. They do establish costly UI refresh work, not its entire cause.

The bounded source repair uses a single current-page snapshot per synchronous
WorkspaceArrangements refresh; action dispatch still rechecks the live page.
The regression failed before repair with 22 page lookups on initial refresh and
6 on an unchanged refresh; both now use 1. NativePanelTitleDrags accepts a batch
of existing title registrations, so PanelControls resolves the toolbar once and
discovers its descendants once per save/restore pass. The previous per-panel
toolbar rediscovery paths are removed. No delayed work queue, persistent page
cache, feature removal or new native/managed state owner was introduced.

Module review: WorkspaceArrangements still presents saved-workspace commands;
NativePanelTitleDrags still owns native title gesture binding; PanelControls
only assembles existing registrations. Shared core serves both platform
adapters. macOS hidden menu, native-title-gesture and assembled unified-native
fixtures pass, including page-switch cancellation, native recovery, stable
action identity, lazy titles and click-versus-drag behavior. Windows compilation
and live Resolve speed improvement are unverified. This repair is not installed.

The architecture decision remains evidence-limited: retain the richer OpenGate
interaction model and avoid rebuilding its features in another controller.
TimelineContentScale does install its presentation adapter at 100%, unlike the
ordinary native rendering path; rendering overhead must be isolated separately.
Deleting the Original UI menu option alone cannot remove that rendering or
refresh work. Neither “all features are expensive” nor “tracking two interfaces
is the cause” is established by these recordings.

### Full-width header repair after the recorded failure

The regression now reproduces Resolve's actual ownership shape: the original
header is nested inside a native page that becomes a retained remainder beside
an adopted panel. Before the repair, five checks fail (full width, placement above
the arrangement, control ownership, hidden-band reclamation and resized width).
They pass after the repair; original native action delivery and exact parent/layout
slot restoration also pass. Existing workspace-header lifecycle and assembled
unified-native docking fixtures pass. This is not live visual acceptance.

NativeRootLayout exposes whether a widget belongs to its original layout in
either a parked stash or visible remainder. Its existing parked-only query keeps
its previous visibility meaning. PinnedWorkspaceHeader uses the broader ownership
query to attach the existing toolbar lease above the entire page. No new header,
state writer, polling loop or native control copy was added. The ancestor lookup
is shared, and the two header call sites replace the parked-only path. Both
platforms consume this shared core; Windows compilation remains unverified.

Dark header paint, per-panel scaler/title parity, hidden-native-viewer vacancy
reclamation and drop-target discoverability remain open. The candidate has not
been installed or used to claim improved live latency.

### Continuous panel tab destination

The shared DropPolicy now treats the interior remaining between its existing
edge strips as a continuous tab destination. Previously only a centered 160 x 96
rectangle accepted tabs, leaving large silent regions. This deliberately replaces
interior free placement with tab placement; leaving a destination or holding the
existing Option bypass retains free placement. Edge sizes, workspace/section
priority, destination discovery and the existing labeled preview are unchanged.
No compass, extra controller, state owner or new render loop was introduced.

The geometry regression samples the entire destination at 80 x 60, 800 x 600 and
3000 x 1600, plus outside bounds and edge hysteresis. It fails against the previous
policy and passes after repair. The assembled unified-native fixture still passes
workspace-edge docking and header/footer exclusion. Full real-pointer acceptance
and distinguishability of nested section versus workspace splits remain open.
Both macOS and Windows floating hosts consume this same policy; Windows runtime
verification is unavailable here.

Scaling investigation confirms that ManagedPanelSession suspends its scale
adapter while inactive. A native-header percentage control alone would therefore
store a value without scaling the original panel. Native parity requires a real
shared placement/scale lifecycle, not another decorative control. The Timeline
adapter remains active even at 100 percent and draws rendered scene slices into
an overlay. That is a concrete difference from the original presentation path,
but its contribution to live latency has not been measured.

### Smoothness-first follow-up and release boundary

Jordan prioritizes continuous motion and immediate UI response and reports an
unexpected drop target being acquired around release. Current installed session
`e1718e64-3594-4d07-b371-f07bec7492c4` still spends up to 109.6695 ms updating
menus during layout saves; destination lookup reaches 41.723958 ms. Thirteen
recorded drags ended through actual native mouse-up callbacks, not the lost-button
fallback. We have not identified the exact unexpected drag from that report.
Evidence: `build/ui-comparison-20261129/responsiveness-followup-live.json`.
The three-second CPU sample mostly observed an idle main thread and does not
establish a rendering bottleneck.

Source changes preserve existing ownership and persistence:

- WorkspaceArrangements refreshes retained closed menus on their existing
  aboutToShow path. PanelControls delegates save-time presentation refresh only
  to open menus; the previous unconditional inventory refresh is removed.
  One hundred closed-menu refresh requests perform zero page/inventory discovery;
  menu opening and already-open state changes remain current.
- DockDestination avoids the synchronous native window-order query when one
  candidate covers the pointer. Overlapping windows still use fresh system order,
  including non-dockable occluders. No stack cache or second target registry exists.
- WorkspaceFloatingHost treats a mouse move with a lost button flag as capture
  cancellation, removing the previous stale-preview commit path. A focused
  regression fails before repair and passes afterward: hover only previews,
  release outside floats, Option bypasses, and actual release docks exactly once.
  This is a reproduced defect, not a proven explanation of Jordan's recorded drag.
- ToolbarDoors uses the existing checked state for muted hidden-panel text and
  icons, retaining enabled/clickable controls and existing overflow state.
- TimelineContentViewport delegates bounded CPU scene/composition measurements to
  TimelinePaintTiming, reusing LatencyStats and the existing diagnostic sink.
  No per-frame logging or additional repaint/polling timer is added. The Mac
  ResponsivenessProbe also observes UiMainWindow, previously excluded. Neither
  measurement is GPU scanout or a refresh-rate claim.

Organization review: menu presentation policy stays in WorkspaceArrangements;
PanelControls changes one delegation and gains no implementation. Dock resolution
and gesture completion stay with their existing owners; no new layout writer,
parallel controller or cached visibility state is introduced. Paint diagnostics
are a separate focused helper; the viewport has four integration lines. Tests
reuse the existing native fixture runner and add focused drag/probe fixtures
instead of extending the large panel-session fixture. Windows consumes the shared
menu, drag and toolbar code; its window-order adapter remains unchanged. Windows
compilation/runtime and Windows dispatch telemetry are unverified.

Menu, header, drag-release, assembled unified-native flow, bounded diagnostics,
and docked/floating responsiveness-probe fixtures pass. The unchanged Timeline
benchmark at 100% reports synthetic p95 pan 22.064 ms and drag 18.036 ms;
that does not satisfy a 16.7 ms frame budget and is not live media/GPU evidence.
The broader Timeline fixture reports 22 pointer-coordinate failures in the
candidate and three stationary-pointer failures on unchanged `9ff87ac` in a
separate checkout while the computer is in use. A stationary-pointer comparison
is pending; no complete Timeline regression pass is claimed.

Acceptance mapping remains the numbered contract above: normal startup/mode
entry points are unchanged; persistence is still synchronous before presentation
refresh (clauses 1/2/11); existing title-drag/placement routes and native-return
owners remain in place (3/5/8); the existing header and flat inventory are retained
(6/7/9); assembled flow passes but actual native painting and pointer acceptance
remain open (10/12). No completion, installation, merge, push or publication is
claimed for this follow-up.

#### Candidate build and final regression evidence

Clean source `e635f63` builds universally (arm64/x86_64) with input customization
retained and strict signatures verified. Binary SHA-256:
`aec7bf2b1781f366826a1a3000396e4c6d3694c02cd02b31ed2c31f8027c4a5c`.
The final full Timeline rerun now passes with zero failures; previous 22/3/1
pointer-sensitive failures are retained rather than erased. Startup-readiness
also passes. Both final logs are in `build/ui-comparison-20261129/`.
The reviewed candidate and temporary-root atomic install/exact rollback rehearsal
are in `build/smoothness-repair-install-20261129/`. Rehearsal verified all staged
files and restored the old payload byte-identically. All 18 installed baseline
files and 144 protected settings matched after preparation/rehearsal; the 127
original dirty-source paths also still match the preserved snapshot.
These checks permit candidate installation, not live smoothness acceptance.

## Deliberate docking and continuous dividers — November 29 follow-up

The user clarified that a torn-off panel should float like a browser tab unless
it is deliberately brought to a docking target. This supersedes the earlier
full-interior tab target added in `9ff87ac`. No hold interval is part of the new
policy. Actual visible title/tab strips offer tabs; 12-logical-pixel panel edges
and the existing section-edge handles offer splits; panel bodies are neutral.
A tear-off cannot immediately reacquire a target region containing its initial
pointer. Leaving that region and returning offers docking. Mouse-up revalidates
an existing preview and cannot acquire a different target or edge on its own.
Native title-bar and custom Qt release paths share this check.

Divider movement previously shared tab-selection callbacks. Floating groups ran
`syncHeaders()` on every movement; native arrangements ran `presentHeaders()`
and the coordinator's panel-row/toggle/target refresh. The shared layout now
reports geometry changes separately. Both production callers route these into
their existing save timers; selected-tab changes still synchronize headers.
Opaque live content resizing stays enabled; persistence owners and saved format
are unchanged.

### Evidence and limits

The installed e635 session shows closed-menu save work reduced to 0.040–0.052 ms.
Its Timeline CPU paint samples still reached 26.37 ms, and overlap target lookup
reached 14.99 ms. This is partial improvement, not smoothness acceptance.
The live follow-up extract is `build/ui-comparison-20261129/e635-live-followup.json`.
An idle 50-sample read-only WindowServer experiment compared metadata vs ID-only
queries: median 0.4144 vs 0.1590 ms, p95 0.7720 vs 0.2161 ms, identical order.
That experiment is not a production change or an explanation of all live stalls.

Drag-release, geometry/drop policy, shared layout, panel-caller and header checks
pass. The assembled unified-native fixture additionally drives held-divider mouse
events through real QSplitter handles and the production binding: content sizes
change while held, header parent-change count is zero, geometry notifications
occur, and full panel-state notifications remain zero. It also retains all four
native edge drops and exact native return. Nested split-section tab targets have
a focused shared-layout regression. Candidate build and installation are recorded
separately in `build/drag-divider-repair-install-20261129/`; no live result is
implied by these fixture outcomes.

### Responsibility and acceptance review

`DockTitleBounds` maps registered existing header widgets, selected tab bars and
floating chrome into actual global hit bounds; it creates no UI or state owner.
Native decoration and group headers register their existing widget with a weak
pointer. `DropPolicy`, `DockScopeTargets` and `DockDestination` retain geometry,
leaf/section and window-order selection respectively; whole-body tab selection
is removed. `WorkspaceFloatingHost` retains gesture state and centralizes the
previous four release call sites into one revalidation path. No parallel drag
controller, timer or layout model is added. New departure state belongs only to
the existing gesture owner and resets on every drag.

`PanelLayoutSurface` separates resize from selection notifications. `PanelGroup`
and `NativeArrangement` remove header synchronization from resize notifications;
`NativeWorkspaceBinding` forwards geometry changes; `PanelControls` adds one
save-timer connection. Both shared-core callers were updated. The new helper is
29 lines; the floating host grows by 17 lines, while the large coordinator grows
by one connection only. Tests reuse the existing hidden fixtures and add a
focused divider interaction helper. Windows compilation/live verification remain
open; the changed shared paths compile through the macOS callers.

Contract mapping: entry and persistence (1/2/11), Native return (3), temporary
maximize (4), native title/placement gestures (5/8), the existing header/bands and
flat inventory (6/7/9), and rendering/assembled acceptance (10/12) keep their actual
entry points. Assembled native/caller/header fixtures cover the affected routes;
real media/GPU refresh, restart with the new candidate and physical drags still
require live acceptance. Native scaler/header-paint/vacancy and mixed Native/custom
Speed Editor gaps remain open. No merge, push or publication occurred.

## November 29 follow-up: grab anchor, neutral movement and visible hit bounds

Source candidate after `c94cd0f`; not installed or live accepted. Resolve remains
under the user's control and is never quit by these checks.

- Destination selection resolves actual title/edge hits before querying the native
  window stack. Neutral overlapping content skips that query. Real targets still
  query fresh stacking order and are blocked by a non-dockable foreground window.
  The prior edge's four-pixel retention band remains; the host no longer has a
  second fallback hit-selection path.
- Native title callbacks retain the original press coordinate. NativePanelDrag
  owns the pending origin frame/press and places the host before first show.
  The session exposes one preparation callback; the coordinator only wires it.
  Gesture detachment skips saved-position/maximize restoration and uses the
  existing deferred persistence timer. Fixed `(80,12)` placement is removed.
- TabTearOff computes the translated frame including its actual tab strip and
  passes it through PanelLayoutSurface to both NativeArrangement and PanelGroup.
  Section detachment uses that frame instead of a separate fixed-offset path.
  The existing deferred callback still protects the tab bar during event dispatch.
- Header and panel hit bounds are intersected with ancestor clipping bounds.
  A title moved into another window cannot remain a target in its old window.
  The blue overlay styling and existing docking actions are unchanged.

Reference audit: [Qt ADS overlay hit testing](https://github.com/githubuser0xFFFF/Qt-Advanced-Docking-System/blob/master/src/DockOverlay.cpp)
uses the global pointer mapped into actual title-bar geometry; its floating
container resolves the frontmost container first. [KDDockWidgets DropArea](https://docs.kdab.com/kddockwidgets/1.6.0/DropArea_8cpp_source.html)
resolves the hovered frame before the indicator action. These are behavioral
references only: no third-party implementation was copied or dependency added.
The supplied Premiere recording has now been sampled at 3, 5, 15, 20, 24 and
28 seconds: it shows a side split preview, a large central docking preview and
subsequent floating-window movement. The Resolve/OpenGate recording was sampled
at 35, 45, 55 and 65 seconds, including the broad workspace-edge preview. These
older recordings explain the comparison; they are not evidence that the current
candidate has passed physical drag or refresh-rate acceptance. The central
Premiere preview is observed; a corresponding tab-drop commit is not established
by those sampled frames. No whole-body tab target is reintroduced.

Responsibility review: dockdestination owns hit/occlusion resolution, with a
single per-window helper replacing the post-window-selection implementation.
docktitlebounds owns visible chrome bounds; dockscopetargets reuses those bounds
for panel/section hit geometry. NativePanelDrag remains the sole pending-native-
drag owner; ManagedPanelSession only invokes its preparation hook at presentation.
WorkspaceFloatingHost's existing tear-off placement is factored into placeTearOff
and reused by both paths. TabTearOff owns the press-to-frame calculation, removing
duplicated frame construction in both layout callers. No second layout model,
persistence owner, background polling controller or platform API was introduced.
Windows callers use the shared interfaces but Windows compilation/live checks
remain unavailable here.

Verification receipts are in `build/drag-hover-repair-20261129/`. Targeted drag,
first-presentation (standard/hidden chrome), title gesture, hidden tab tear-off,
shared layout, caller flow, unified native flow and assembled entry flow are
exercised separately. The first-presentation fixture initially changed its hidden
attribute too late, producing a 24-pixel synthetic frame discrepancy; setting the
flag before native creation corrected that fixture. It is not evidence of a live
24-pixel defect. Visible native-window fixtures require Resolve closed and are
not silently substituted with hidden checks.

Numbered entry contract mapping: native persistent entry/title transfer (5,8)
uses beginPanelDrag -> NativePanelDrag -> session preparation -> host capture;
tab section transfers reuse both existing layout callers. Reversible ownership
and Native return (3,8), default/restart/unsaved state (1,12), bands/maximize (6,7,10)
and workspace operations (2,9) remain covered by the assembled entry regression.
This does not close live GPU/divider refresh (10,12), header/scaler/vacancy parity,
ordinary-launch physical hotkeys, Commands interaction, mixed Native/custom
Speed Editor gestures, or the user's hover-accuracy acceptance.

Native-window follow-up while Resolve was closed: embedded native arrangement
and native workspace UI fixtures pass with real window-order resolution. The
initial UI assertion targeted the outer-left workspace band while expecting a
leaf; it now asserts workspace scope there and leaf scope at the interior panel
edge. Both resolve through production destination selection. No production
priority or edge width was changed to make that assertion pass.

Final grab-anchor review: an existing toolbar launcher can be outside the source
panel. NativePanelDrag clamps that external press to the nearest panel edge;
presses inside the panel retain the exact original point. This avoids carrying
an invisible toolbar-to-panel gap into the floating drag. The same hidden
presentation fixture verifies internal/external origins, whole-panel/contents-
only transfer and standard/hidden chrome (eight combinations), plus cancellation
and original-owner restoration. Native grouped-section regression also passes.

### Header versus split-edge follow-up

Code inspection found a separate reachability defect: both the geometry policy
and panel/section scope resolver treated the entire header as an unconditional
tab target. A full-width header therefore swallowed its top and side split
targets. New regressions failed on the unmodified implementation for all three
tested panel sizes, a registered panel title, a nested section tab and a selected
leaf whose tab strip lies outside its body bounds.

The deliberate policy correction reserves the existing outer edge bands for
splitting and clips the tab target to the remaining actual title strip. Where a
header starts at the panel top, its top split band is capped at one third of the
header height, at most 12 logical pixels, so the header's middle remains a tab
target even on short native titles. Neutral content, blue preview styling,
release-only commit and workspace-versus-panel ownership remain unchanged.

Responsibility review: `droppolicy.h` retains all edge/tab geometry; both header
shortcuts in `dockscopetargets.h` now call it instead of constructing unconditional
Tab results. No new state writer, controller, timer, dependency or OS path was
added. Production growth is 5 lines in geometry and 2 in scope resolution. Tests
reuse existing policy and shared-layout fixtures. Windows uses this shared code
but remains uncompiled and live-unverified. This is not a completed smoothness
or Native-unification claim. Receipts use the `header-*` prefix under
`build/drag-hover-repair-20261129/`.

Center/group verification: the layout policy at three sizes, hidden drag/release,
actual combined PanelGroup edges, assembled unified workspace and assembled
Native entry/return fixtures all pass. Four edge acquisition regions are checked
against the center target and its distinct full-panel preview. Native live
acceptance and installation remain pending; fixture success does not establish
the physical hover feel or refresh rate.

Verification: layout policy, shared visible-bound geometry, hidden drag/release,
assembled unified workspace and assembled Native entry/return fixtures all pass
after this correction. These checks do not move the user's pointer or operate
the running Resolve project. Resolve remained open on `c94cd0f`, so installation
and live acceptance are pending a saved, closed session.

### Noon recording correction: central tab target and group edge acquisition

Jordan's explicit 12:06:42 recording clarification supersedes header-only tabbing:
the panel center must offer Add as Tab without competing with top/left/right/
bottom split previews. The recording was sampled at 1, 4, 7, 10 and 12 seconds;
at 4 seconds the header offers Tab and at 12 seconds the central body does not.
The shared geometry policy now adds a central target occupying the middle third
of the usable area, preserving neutral approach space between it and the edge
strips. The actual header still offers Tab. Both tab regions use the same existing
Tab placement and full-destination preview; no alternate docking controller or
visual style was added. Initial-region departure protection and release-only
commit remain in the existing drag owner.

The 12:08:43 recording was sampled through the combined-window left/right
approaches and subsequent individual-window drags. Runtime session
`99d7f0af-31ee-4683-9fe2-1d84a13da59b` on `c94cd0f` confirms the combined Source +
Program group acquired Timeline's right split at 17:08:48.887Z (pointer 1625,459;
destination 0,106 1629x1191), then lost it at 17:08:49.076Z. The left edge is flush
with the physical display, making it harder to overshoot. This is evidence of a
brief right acquisition, not a missing right-dock action or a proven ownership
failure. Widening the inside edge strips from 12 to 24 logical pixels makes both
sides easier to acquire while retaining proportional caps for small panels.
The short-header top-edge limit remains at most 12 pixels so its middle remains
a reachable tab target. No physical-display snap or outside-window target was
added.

Production responsibility remains solely in `droppolicy.h`: one shared geometry
selection, five placements, no new state writes, timers, platform calls or
dependencies. The previous assumption that all body points are neutral is
removed from the policy fixtures. Existing drag fixtures now verify free
approach space, center-origin suppression and deliberate leave/re-enter commit.
The actual PanelGroup fixture resolves left, right and center through production
destination selection and checks that preview does not alter its snapshot.
Windows remains uncompiled/live-unverified.

A read-only macOS API comparison also tested NSWindow.windowNumbers against the
existing CGWindowListCopyWindowInfo query: 40/40 Resolve orders matched (three
visible windows). The alternative was not faster: external-process medians
0.312 ms versus 0.244 ms, p95 0.748 ms versus 0.399 ms. No production window-order
API change was made. This external benchmark is not a replacement for timing
the actual drag inside Resolve. Receipts and frame samples remain under
`build/drag-hover-repair-20261129/`.

### Tab reordering and deliberate departure

Jordan requests Safari-like reordering along the strip with deliberate undocking.
The shared renderer previously explicitly disabled Qt's movable tabs. It now uses
Qt's existing reorder mechanism. TabTearOff retains attachment within a strip
padded by 24 logical pixels or twice the platform drag distance, whichever is
larger; departure beyond that tolerance uses the existing tear-off and original
grab anchor, without a hold timer. This is the requested interaction model, not a
claim of matching Safari's animation or measured live latency.

Responsibilities: panellayoutsurface.h constructs the shared split/tab surface
and updates ordered section identities and composite labels. tabtearoff.h only
recognizes deliberate departure. NativeArrangement and PanelGroup only wire the
new reorder notification into their existing save paths. Qt remains the sole
reorder owner, and snapshots read actual widget order. The disabled movable-tab
setting and six-pixel departure tolerance are replaced. Index-only selection
changes no longer invoke full header synchronization when selected content is
unchanged. No second tree, controller, timer, OS implementation or dependency.

The shared-layout fixture verifies order, selected content, refreshed ancestor
section targets and one persistence notification without header/divider work.
The hidden mouse fixture exercises actual strip dragging, small perpendicular
wobble and deliberate tear-off. The existing stack fixture now exercises real
NativeArrangement and PanelGroup reorder -> save -> change order -> restore,
including original-owner recovery. All three pass. Assembled workspace/entry
regressions and the universal build are recorded separately in tabs-* receipts.

Contract mapping: clauses 1/2/11 retain workspace launch, selection and per-page
save entry points; reordered trees use those existing formats. Clauses 3/5/8 use
NativeArrangement restore and PanelGroup dissolve/tear-off, exercised by the owner
fixture. Clauses 4/9 ordinary-launch hotkeys, Commands submenu and flat Panels
entry points are unchanged; this pass does not freshly accept physical keys.
Clauses 6/7/10 retain existing header, band and maximize paths; paint/scaler,
vacancy and real-media rendering gaps remain. Clause 12 assembled regression is
required before staging, and live cursor/hover/refresh acceptance remains open.
Both production callers share the implementation; Windows is uncompiled and live
unverified. No installation, main merge, push or publication is implied.

### November 29 tab candidate installed

Jordan explicitly requested installation after the candidate was staged. Resolve
was closed. Runtime `1a18cda8707d6b85874940541ba9d67ccf065663` is now installed under
transaction `4CBF800F-3D45-408A-9D35-59C475D1DBB7`. All 18 installed files and the
strict bundle signature verify; all 144 protected settings match the freshly
captured preinstall baseline. Exact prior `c94cd0f` files are retained and their
hashes verified. The universal build, shared layout, hidden mouse gestures,
native/floating owner save/restore, assembled workspace and Native-entry checks
passed; installation/rollback rehearsal also passed before the actual install.

This installs tab reordering/deliberate tear-off plus the center-tab and edge
repairs. Resolve has not been launched by this installation step. Physical drag
feel, cursor latency, native GPU/divider refresh and the broader Native styling/
input/unification gaps remain live acceptance work. No main merge, push or
publication. Receipt: `build/drag-hover-repair-install-20261129-tabs/installation-receipt.json`.

### Responsiveness continuation: panel doors, presets and reversible motion

Jordan reports the installed tab/drag candidate is substantially better but
requests further responsiveness, faster preset loading, quicker panel hotkeys,
and short grow/shrink transitions on tilde. Intermittent one-direction tab grabs
remain reported. The extended actual-owner fixture drags either inactive tab in
both directions and preserves selection and strip geometry; it passes on the
installed implementation, so that intermittent live issue is NOT closed.

Existing `1a18cda` runtime evidence includes native visibility operations around
105.6 ms and group drops up to 206.1 ms. This is UI-thread work, not measured GPU
presentation or proof that the hotkey dispatcher itself is slow. Baseline data
is in `build/drag-hover-repair-20261129/response-live-baseline.json`.

Implementation boundaries and removed work:
- GroupPanelHeader now prepares only controls whose selected owner changes and
  leaves an unchanged corner widget in place. NativeArrangement and PanelGroup
  call the shared two-pass mechanism instead of unconditionally parking every
  header. Explicit parking remains for actual destruction/ownership transfers.
- NativeArrangement and PanelGroup skip rebuilding an exactly matching saved
  tree; actual tree changes still use their existing restore path. No second
  layout tree or persistence owner was introduced.
- WorkspaceRestoration schedules ready group/background work on the next event
  turn, replacing fixed 120/200 ms waits. Existing readiness checks and generation
  cancellation remain. Its preset-dispatch timing uses the existing telemetry.
- The panel coordinator routes native door persistence through the existing save
  timer instead of synchronous save/menu work; show/hide remains immediate.
- PanelExpansionController uses its existing readiness predicate immediately
  when satisfied. It still waits for asynchronously acquired native surfaces.
  Its reversible ownership transaction remains the sole expansion state owner.
- New PanelGeometryTransition owns only interpolation of an existing window's
  geometry using Qt's animation mechanism: 120 ms ease-out, restart from the
  current frame, cancellation, exact final bounds, and a short-circuit when a
  geometry update exceeds 12 ms. It never owns/reparents native panel content.
  User tilde restore animates; pressing again reverses. Page changes, preset
  changes, recovery and quit remain immediate and cancel pending motion.
- TimelinePresentationProbe remains read-only diagnostic evidence. Geometry
  snapshots are limited to ten per second, with the existing lifetime cap;
  show/hide/reparent evidence remains uncapped by geometry traffic. No easing
  or queued pointer tracking was added to dividers or window drags.

Verification: hidden geometry tests cover intermediate movement, reversing from
an intermediate frame, stale-callback suppression, exact nonanimated recovery,
host deletion and costly-resize fallback. Header-parent tracking is extracted
from the existing divider fixture for reuse rather than duplicated. Actual native
and floating owners verify bidirectional inactive-tab dragging, zero header
reparents on unchanged visibility, save/restore and retained widget identity on
unchanged restoration. Preset tests verify next-turn readiness and cancellation.
The diagnostic fixture reduces a 300-resize burst from 512 geometry records to
two, retaining structural records. Assembled Native-entry tests cover rapid
restore/re-expand and exact eventual ownership; unified workspace and panel-caller
routing tests pass. Receipts use `response-*` in the repair evidence directory.

Organization review: existing header-placement behavior stays in the header
component, ownership stays with the two layout owners, sequencing stays with
WorkspaceRestoration. Geometry interpolation is a focused new component rather
than added to the oversized panel coordinator. Its two coordinator edits only
wire existing commands/save scheduling. No duplicate controller, state writer or
new package dependency. The shared core serves both platforms; macOS fixtures
run, Windows compilation/live validation remains open.

Numbered contract: 1/2/11 retain preset/per-page persistence and use existing
restore readiness; 3/5/8 retain exact Native return/drag ownership and their
assembled regressions; 4/10 exercise temporary maximize, interruption, band
bounds and restore. 6/7/9 preserve header/band/flat Panels and command routes,
including ordinary-launch hotkeys and Commands submenu. Clause 12 still needs
live GPU, physical hotkeys, hover feel and real project refresh validation.
Native paint/scaler/vacancy and mixed Native/custom input gaps are not closed.
This continuation is not yet installed; accepted `1a18cda` and exact rollback
remain untouched. No main merge, push or publication.

### November 29 responsiveness candidate installed

Jordan explicitly requested installation with Resolve closed. Runtime `a60a162`
is installed under transaction `D0559AD8-C709-45D8-8AEC-90D4CCA6A856`.
All 18 installed hashes and the strict bundle signature verify. All 144 protected
settings match the refreshed preinstall snapshot. Exact prior `1a18cda` files
are retained and hash-verified for rollback. Seven focused/assembled fixture
receipts, the universal build and installation/rollback rehearsal passed before
installation. No main merge, push or publication.

Resolve was not launched by this installation step. Real-media hotkey latency,
GPU/divider refresh, animation feel and intermittent one-direction tab grabbing
remain live acceptance work; installation alone does not close them. Receipt:
`build/responsiveness-install-20261129/installation-receipt.json`.

### November 29 staggered expansion follow-up

Jordan reports staggered motion after a60a162, especially for docked panels.
Installed runtime evidence at 22:36:52.730–.830Z shows 100.039 ms in
`panel.expand.present`: bounds animation starts at .734, the session logs its
show at .738, and post-show callbacks finish at .830. The animation duration is
120 ms. This identifies synchronous preparation after animation start; it does
not measure GPU presentation or establish display hardware as the cause.

PanelExpansionController now suppresses geometry refresh during expansion
preparation, starts interpolation after presentation callbacks, and avoids
calling the visibility setter when expansion/restore does not change visibility.
A physically hidden expansion host still uses the existing reveal path. Real
hidden-state changes retain their existing notifications. The old unconditional
setter and pre-preparation animation start were removed. The controller remains
the transaction owner; PanelGeometryTransition remains the existing motion
mechanism. No parallel state owner, dependency, OS API or coordinator growth.
The added preparation phase is private transaction state with cancellation reset.

Focused hidden regression tests exercise actual ManagedPanelSession ownership
in independent and grouped hosts, inject 90 ms preparation work and a synchronous
band geometry callback, then check intermediate and exact final geometry. They
verify zero redundant visibility notifications and preserve real reveal/hide
notifications. Panel command tests pass; an existing snapshot assertion was
updated to check original placement plus retained interface presentation rather
than incorrectly requiring the snapshot to omit interface fields. Assembled
Native entry fixture passes (failures=0), including band combinations, Native
return, floating-group return and rapid reversal. Evidence:
`build/drag-hover-repair-20261129/stagger-commands.log` and `stagger-entry.log`.

Contract review: clauses 4/7/10 exercise actual maximize and restore entry points
and settled bounds; clauses 3/5/6/8/9 retain assembled Native, title drag, flat
Panels and band regressions. Clauses 1/2/11 persistence and workspace restoration
are not redesigned here. Clause 12 real-media GPU and physical interaction
acceptance remains open, as do divider cadence, preset reconstruction and the
intermittent tab drag issue. Windows compile/live verification is still open.
This is a source/fixture correction, not a claim of smooth live animation.
The installed a60a162 and its 1a18cda rollback remain untouched.

Build follow-up: clean source `34fd45a` compiled universally (arm64/x86_64).
Signed staging and temporary-root atomic install/exact-rollback rehearsal pass;
those rehearsal messages are not an actual installation. Candidate receipt:
`build/stagger-repair-install-20261129/build-receipt.json`. Runtime SHA-256:
`d38db3f3adb890709cb46670ebd043a34eddce4760e9168eecea46f429e24b6d`.
All 127 protected paths in the original keyboard worktree still match its saved
baseline. The active branch's two pre-existing differences from that baseline
are unchanged from pre-repair HEAD. Staging preserves 18 installed files and
144 settings files; the actual installation remains a60a162. Resolve PID 6812
is still running, so loading this correction and measuring real GPU motion
requires a later restart. No live project changes, install, merge or publication.

### November 29 stagger repair installed; retained presets and resize follow-up

The later closed-Resolve installation of `34fd45a` completed under transaction
`60284628-6E65-4BA6-ADF8-62FA88BA918C`. All 18 installed hashes, strict deep
signature and 144 protected settings verified. Exact a60a162 rollback files
are retained. Receipt: `build/stagger-repair-install-20261129/installation-receipt.json`.
This supersedes the staged-only status above; no live smoothness acceptance.

The next candidate keeps compatible preset changes inside the existing native
arrangement owner. WorkspaceRetention is a stateless eligibility policy:
same page, ownership kind, anchor and panel membership, no floating groups and
unchanged outside-panel state. Independent tools keep their existing preservation
policy. Different owners/membership use the established full restore. The first
two current user presets meet this conservative policy; the other two do not.
WorkspaceRestoration selects the path and retains its original full rollback.
NativeWorkspaceBinding applies the pending presentation through NativeArrangement;
PanelControls only wires eligibility. The old unconditional dock before every
preset is replaced for eligible layouts; no parallel controller or state owner.

TimelineSceneUpdates now consumes layout notifications already covered by a
synchronous geometry observation. The old pending timer repeated the completed
resize work. Pending paint survives, and later or unobserved capture-time changes
still schedule reconciliation. The regression failed three checks before this
change and passes after it. Native painting/input behavior remains under the
existing viewport regression suite; no native GPU paint suppression was added.

Verification: production Save/Restore actions alternate horizontal, vertical and
tabbed presets, visibility in both directions and selected tabs for scoped and
whole-workspace owners. Native content cells retain identity throughout all ten
restores. Policy/failure rollback, assembled Native entry, unified workspace,
Timeline follow-up and Timeline content viewport fixtures pass. Evidence logs
are in `build/drag-hover-repair-20261129/`: `retained-preset-flow.log`,
`retained-preset-policy.log`, `retained-native-entry.log`,
`retained-unified-native.log`, `timeline-layout-before.log`,
`timeline-layout-after.log` and `timeline-layout-viewport.log`.

The extended dense-Timeline benchmark separates resize dispatch, event processing
and forced capture. At 100% scale p95 is 0.109 ms dispatch, 22.562 ms event drain,
3.107 ms forced capture, 25.664 ms total. These are synthetic Qt CPU workload
measurements, not GPU frames or an improvement comparison. Remaining repaint
cost is above the 16.7 ms 60 Hz budget in this workload. Artifact:
`build/drag-hover-repair-20261129/timeline-resize-performance.json`.

Organization review: eligibility is the focused new 39-line shared module;
sequencing, ownership and paint scheduling remain in their existing modules.
The coordinator adds only seven wiring/include lines. No new persistence writer,
dependency or OS API. Existing fixture setup is reused for assembled presets;
tests do not define an alternative layout model. Both platform callers share
the changed core; macOS fixtures run, Windows compile/live verification is open.
All 127 protected paths in the original keyboard worktree still match baseline.

Contract reread: 1/2/11 exercise saved workspace application, rollback and original
persistence flow; 3/5/8 retain the assembled Native return/title drag/owner flow;
4/7/10 retain band bounds and temporary expansion, with Timeline resize/input
regressions. 6/9 retain the unified header and flat Panels flow. Ordinary-launch
hotkeys and Commands submenu routes are unchanged. Clause 12 actual GPU motion,
physical tab grabbing, real-media divider cadence and remapped input remain live
gates. Source/fixtures complete for these bounded changes; build/installation of
this follow-up will be recorded separately. No main merge, push or publication.

Installation follow-up: source `d5e3afd` built universally, signed and passed the
temporary-root install/exact-rollback rehearsal. Jordan quit Resolve and asked
whether all requests had been followed; the reply explicitly kept divider paint,
docked animation smoothness and intermittent tab grabbing open. Installation
completed under transaction `2EC1AD50-CE49-41EC-A309-3BB05A2D28E0`. All 18 installed
files, strict deep signature and 144 fresh preinstall settings hashes verified;
the exact installed 34fd45a files are retained for rollback. Runtime SHA-256:
`dc4c88d9a353ee2a1396ba77773f62a80fb0f058266731456dc52b52e6c93e69`.
Receipt: `build/retained-workspace-install-20261129/installation-receipt.json`.
Resolve was reopened; runtime events identify d5e3afd and the visible Edit
workspace contains the project Timeline and arranged panels. No project editing
or automated gesture acceptance was performed. A screenshot tool delay is not
an application timing measurement. Loaded/visually started is not live smoothness
acceptance. No main merge, push or publication.


## November 29 follow-up: expand within the workspace and shorten motion

Jordan clarified that divider lag means low apparent frame rate, and that tilde
on a grouped panel must expand within the existing workspace rather than undock.
The shared transition is now 90 ms (previously 120 ms). GroupedPanelExpansion
borrows the retained cell layout into a child of the same workspace window;
ManagedPanelSession delegates that transfer and retains scaling/native ownership.
The old temporary WorkspaceFloatingHost expansion path is removed. The expansion
controller converts global viewport bounds into parent-local child geometry;
native priority remains limited to actual OS windows. Independent floating panels
retain their existing expansion policy. This does not yet replace temporary
undocking for an unleased panel in Original Resolve UI.

PanelTabBar adapts coalesced pointer moves to Qt's existing movable-tab mechanism.
Qt 5.15.2's leading-edge hit test can miss every insertion point when a large
pointer event moves a tab beyond the last tab; the before fixture failed nine
checks. The adapter feeds intermediate positions to Qt, with no second tab-order
model. Tests now cover 2, 3 and 6 tabs, both directions, repeated grabs and middle
insertion. Existing TabTearOff remains the deliberate-detachment owner. Physical
pointer feel and overflow scrolling remain live acceptance gaps.

WorkspaceRestoration now acquires consecutive ready native panels in one turn,
yielding only when a requested surface is actually pending. Cancellation and full
rollback retain their existing generation owner. PanelControls wires deferred
host presentation for panels destined for the native arrangement, and preserves
immediate restore wakeups instead of replacing them with 250 ms waits. The content
session uses the same deferred-show policy as the widget session. NativeArrangement
applies visibility/proportions to its newly built tree instead of building it twice.
The assembled full restore asserts completion within dispatch and observes zero
Show events for temporary floating hosts. Presets with asynchronous native
readiness or independent floating groups still need visible runtime verification;
there is no claim of atomic compositor presentation for every possible preset.
Completion events now include transaction_ms through readiness waits, distinct
from dispatch timing and from actual first-frame presentation.

TimelineSceneRenderer reuses raster capacity across nearby viewport sizes, with
128 by 64 pixel capacity increments and the existing 64M-pixel allocation ceiling.
It still repaints current native content at full resolution; damage and geometry
updates are not delayed. Fractional-scale fresh-capture checks and existing pixel,
input, hidden-memory-release and viewport regressions pass. A sequential optimized
synthetic comparison (no concurrent compilation) measured resize p95 in milliseconds:

| Scale | Before | Candidate |
| --- | ---: | ---: |
| 70% | 35.060 | 36.133 |
| 100% | 27.631 | 25.372 |
| 147% | 23.833 | 23.804 |
| 213% | 21.284 | 19.827 |
| 300% | 47.650 | 43.882 |

These are one-run synthetic Qt CPU measurements, not display FPS or native GPU
acceptance. They show a modest, inconsistent benefit and remain above a 60 Hz
budget. Divider smoothness is still open. Evidence: build/divider-buffer-baseline.json
and build/divider-buffer-candidate.json. The earlier concurrent-build baseline
is not used as the comparison.

Passing hidden fixtures: tab-pointer-after.log, inplace-expansion-sessions.log,
inplace-expansion-motion.log, inplace-native-entry.log, inplace-unified-workspace.log,
preset-batched-staged.log, preset-transaction-timing.log and
divider-buffer-correctness.log, all under build/. The new timing test specifically
waits for readiness before completing and checks that the reported duration includes
that wait. The native-entry fixture distinguishes OS geometry from child geometry.

Organization review: layout transfer moved out of the large session into the
focused GroupedPanelExpansion module, replacing its old floating implementation.
PanelLayoutSurface constructs the Qt adapter; it does not gain a gesture model.
Restore sequencing, native tree ownership and raster allocation remain in their
existing modules. No new persisted state writer, OS API or dependency was added.
The changed content-session signature has one production caller in shared
PanelControls, included by both macOS and Windows. macOS fixtures pass; Windows
compilation and runtime verification remain open. All 127 protected keyboard
worktree paths still match the original baseline.

Numbered contract reread and entry-point mapping: clauses 1/2/11 use existing
Save/Restore actions plus the full and retained preset fixtures; 3/5/8/12 use the
assembled Native return, direct title-drag callback, vacancy, saved restore and
persistence flow; 4/7/10 use the expansion command/controller, same-window assertions,
all band combinations, reverse-in-flight and viewport tests; 6/9 use the unified
header/flat Panels fixture. Ordinary-launch keyboard routing and Commands submenu
are unchanged. Actual GPU rendering, physical tilde/tab gestures, real-media divider
frame cadence, page switching, remapped keys and Relay/Deliver remain live gates.
No final experience acceptance is claimed. Source/fixtures are ready; build,
installation and live acceptance are recorded separately. Installed d5e3afd and
its rollback are preserved. No main merge, push or publication.


Installation follow-up: clean source 05d5344 built for arm64/x86_64 with the existing
keyboard/Speed Editor preview enabled, passed strict signing and temporary-root
atomic installation/exact rollback. Resolve was confirmed closed. After standard
macOS administrator authorization, installation completed under transaction
1B9DBB87-305F-4EF1-87E6-A2D262ED8566. All 18 installed hashes, deep strict signature,
145 protected settings hashes and exact retained d5e3afd files verified. Runtime
SHA-256: c3d879040aad1277d1440299a1abe377e9d75c1cc92eee0d1e604b528fc7b86f.
Receipt: build/inplace-workspace-install-20261129/installation-receipt.json.
A fresh Resolve process emitted build 05d5344 events (PID 14206); UI inspection
returned Project Manager. The UI inspection tool stalled for roughly 57 minutes;
that duration is not a Resolve performance measurement. No project gesture or GPU
smoothness acceptance occurred. In-project animation, preset presentation and
divider frame cadence remain open; installed/loaded is not experience acceptance.
No main merge, push or publication.


## November 30 preset regression: nested Mixer acquisition

Jordan reports that presets no longer load in installed 05d5344; tab reordering
is accepted and must remain unchanged. Runtime events show repeated 10-second
Mixer readiness timeouts followed by rollback. All four saved presets remain in
Arrangements.json, byte-identical to the preinstallation copy (SHA-256
bf853d64a1d47abbf9b552691382b041bec9baff8f15fec455c47053f3a7a2a7).
Evidence and an additional preset backup are in build/preset-regression-20261130/.

Cause: the deferred-show optimization stages Timeline invisibly before acquiring
Mixer, which is a descendant of Timeline in Resolve. Toggling Mixer cannot make
it visible through a hidden ancestor. The earlier assembled fixture did not model
this nesting, so its zero-temporary-window check missed a real native dependency.

WorkspaceRestoration remains the sequencing owner. It now snapshots native widget
ancestry and acquires deeper requested surfaces first, retaining registration order
at equal depth. Child acquisition still completes before another request; genuinely
pending native activation still yields. The old unconditional registration-order
acquisition loop is replaced; no second state owner, persistence writer, visibility
bypass or coordinator responsibility is introduced. Tab and animation code is
unchanged. Both platform callers consume the same shared implementation; Windows
compile/runtime verification remains open.

The existing assembled preset fixture now contains a native-toggle-driven Mixer
inside Timeline. It fails three checks before the repair and passes after it.
It also passes repeated scoped/managed full restores with delayed native Mixer
activation, horizontal/vertical/tabbed retained presets, hidden state restoration,
and zero temporary staging-window Show events. Cancellation/rollback tests pass.
Logs: build/nested-preset-before.log, nested-preset-after.log,
nested-preset-delayed.log and nested-preset-rollback.log. All 127 protected keyboard
worktree source paths still match baseline. Diff reviewed for responsibility,
ancestry snapshot lifetime and state writers; this is a local sequencing repair.

Contract reread: clauses 1/2/3/8/11/12 exercise production preset restore and return
with real sessions and native ownership; 4/7/10 expansion/bands and 6/9 header,
Panels and ordinary-launch command routes are unchanged and retain their existing
regression evidence. The missing real-native nesting is now part of the assembled
fixture. Source tests are not live acceptance: the exact user preset needs a fresh
Resolve run with the repaired binary. Build/install outcomes follow separately;
no main merge, push or publication. This regression rejects 05d5344 for preset use.


Preset repair installation: clean source 5d93354 passed the universal arm64/x86_64
build, deep strict signature, nested immediate/delayed/repeated preset checks,
rollback/cancellation and assembled Native-entry regression. The staged atomic
install/exact rollback rehearsal passed. Jordan explicitly quit Resolve for the
repair; process absence was independently verified. macOS-authorized installation
completed under C6AEBFCC-43AB-462F-87C1-7174EB95F144. All 18 installed files, 144 fresh
preinstall settings hashes and exact rollback verify. All four saved presets remain
byte-identical. Runtime SHA-256:
7ba774ddd6950eb7965ce39820a84ff7ff82f1b7846fdb492ce8fd8f11c1f62c.
Receipt: build/nested-preset-install-20261130/installation-receipt.json.
Resolve remains closed after installation; actual preset completion/speed in the
user project is not yet accepted. Accepted tab behavior was untouched. The earlier
d5e3afd rollback is still retained in the previous installation transaction.
No main merge, push or publication.
