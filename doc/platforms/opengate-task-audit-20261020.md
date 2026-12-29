## December 29 marker merge and timeline candidate b9d3c51c

GitHub main advanced to 3aa95fed with the four marker commits for
fractional ruler positions, live grouped movement, annotation stacking and
pan projection. Eight focused macOS checks passed on the integration
branch. The universal helper passed bootstrap and strict signature checks.
The diagnostic probe and timeline stack remain on the feature branch.

The 4:09 recording at 2:45 shows the upper marker losing its custom
presentation when the lower strip selects a blank tab. NativeMarkerPaint
now detects the page independently of the active sequence. NativeMarkerPanes
keeps visible Edit owners and only acknowledges a first inactive snapshot.
It no longer runs edit reconciliation during inactive repaints. A blank tab
has no command target. The pane fixture verifies retained layer identity,
saved paint, reacquisition and actual page departure with simulated IDs.

At 34.96 seconds in the 4:32 recording, the seven-pixel streak starts at
physical x752, crossing the title and both tinted regions but skipping the
clip. Event 1083 on ab64f8b3 recorded the four-point playhead cutout at
x377 on the 2x canvas. The streak persisted at that position during zoom.
The managed MarkerPaintLayer now clips the cursor during painting and
invalidates the two affected strips instead of cutting a moving hole in
the widget mask. Original Edit and Fairlight keep the default mask route.
The probe continues after boxes close. The paint fixture checks the old
column, live cursor and clip pixels through 12 changes at 2x. Marker live,
pane, preview, paint, box and ripple checks passed. The correlation is
strong. Actual backing-store behavior remains a live check.

The 4:09 recording at 1:27 shows the managed add replacing the original
strip with Select Timeline. Event 2651 recorded one view despite a 1575
point temporary height. The 21.1.1 arm64 add action can substitute a
current ID after the capacity check. The old resize could be overwritten
by layout activation. NativeTimelineCapacity now holds the minimum height
through the queued native action, then restores it. NativeTimelineTabAccess
verifies the controller's container, toolbar and splitter at UI offsets
0x1a8, 0x2f8 and 0x358 before counting its native IDs at +0x98. The
add log includes the before and after counts. NativeTimelineAdd protects
the original strip only if the same project and pane end up with a sole
blank tab. It uses the native menu and tab selection commands. The stack
coordinator wires the callbacks. The existing native click remains the
entry point for the button, layout menu and drag.

Five consecutive stack runs passed with a simulated layout reset, deferred
creation and two-tab recovery. The fixture also checks tab hit targets,
side-by-side and vertical orientation, floating, return and active roles.
Tab scrolling, panel scale, timeline control, follow-up, first-open,
native entry and panel-caller checks passed. Native entry emitted QPainter
warnings. Two physical pointer comparisons failed in the concurrent
viewport run. The isolated rerun passed. Prior candidates also showed
this intermittent result. The pointer implementation is unchanged.

Items 1–9 and 11 have fixture coverage through managed entry, title drag,
vacancy reclaim, bands, maximize, workspace protection and Native return.
The stack and viewport checks cover the timeline portions of items 9–10.
Item 12 still needs actual pointer input, GPU painting, stack creation,
Source routing, persistence, remapped hotkeys and Relay/Deliver. The
ordinary-launch hotkey and command submenu remain separate live checks.
Windows was not tested. No live project changes or installation.

The clean universal candidate is local at
build/macos/candidates/b9d3c51c/Unbound.dvcp.bundle. OpenFX discovery,
bootstrap, both architectures and strict deep signature validation passed.
Widget SHA-256 cb8f6059c3017d913a1d8756e0afb4592aacfafdf3e52280ea6f1e3285fb5b5e.
The installed helper remains ab64f8b3. No release publication.

## December 29 installation of ab64f8b3

The 57 hidden fixtures passed on packaging commit e0a134bb. Receipt
build/macos/verification/e0a134bb38-hidden-20261229T153713Z/receipt.json.
The launcher and workflow request self-tests passed. The 0.0.3 tester
preview ab64f8b-pkge0a134b verified its payload and checksums. Installer
SHA-256 051133b85f0582f903fdf60f523861822714ba180f6cc7f22509c56a066ea78c.
The separate workspace-reopen result below remains open.

The macOS upgrade completed with Resolve closed. The installed app and
helper passed strict signature checks. The helper matched the candidate
byte for byte. The installed runtime manifest matched the support copy.
The external release manifest also records notarized false. All 32 profile
JSON hashes matched before and after installation. Transaction
A3110391-811D-4860-80B4-2688FE23CC87 retained 68 of 68 entries, including
the verified aac9b105 widget and the rollback command.

Resolve process 99133 reported ab64f8b3 at helper startup, menu attachment,
controls ready, the workflow command bridge and footer visibility completion.
Panel discovery logged 14 unmatched menu entries. Live evidence covers
startup only. The actual timeline gestures, Program and Source routing,
native GPU painting and stack restoration remain open under item 12.
No production change, publication or merge during installation.

## December 29 OpenGate timeline candidate ab64f8b3

The local bundle is build/macos/candidates/ab64f8b3/Unbound.dvcp.bundle.
The clean build passed OpenFX discovery, the IO bootstrap and strict deep
signature validation. Both binaries contain arm64 and x86_64. Widget SHA-256
9892273d522c279dc204c20acb2d289575e254bde021ce82ddb251093a2e3e1c.
The installed helper remains aac9b105. No push, merge or publication.

TimelineLayoutMenu replaces the inline layout menu in NativeTimelineStacks.
Timeline View Options and the flat Panels menu both reach TimelineStackLayout's
existing floating-window owner. The last docked tab requires a visible
replacement before floating. Closing the last docked view returns a floating
one. A verified Select Timeline slot is now part of the project record.
TimelineAttachedPresentation still owns the tab visibility choice separately
from the toolbar. TimelineContentScale replaced the single factor applied to
every view with a per-project, per-sequence override in the existing workspace
snapshot. TimelinePaneControls presents the native role beside the tab and
opens the existing scale menu. It requires a supported horizontal native row.
NativeTimelineDestination handles confirmed Program history and the Source-only
Insert shortcut or tool button. NativeTimelinePlayheads schedules reconciliation
on membership and role changes. Resolve retains control of transport.

The broad REA string search timed out and the session was closed. Targeted
local reads of the 21.1.1 ARM64 slice identified TabBarClicked(int) and
TabBarClose(int) at file offsets 0x89c19b3 and 0x89c1a93. The connections
at 0x1030dc1f4 and 0x1030dc250 target OnTabBarClicked(int) and
OnTabBarClose(int). The click path reaches 0x1030e2778, then 0x1030e1294
and the TabSelected signal at 0x102bba1e8. The receiver connection at
0x102d7b058 targets OnTabSelected. NativeTimelineTabAccess now calls the
verified controller instead of emitting the generic Qt close signal.

The stack fixture passed five consecutive runs after the close change. It
checks cross-strip order, the native chevron, split and float, the empty
slot, timeout, return from both menus, close recovery and Program and
Source routing with simulated controllers. Panel-scale, timeline-control,
content-viewport, tab-scrolling and follow-up fixtures passed. The shared
scale tests cover two different sizes, identity changes, stale popup actions
and snapshot restoration. Windows was not run.

The assembled first-open, native-entry and panel-caller fixtures passed.
Native entry emitted QPainter warnings. These cover items 1–9 and 11 through
managed entry, title drag, vacancy reclaim, band visibility, maximize,
workspace selection and Native return. The stack and viewport fixtures cover
the timeline parts of items 9–10. The separate workspace-reopen fixture
failed four checks in both the candidate and the archived eb7a9d26 baseline.
It attempts panel-manager undocking in Native mode, where the current
controls gate manual undocking. The failures concern detachment, two group
operations and the unnamed arrangement. The live sequence in item 12 remains
open, including actual viewer switching, native Insert dispatch, GPU painting,
shortcuts and restart. Resolve owns playhead position and inactive tab
membership. Independent restoration of those states remains unverified.

## December 29 cross-strip transfer

Commit 315e7d54 extends the existing TimelineTabDrag drop path with a
visible insertion point. NativeTimelineStacks forwards the slot to
NativeTimelineTabs, which uses the existing native add and select actions,
then moves the verified destination tab before closing the original.
The split-capacity requirement now applies to new panes only. Native
clicks, tab buttons and in-strip reordering keep their original path.

The macOS Qt fixture passed five consecutive runs. It exercises a shared
strip with no spare pane, insertion before an existing tab, a delayed
scene change and preservation of the sibling tab. The native controller
is simulated. The fixture also covers a scrolled chevron click, split,
float and return. No new bundle or installation. Live Resolve, Windows,
and the assembled entry test in item 12 remain open.

The Edit timeline options menu contains Timeline Layout. The shared
toolbar and tab visibility have separate saved settings. The current
float path can hide the last docked slot. Independent pane percentages,
role labels and a last-view policy remain design questions.

## December 29 native Add Timeline View and tab targets

Resolve Studio 21.1.1 ARM64 slice SHA-256
801848888e276e40cefcc89011155702ddf67bb6ecfccff4de60ff505685e2a9.
The local Qt metadata and disassembly show the following route.

- UiTiLayoutContainerImp connects clicked() from UI +0x50 at 0x1030dc2f4
  to OnAddSequenceView. Its Qt method 7 branches at 0x102bb9e50 to
  0x1030e3570, which emits AddSequenceView via 0x102bba0a0. The connection
  at 0x102d7aee8 reaches UiConformerPanelImp method 71 at 0x102d955f8.
- The Add Timeline View action at 0x102d95758 constructs
  UiTlActAddRemoveTimelineView. Its add branch at 0x105855f0c calls
  0x1058561a4. The capacity check at 0x1058561e0 calls 0x102d92b74
  again. When it fails and the flag at 0x1058561f4 is set, the action
  substitutes the current view ID. The action creates a pane at
  0x105856238 only when that ID is absent.
- The capacity check reads frameEditPageWidgetsContainer at UI +0x1a8
  and frameEditToolbarTop at +0x2f8. One mode scales the container
  by 0.75. The check reserves 173 pixels per view, one per gap and 21
  more. The same calculation drives the button setter at 0x1030dd728.
- Resolve sets timelineViewsSplitter at UI +0x358 to vertical at
  0x102d786d0. It adds a QFrame at 0x102d7aa98 and installs its
  controller and timeline in that frame. The sizing pass at 0x102d93330
  divides the splitter height by its count. OpenGate uses the existing
  TimelineStackLayout and TimelinePaneFloats paths to move that frame.
- The tab constructor gives Select Timeline and Close Timeline Tab
  separate QPushButtons at 0x1030daf74 and 0x1030db114. The native
  controller installs them on the right and left at 0x1030e06cc and
  0x1030e0718. The tab body remains the drag target.

NativeTimelineCapacity now handles both checks. On release of a verified
managed control, it temporarily sizes the parked container for the
visible splitter budget and restores it on the next event turn. This
covers a direct click, a tab split and the layout menu through the same
native click path. The new timeline.stack.add event reports the temporary
height and resulting view count. TimelineTabDrag now uses the visible
strip instead of the full scrollable width and reserves both tab widgets.

The Qt fixture reproduced a click that added no pane under the earlier
button-only adjustment and a missed edge drop on a long scrolled tab.
Five consecutive runs passed with simulated native allocation, a physical
Qt button event, one chevron click, an edge split, floating and docking
the new pane with the same scene. Tab scrolling, viewport and timeline
follow-up also passed. These checks cover the relevant parts of item 10.
Actual Resolve click delivery, the native allocation and the full live
entry flow in item 12 remain open. The shared tab code is called by the
macOS adapter. Windows was not tested.

The clean universal candidate is local at
build/macos/candidates/eb7a9d26/Unbound.dvcp.bundle. Bootstrap, both
architecture checks and strict signature validation passed. The installed
build remains aac9b105. No publication or merge.

## December 29 marker pan diagnostic candidate

The clean universal macOS candidate is local at
build/macos/candidates/7fa55689/Unbound.dvcp.bundle. Bootstrap, strict
signature checks and both architecture checks passed. No install or
publication. The previous installed build remains in place.

The Edit marker fixture reproduced a 40-pixel horizontal scroll with
damage confined to the old and new cursor strips. The cursor shortcut
accepted that pan before 6aa8dcbe. Both pane paths now use the last full
projection's view mapping to reject that shortcut. The fixture passed
after the change and still exercises ordinary cursor motion.

The per-pane probe logs marker.paint.pan to events.jsonl during motion
with open annotations. It records surface coordinates, projected and
current cursor, mask geometry and accumulated paint regions. Geometry
is sampled at the end of each burst. Region lists are limited to twelve
rectangles with the total count retained. No note content or screenshots
are captured. The pane test read the log and verified a cursor crossing,
the box cutout and a delivered box paint. Marker live, pane, preview and
timeline stack fixtures passed. Item 10 has fixture evidence for these
paths. The original gray strip, live rendering and item 12 acceptance
remain open. The earlier entry evidence below covers the listed builds.

## December 29 annotation stacking candidate

The clean 064311f7 universal macOS build is in
build/macos/candidates/064311f7/Unbound.dvcp.bundle. Both binaries contain
arm64 and x86_64 slices. Bootstrap and deep strict signature checks passed.
The candidate is local. The installed build remains aac9b105.

MarkerPaintLayer now places returning paint beneath the lowest annotation
on its own surface. The preview fixture reproduced a changed pixel inside
a pinned box before the fix and verified the same pixel across both full
projection and playhead-only refresh afterward. NativeEditMarkerProjection
now rejects a track-only guide when the playhead disappears. The marker
live fixture checks that the old cursor region clears. Marker preview,
live, paint, box, pane and timeline stack fixtures passed.

The recording shows a strip through Visual after panning at 3:42 while
the playhead is over VFX. The specific frozen pixels still require live
Resolve verification. For item 10 the tests cover overlay painting,
pan, zoom, pinned box ownership and stacked timeline interactions.
The earlier numbered entry evidence below belongs to its own build.
The full entry flow and item 12 live checks remain open on this candidate.

## December 29 managed timeline and four-finger preview candidate

The clean da9db43a universal macOS build passed bootstrap and strict
signature checks. The local bundle is in
build/macos/candidates/da9db43a/Unbound.dvcp.bundle. The hidden receipt
build/macos/verification/da9db43a21-hidden-20261229T064153Z/receipt.json
reports 57 passes and unchanged source. This candidate is separate from
main and the installed aac9b105. Both macOS architectures built. The native
capacity adjustment is limited to verified Studio 21.1.1 ARM64 controls.

The 21.1.1 ARM64 layout constructor assigns btnAddNewTimelineView to
the UI object at +0x50. The controller's 0x1030dd728 setter receives
the result of 0x102d92b74 through 0x102da36d8. That calculation reads
frameEditPageWidgetsContainer contents and frameEditToolbarTop height,
reserving 173 pixels per view, gaps and 21 additional pixels. OpenGate
can park the native container while the visible splitter has room.
NativeTimelineCapacity verifies the managed owner, original container,
button identity and current extent. It restores the native restriction
when the splitter shrinks. NativeTimelineStacks schedules the check on
layout changes. The plus button, menu and drag retain their click path.
The fixture uses a parked native layout and simulated Resolve button
handler. It checks a disabled button, a lone tab split, insufficient
height, a disabled parent, cancellation and return to Native. The actual
container measurements in the recording were unavailable.

The 1:19:42 recording shows a marker moving on mouse drag and lagging
behind the clips during a four-finger move. NativeEditCapture carries
preview, cleanup and completion through the existing native operation.
NativeRulerMarkerDrag tracks one clip during motion and reuses the
existing marker paint and box offset. The final compound still measures
the full selection. Native operation, marker, horizontal and vertical
gesture, keyboard, pane, preview, paint, box and ripple fixtures passed.
The viewport pointer comparison failed intermittently on both the
previous branch and this candidate. The last candidate run passed.

The numbered entry mapping below applies. The combined hidden run
covered first open and restart, workspace protection, native entry,
panel titles, docking, flat Panels, toolbar reveal, page transitions
and saved state. The paired startup and displayed panel suite ran on
the preceding refactor commit. Live Resolve stacking and drag preview,
GPU playback, actual key routing and Relay/Deliver still need observation.

## December 29 marker merge and panel undocking

GitHub main 4b367d64 contains the tested marker and gesture integration
d6a163d9 plus the latest README. The universal macOS widget built. All 57
hidden fixtures passed with clean source at the start and finish. The
assignment fixture exercised removal, Save, search and independent speed
bindings. The monitor, horizontal and vertical drag, marker preview, paint,
box, pane and ripple fixtures passed. The full candidate branch retains
stacking and the fractional ruler fix. The installed build is aac9b105.

The recording showed the add-view button disabled in OpenGate on Timeline 2.
Original Edit added a view on the same timeline. The log showed Z and X
reaching Resolve on Timeline 6 and Screen Record with a readable cursor
and unavailable ruler. The native move compares frame and fraction. The
candidate now preserves unique fractional keys and reports the specific
read failure. The synthetic tree test covers both directions, off-screen
markers and collisions. The exact cause on those two timelines is open.
Two distinct markers sharing one display frame are still ambiguous.

The separate refactor moves undock eligibility, native preparation,
readiness, cancellation, acquisition and saved floating state to PanelUndock.
PanelControls retains workspace updates and the attached toolbar reveal in
showPanel. The unreachable toolbar branch and the previous readiness path
were removed. SurfaceReadiness remains the event observer. The universal
macOS widget built and the late-reveal cancellation fixture passed. Both
platforms include the shared controller. Windows runtime validation is open.

Contract 1–3 and 5 use the paired first-open fixture, workspace menu,
Save and Update protection, Original Edit, gold key, Show Page and restart.
Items 4 and 6–10 use the same fixture and native-entry, hidden controls,
attached toolbar, stack docking and panel session tests. These exercise
backtick, monitor placement, header and footer visibility, native title
dragging, vacancy reclaim, flat Panels, navigation, maximize and restoration.
Items 11–12 use the page return and fresh-process checks, including hidden
footer choices. The panel fixture passed after correcting its workspace mode,
group overlay, animation timing and drop coordinates. Native-entry emitted
QPainter warnings. Actual Resolve pointer input, rendering, stacked views,
page switching, remapped shortcuts and Relay/Deliver remain live checks.

## December 29 installation of aac9b105

Installed macOS 0.0.3 tester preview aac9b10-pkg460bd64 with Resolve
closed. Package checksums, installer payload checks and strict signatures
for the app, loader and widget passed. The installed bundle matched the
candidate byte for byte. All 32 Unbound JSON settings hashes matched
before and after installation. Transaction 75509564-6B70-4A58-B233-7EB22F5BB060
retained all 68 entries. The backup widget hash matched 864a0e6a.

Resolve process 73734 reported aac9b105 at helper startup, workspace menu
attachment, controls ready, command bridge and footer visibility completion.
Panel discovery reported unmatched PlayerOptionsMenu entries alongside
panel menu readiness. The numbered fixture mapping below applies to the
installed bundle. Live startup reached the workspace and footer controls.
The actual Media Pool switch, pointer gestures, viewer routing, GPU paint,
Native return and restart with unsaved edits remain live checks. No production
files changed during installation.

## December 29 Media Pool timeline switch candidate aac9b105

Built on integration/dec28-source-transfer with standard startup and input
customization. The universal bundle is in
build/macos/candidates/aac9b105/Unbound.dvcp.bundle. Bootstrap and strict
signatures passed for arm64 and x86_64. Widget SHA-256
b67637bb28f6141bae7cf95976560778b46a369bc6d4f602bdbace10d01a5ed3.
The installed build remains 864a0e6a.

NativeTimelineSwitch replaces the two scheduled title checks in
NativeTimelineStacks. A Media Pool double-click starts bounded checks
for a changed Program sequence. NativeTimelineTabAccess verifies the
project, active view, controller, selected tab and sequence. For an
existing match, the native controller selects the tab. For a lone stale
tab, the native replacement helper updates its binding and title. The
transfer coordinator no longer owns title repair. The switch cancels on
new input or a project change and leaves ambiguous bindings alone.
The controller and replacement entries are 0x1030e102c and 0x1030dd868
on Resolve 21.1.1 ARM64 and 0x103105fc8 and 0x103102804 on 21.2.2 ARM64.
The second image matched the function bodies and branch targets.

The Qt stack fixture passed with simulated native callbacks for both
directions, selection after reorder, a delayed switch, a scrolled strip,
an already correct binding, a project change and sibling isolation.
The clean 57-test receipt is in
build/macos/verification/aac9b105ab-hidden-20261229T050509Z/receipt.json.
Paired Edit first-open and restart passed separately. Contract items 1–3
and 5 use first-open, workspace Save/Update, Original UI and footer
visibility across restart. Items 4 and 6–10 use native entry, title drag,
vacancy reclaim, bands, flat Panels, navigation, maximize, timeline
overflow and docking. Items 11–12 use page restoration and the restart
child process. Native entry logged QPainter warnings. The real Media Pool
double-click, native controller call, pointer input, viewer routing, GPU
playback, remapped keys and Relay/Deliver require live verification.
The new adapter is macOS-specific. Windows has its own tab scrolling path.

## December 28 local candidate be21d9ca

Built on integration/dec28-source-transfer with standard startup and input
customization enabled. The universal bundle is in
build/macos/candidates/be21d9ca/Unbound.dvcp.bundle. Bootstrap and strict
signature checks passed for the loader and widget on arm64 and x86_64.
Widget SHA-256 035bea88cb0503ddada0313e582bb1349a4d079185f71193e0e7320fbdc44faa.
The running installation is 864a0e6a.

The recording's input log showed tab presses, movement and releases.
TimelineTabDrag now admits a lone tab at its own pane edge. NativeTimelineTabs
uses the existing Add View button, retains the original scene and places it
on the chosen side. Resolve supplies the second pane. The coordinator retries
pending transfers for up to 1.5 seconds. The Media Pool double-click path
checks the current tab against the scene and uses the verified native title
only on a match. A mismatched tab binding still needs live investigation.
The fixture simulates the add button, title and sequence. It checks Escape,
the first right-edge drop, unchanged scene, title correction and rejection of
a wrong owner. See opengate-timeline-stack-acceptance.md for live checks.

MarkerBoxScale now uses a 120 by 26 preview or the authored size. The old
proportional font and control resizing path was removed. MarkerBoxSession
staggers compact previews. Explicit expansion and resizing hold through zoom
for the session. RulerMarkerPersistence matches an inverse deletion with a
changed native swatch only on restored custom paints. The tests passed for
marker boxes, repeated gradient Undo and Redo, live marker fixtures, marker
paint, timeline stack, tab scrolling and timeline follow-up. Shared code was
tested on macOS. Windows remains unchecked.

The clean 57-test hidden receipt is in
build/macos/verification/be21d9caa2-hidden-20261229T044358Z/receipt.json.
Paired Edit first-open and restart passed separately. Native entry items
1–3 and 5 use first-open, workspace Save/Update, Original UI and footer
visibility across restart. Items 4 and 6–10 use the native entry flow,
title drag, vacancy reclaim, bands, flat Panels, navigation, maximize,
timeline overflow and docking fixtures. Items 11–12 use page restoration
and the restart child process. Native entry logged QPainter warnings.
Live pointer input, viewer routing, GPU playback, workspace return,
remapped keys, marker history and Relay/Deliver remain open.

## December 28 local installation of 864a0e6a

The macOS 0.0.3 tester preview 864a0e6-pkgcb40ba5 passed package verification
and checksum validation. Resolve was closed for the upgrade. Installer
verified the payload. The installed bundle matched the candidate byte for
byte. Strict signature checks passed on the app, loader and widget for all
architectures. All 32 Unbound JSON files matched their preinstall hashes.
Transaction B5F0530C-97BA-4042-89EC-58692A1974B1 retained all 68 inventory
entries. The backup widget hash matched 2a3b9d85.

Resolve process 68218 logged build 864a0e6a at helper startup, controls
ready, workspace menu attachment, command bridge and footer visibility
completion. Panel menu discovery logged unmatched menus including
PlayerOptionsMenu alongside panel menu readiness.

The numbered native entry evidence below applies to this exact bundle.
The live launch reached the workspace and footer entry points for items
1, 5, 6 and 9. The assembled interaction sequence, restart with unsaved
changes, Native return, actual pointer input, GPU painting, tab transfers,
viewer routing and Relay/Deliver still need live acceptance. The intermittent
viewport pointer comparisons remain open. No production files changed.

## December 28 timeline stack candidate 864a0e6a

Built on integration/dec28-source-transfer with standard startup and input
customization enabled. The universal bundle is in
build/macos/candidates/864a0e6a/Unbound.dvcp.bundle. The bootstrap passed.
Both binaries passed strict signature checks for arm64 and x86_64.
Widget SHA-256 82b2dfa666ba362af1edf99589208650760f4ce39ba027a2a0a7c58f75dcbdc8.
Installed build 2a3b9d85 retained. No live launch, install, push, merge
or publication. The previous compatibility review below describes the
older candidate.

NativeTimelineTabAccess now owns native reads and actions. The transfer
coordinator uses the native add-tab and menu selection paths. It verifies
the destination sequence and original tab before closing the original.
The tab drag handler distinguishes in-strip reorder, edge split, center
merge, floating and Source drops. TimelinePaneFloats uses NativePanelPosition
for the original slot. Window close returns the same view. The project
stack record retains floating geometry and the shared splitter axis.
TimelineAttachedPresentation stops header visibility changes at the pane.
NativeTimelineStacks wires these paths. The single-axis constraint remains.

The 21.1.1 and 21.2.2 ARM64 tab menu vectors are at 0x11df829a0 and
0x11e0a3fb0. The source action uses the verified media handle from the tab
sequence and the native Load Timeline to Source Viewer entry at 0x1058cb554
or 0x10590dce8. The native UiTiNeedleItem painter checks visibility and
selects active, read-only and Source artwork. The scene's current frame is
at +0x388 and its sequence at +0x168. NativeEditTiming reads the displayed
frame separately from the active edit cursor. NativeEditClipTiming owns the
clip span read, keeping the ARM64 history dependency out of the shared
trackpad context. NativeTimelinePlayheads invalidates only visible needles
on role changes. TimelinePlayhead replaces geometry guessing when the native
needle is present. Resolve owns the playhead artwork and transport.

NativeMarkerPanes now owns ruler selection per sequence. The shared selection
model projects its own membership. The command, drag and transfer paths
resolve the active owner instead of sharing a global set of frames. The
trackpad context rejects ambiguous stacked targets. Native ruler edit and
history bindings still require the 21.1.1 image. Tests cover overlapping
frame numbers, Forward, Backward, Deselect, an unavailable target and
retained selections. The three-pane Qt fixture exercises role changes, pan,
offscreen drawing, edge moves, center transfer, duplicate rejection, Source
drop, detach, restore and close. The fixture simulates Resolve's tab and
viewer callbacks and artwork. No native GPU or live viewer result is implied.

The clean 57-test hidden receipt is in
build/macos/verification/864a0e6a32-hidden-20261229T035200Z/receipt.json.
Paired Edit first-open and native entry also passed separately. Contract
items 1–3 and 5 use the workspace menu, first-open, Save/Update checks,
Original UI and footer visibility through restart. Items 4 and 6–10 use
the native-entry flow, title gestures, vacated contents, flat Panels,
pinned bands, maximize, navigation, toolbar overflow and timeline fixtures.
Items 11–12 use page restoration and the restart child process. The hidden
native entry run emitted QPainter warnings. Live gestures, actual GPU
playback, viewer ownership, ordinary launch hotkeys, command submenu,
Relay/Deliver and Windows remain unverified.

Focused stack, marker, trackpad and timeline follow-up checks passed.
The viewport fixture had intermittent cursor-coordinate failures. The
first parallel run failed, followed by five isolated runs with 5, 1, 0,
0 and 1 failures respectively. This is a recurring issue with a physical
pointer comparison. Its cause remains unresolved. No pointer mapping
code changed. The synthetic 9,600-clip benchmark captured all 20 drag
frames. At 100 percent scale p95 was 3.131 ms for the moving playhead
loop, 18.520 ms for drag repaint and 10.081 ms for managed divider motion.
Release took 30.603 ms. The benchmark includes forced capture and excludes
media decoding. The diff review found one selection owner per pane, one
slot lease per detached view and a read-only native timing adapter.

## December 28 Fairlight and stacked timeline compatibility review

Four rotated logs from 0d64fbc contained 23,442 records, eight successful
lane writes, three Fairlight visits and no Fairlight draw events. The
manifest identifies the build host only. The runtime version and visible
audio row colors remain unknown. That revision mapped 21.2.2 lane drawing
with clip drawing disabled. The candidate adds clip drawing, refresh on
Fairlight entry and runtime profile diagnostics.

The local Studio 21.2.2 build 9 ARM64 pair matched the candidate hashes.
Fairlight calls DrawRoundedRectsImp at 0xc91f34, 0xc95888 and 0xc94d40.
The three return addresses match lane, selection and clip bindings. The
view update, clip entry and selection slots matched. Hidden Fairlight
header, lane menu, marker pane and marker live fixtures passed. These
checks leave live GPU output and the tester's runtime unresolved.

Resolve 21.2.2 calls setMovable, setTabData and moveTab at 0x103100e60,
0x1031010a0 and 0x103107bdc. SourceTimelineActive, SourceTimelinePlayer
and SourceTimelinePlayheads are separate from the add and close actions.
The scene frame write at 0x1049db2b8 still uses +0x388. NativeEditTiming
requires the baseline image and active handle. Shared tab transfer also
requires the baseline image. The existing splitter has a single axis.
Actual viewer assignment and independent per-pane transport remain open.
Review only. No production changes or installation.

## December 28 follow-up verification of 5e6f716b

The documentation-only revision 83e29af1 ran all 57 hidden Mac tests with
unchanged production source. The clean receipt is in
build/macos/verification/83e29af18c-hidden-20261229T021444Z/receipt.json.
The native entry test emitted QPainter warnings. Separate marker, dense
paint, timeline stack and content viewport tests ran. The first viewport
run failed three OS cursor position comparisons. Both subsequent runs
passed. The cause of the initial differences is undetermined.

An additional 32-marker fixture zoomed from 330 to 16 pixels and back.
All 32 compact boxes were visible at the widest view, and the full editor
and 480-character notes returned on zooming in. No overlaps appeared in
that spacing. A separate Qt fixture verified a single toolbar, lateral
placement, both tab headers hiding and returning via Display Stacked
Timelines, and one release after a native reorder and edge drag. A shared
strip drop was observed at the callback, without a real Resolve transfer.

The same ARM64 image calls QTabBar::setMovable(true) at 0x1030dbec4,
addTab at 0x1030dc094, setTabData at 0x1030dc104 and moveTab at
0x1030e2c40. The native metadata links tabMoved to OnTabMoved and
separate buttons to OnAddSequenceView and OnCloseSequenceView. The
Load Timeline to Source Viewer command exists separately. OpenGate's
edge drop does not invoke it. The single splitter has one orientation.
Real shared-tab transfer, Source-only resolution and live menu state
are unverified. There is no drop onto Source Monitor or merge on center.

The 80-track, 9600-clip, 100% scale synthetic fixture measured managed
divider motion at 26.857 ms p95 during the matrix. Three runs afterward
measured 11.254, 10.227 and 11.742 ms p95, with 31.442, 29.294 and
28.960 ms releases. Native motion measured 31.074 to 33.344 ms p95.
All runs reached the expected geometry. The full resize path measured
32.741 to 36.909 ms p95 after the matrix. These include forced captures.
There is no Premiere comparison or live GPU timing. No new production
changes or deployment. The entry contract mapping and live gaps below apply.

## December 28 mixed drag, marker sizing and startup candidate 5e6f716b

Built locally on integration/dec28-source-transfer with ordinary startup and
input customization enabled. The universal bundle is in
build/macos/candidates/5e6f716b/Unbound.dvcp.bundle. Both architectures passed
strict signature checks and the helper passed the bootstrap test. Widget SHA-256
9d02ec2ba13dccdc293dcaffec05c9a464adfdcf55df74bfc235ed1ef31024cd.
Installed 2a3b9d85 remains active. No installer, push, merge or publication.

The 8:35 recording shows an old green band at 1:50–1:54. PID 55024 logged
49 clips, 12 ruler markers and a committed 1360-frame move. The ARM64 image
with SHA-256 801848888e276e40cefcc89011155702ddf67bb6ecfccff4de60ff505685e2a9
has the marker painter at 0x10477c648 and native UiPixmap paint calls at
0x10477c7d0 and 0x10477c99c. The UiTiItem path calls QGraphicsItem::setVisible
with false at 0x10475d1f0. The provider search timed out. The address evidence
comes from the matching image's vtables, local disassembly and import stubs.
The live capture does not establish the entire clip drag call chain.

NativeRulerDragPaint replaces the offset-only preview in NativeRulerMarkerDrag.
It temporarily suppresses selected native ruler artwork and projects the
moving glyph, label, lines and tint. It restores opacity on exit. The mixed
paint fixture compared original and moving pixels, Option preview, unchanged
paint and item destruction. Option release remains native. A duplicated
marker document entry on Option release has not been verified.

NativeMarkerBoxes supplies span widths to MarkerBoxSession and MarkerBoxScale.
The 84-pixel floor was removed. Tests covered 92- and 16-pixel views,
expansion, manual resizing and persisted dimensions. The toolbar viewport
now checks native zoom child coordinates after layout changes. The test
displaced a native slider and verified realignment and retained value.
The actual cause of the stray slider in the screenshot remains unconfirmed.

Contract 1–3 and 5 used paired first-open, workspace save protection, Native
return, the gold key and both footer choices. LastWorkspacePage uses that
entry instead of clicking Original Edit for managed startup. The test wrote
Edit and restarted on Cut with both buttons hidden. Surface navigation
checked deferred Cut updates and their restoration, including cancellation.
Items 4 and 6–10 used native entry, paired first-open and toolbar overflow for
temporary maximize, direct title drags, panel recall, bands, flat Panels and
native ownership. Items 11–12 used page switching, working layout restoration
and a fresh process. The native-entry fixture issued inactive painter warnings.
Marker live, paint, box and ripple checks passed. The full matrix and Windows
remain untested for this revision. Live first paint, GPU rendering, pointer
gestures, hotkeys, the command submenu, Relay and Deliver remain open.

## December 28 corrected local installation 2a3b9d85

The first package used OPENGATE_DEVELOPMENT_ENTRY=1. Resolve PID 53851
loaded the widget probe but the development guard prevented ControlService
from starting. The first install transaction
5ECB5ACF-66B6-4437-BEA8-50D60DE62403 preserved the working 56a61960 copy.

Rebuilt the same production source at 2a3b9d85 with ordinary startup enabled.
The corrected universal bundle is in build/macos/candidates/2a3b9d85-normal.
The package under build/macos/candidates/0.0.3-prototype-2a3b9d8-pkga078376
has SHA-256 `517cf44d570cc4b1938dd4c3f44f566049bce28f00821311c8e9c6fa75b65a39`.
The installed widget SHA-256 is
`54df5c71a9b9c0f18e1975d04b9dd34e113eb4464e03299d2b772b4d6d079a4c`.
The bootstrap checks and strict app, loader and widget signatures passed.
Transaction 32F05B61-6C87-46E8-84F1-FDA1FB74A438 verified all 86 installed
files, all 86 checkpoint files and 31 unchanged settings files before launch.
The immediate checkpoint contains the development build. The earlier
transaction retains 56a61960.

Resolve Studio 21.1.1 PID 54803 reported helper.start and controls.ready
for 2a3b9d85 on ordinary launch. The OpenGate UI menu, native keyboard
menu, command discovery and workflow bridge reported attachment. The 57
hidden checks below apply to the matching production source. Actual shortcut
execution, submenu use, wheel placement and the full live workflow remain
open. No merge, push or publication occurred.

## December 28 marker placement and workspace candidate 2a3b9d85

The installed 56a61960 session logged a Cream fallback for Pastel Gradient
at 23:00:35 UTC, then marker-color.target-unavailable. The native marker
dialog saved the gradient at frame 112567 on the second attempt.
NativeEditMarkerPlacement captures the original marker set, view, sequence
and playhead. The wheel and menu now share one post-command paint path,
with bounded retries for delayed native items. The previous single-turn
playhead hit test for new markers is removed. The marker live, paint, box,
preview, pane and ripple fixtures passed. Actual wheel placement remains
unverified in Resolve.

NativeRootLayout now resolves the original slot in the verified parked
layout and restores the visibility of panels docked after the initial
snapshot. TimelineControl creates a placement button only for managed
placement. The retained-close fixture now checks that Original Edit blocks
detachment, then uses the OpenGate key, Panels recall, explicit Dock and
saved workspace restoration. The native splitter fixture compares a stock
Qt reference at the same width, including the late panel and recall. The
divider fixture fixes the window position before the first pointer sample.
The paced and burst checks passed 24 repeated runs.

The universal bundle at build/macos/candidates/2a3b9d85/Unbound.dvcp.bundle
passed strict signature checks for both architectures and bootstrap tests.
The clean test-only revision fe5f3c4c passed all 57 hidden macOS suites
with unchanged production source. Receipt
build/macos/verification/fe5f3c4ce9-hidden-20261228T234527Z/receipt.json.
The payload inventory and archived files were verified. The unsigned,
unnotarized tester installer under build/macos/candidates/0.0.3-prototype-2a3b9d8-pkgfe5f3c4
has SHA-256 `b0fce2949b3f0bcbe2d61cbb291306b97c32bcff754ef9c9623da46f0c433be8`.
Installed 56a61960 remains in place. No merge, push or publication.

Contract 1–3 and 5 use first-open, workspace menu protection, native return,
the footer key, independent visibility and restart with both symbols hidden.
Items 4 and 6–10 use native-entry, paired first-open, Timeline, Keyframes and
retained-close for temporary maximize, toolbar overflow, flat Panels, direct
placement, band combinations, group ownership and explicit Dock. Items 11–12
use page return and unsaved working-state restoration across processes.
Paired first-open, retained-close and native-entry also passed separately.
The hidden native-entry run still emits inactive QPainter warnings. Live
physical input, ordinary launch shortcuts, the command submenu, actual GPU
paint, Source-only tab transfer, native customData writes, Relay/Deliver
and Windows remain open. Displayed tests require a closed Resolve session.

## December 28 marker and gesture tester preview 95218a26

Built locally on integration/dec28-source-transfer. The universal bundle is
in build/macos/candidates/95218a26/Unbound.dvcp.bundle. Both slices passed
strict signature checks. The bootstrap handshake and lifecycle passed.
The unsigned, unnotarized tester package is in
build/macos/candidates/0.0.3-prototype-95218a2-pkg95218a2.
Its verified SHA-256 is
`67d598e421f14bbf80e975abe426f4f0b363fba047e329a26b5c51d4b535aa2f`.
The installer includes the launcher, plug-in, workflow commands and support
export. The first-install preset now matches the compiled viewer and timeline
rows. The fresh and existing profile tests passed. The installed revision
remains 56a61960. No merge, push or publication occurred.

MarkerBoxFields now shares field choices across panes. MarkerBoxFieldMenu
owns the checkable menu. MarkerBoxValue replaces default line-edit scrolling
with width-aware elision. The compact preview honors hidden fields and uses
one slash between name and note. MarkerHover handles reused native tooltips.
NativeEditMarkerProjection uses ruler geometry first and samples at most one
visible clip for missing scale. The paint and placement masks exclude scrollbars.
RulerMarkerChanges and MarkerPaintStore preserve the custom paint on confirmed
movement and same-frame duration changes with native swatch drift. The marker
box, pane, preview, live-data, ripple and paint fixtures passed. The cursor
fixture measured 1.718, 2.514 and 4.001 ms p95 with 24 solid, dashed and
dotted gradients. These timings cover synthetic cursor movement.

LastWorkspacePage owns the last visited page independently of Show Page
visibility. GestureSpeedKeyEditor uses the shortcut cell and preset draft
instead of a permanent editor. The keyboard artwork and Active Key area
indicate the contextual binding. Input assignment, keyboard gesture context,
keyboard layer, trackpad monitor, workflow menu and page navigation passed.
TimelineTabDrag follows reordering and checks whether NativeTimelineTabs can
open the requested sequence before showing a target. The shared-tab fixture
passed 15 consecutive runs after recalculating the drop edge for each drag.

The hidden receipt in build/macos/verification/95218a266c-hidden-20261228T220212Z
records 54 of 57 passing. Keyframes and standard native-entry passed on
separate reruns. The original runs recorded offscreen window positions and
maximize bounds failures. Retained-window-close failed again at the attempt
to float Inspector after native return, also reproduced on the earlier
5726b981 source. All three failures remain in the tester manifest.

Contract 1–3 and 5 use paired first-open, the workspace menu, footer choices,
native return and the restart child. Items 4 and 6–10 use the native-entry
drag, Panels, band, maximize, group and restoration checks. The paired build
also failed Original Edit viewer controls and three native splitter checks.
Items 11–12 use page departure, unsaved Edit restoration and restart.
Live startup, physical input, ordinary-launch shortcuts, the command submenu,
native GPU rendering, Source-only tabs, marker edits and undo in Resolve,
Relay/Deliver and Windows remain unverified. Marker paint still uses OpenGate
storage. The native customData write path remains unresolved.

## December 28 local installation 56a61960

The local installer SHA-256 was
`7bdad35c3bd8a4b7330f17c016c075e40da8a23a9a3450d6ccc14773afd8f6ee`.
All 86 files matched the manifest in the package and on disk. The app,
loader and widget passed strict signature verification. Transaction
1FB545B0-CE8A-4B30-9661-BAFAF8D2F762 preserved all 86 files from
f06f8aab. All 29 settings JSON files matched before and after installation.

Resolve Studio 21.1.1 PID 37222 loaded 56a61960 and reported controls ready,
the workflow bridge, native keyboard menu attachment, workspace menu
attachment and command discovery. The paired first-open and standard
native-entry fixture mapping below remains applicable. Actual shortcut
execution, command submenu use, direct marker resize and the complete live
workspace sequence remain open. The installation was local.

## December 28 direct marker resize candidate 56a61960

The signed universal macOS bundle is retained at
build/macos/candidates/56a61960/Unbound.dvcp.bundle. Both binaries passed
strict verification and the bootstrap lifecycle test passed. Widget SHA-256
`5288fbf446c3e34b4352f3b7e0e1469985c1e8e6b93dbaf8d5f1c5a335682e06`.
The installed revision at build time was f06f8aab.

MarkerBox now uses its existing first-interaction handler before the grip
measures the starting size. MarkerFrameAxis bounds the pin frame to the
layout store's supported range. The optimized marker preview fixture sent
the first press through the timeline surface to the grip, verified the same
box stayed open, checked that the drag never reached the timeline and
restored the exact dimensions after a session reload near frame zero.

The macOS marker box, pane, ripple and live fixtures passed. The paired
first-open and standard native-entry fixtures passed with the existing
QPainter warnings in the standard run. The contract mapping and live
verification gaps below still apply, including physical hover and resize.

## December 28 keyboard and timeline candidate 1a825c8f

The clean integration/dec28-source-transfer build is retained at
build/macos/candidates/1a825c8f/Unbound.dvcp.bundle. Both arm64 and x86_64
slices passed strict signature verification. Bootstrap handshake and lifecycle
passed. Widget SHA-256
`ac607eaf05beb8578bd034e7d1090fb20c6f41a6ef9bd95b278b5b4036ad20e2`.
The installed revision is f06f8aab. Installation and publication are pending.

The 3 PM recording showed the speed control above the results, loss of the
search on layer changes and workflow commands under Workspace. The shared
OpenGateCommandLabels classifier now feeds native and device command views.
OpenGate Commands holds Clip Color Selector, Cycle Gesture Speed, Fixed
Playhead and Stabilize Clip. OpenGate Panels holds visibility, maximize,
restore and panel scale. Speed Editor holds the original device operations.
NativeKeyboardCommandCategories retains the original native records.
GestureSpeedKeyEditor replaces the header field with a Keystroke cell
backed by the active keyboard preset draft. KeyboardLayerAttachment transfers
the search between layers. InputCustomizationTabBar fits the selection
outline to the available height when the text fits.

NativeMarkerBoxEdit now targets the verified ruler scene item, including
offscreen items. The old viewport click path was removed. NativeMarkerPaint
commits the draft on finish and checks the result against the native marker.
NativeEditMenuTrigger recognizes qualified Qt shortcuts and Cocoa activation
events for NativeRulerMarkerTransfer. NativeTimelineTabs reads the verified
Resolve 21.1.1 ARM64 timeline list and uses the existing add-view button
and tab menu signal. TimelineTabDrag now supports shared strips and defers
the transfer until release. TimelineStackLayout owns the saved project
membership and geometry. The original tab closes only after a verified match.

The macOS input assignment, keyboard gesture, marker live, pane, ripple and
timeline stack fixtures passed. The standard customization fixture reproduced
the earlier clipped bottom edge and passed after the size fix. The separate
preview flag run exposed two additional failures in the two-tab expectation
and overflow check. The three-tab preview still needs a compatible hosting
fixture. The shared-tab fixture checks release routing and stale targets.
The native sequence menu, Source-only sequences outside the timeline list,
clipboard transactions, asynchronous dialogs, Index updates and live undo
remain unverified. Windows and physical input require separate checks.

Contract 1–3 and 5 were exercised through paired first-open, workspace
selection, the footer buttons and Show Page restart. Contract 4 and 6–10
used the standard native-entry test with Panels, header drag, band visibility,
maximize, grouping and native return. Both fixtures reported zero failures
with inactive QPainter warnings in the standard run. Contract 11–12 have
Edit restart evidence. The complete live sequence, other pages, first-frame
flicker, GPU rendering, Relay and Deliver still require live verification.

## December 28 local candidate cd4b5fd2

Built on integration/dec28-marker-continuity. Retained the signed bundle in
build/macos/candidates/cd4b5fd2. Both binaries contain arm64 and x86_64.
The bootstrap handshake, lifecycle and strict signatures passed. Widget SHA-256
`a93b5e13cb372e6ab0d99b34dda3a51eaa41f894d3c778d69fc1e5e7e58e1935`.
The installed build remains f06f8aab. No install, push, main merge or publication.

The 1:30:35 recording showed a green fallback during a rainbow ripple, a
wide compact box, a second dialog during typing, a missed marker paste
and a Timeline override after clearing Application. The native 21.1.1
ARM64 artifact exposes UiTiTimelineTabBar, OnAddSequenceView,
OnCloseSequenceView, OnAddNewTimelineTab, the eight workspaceShowPage
action IDs, editCopy, editPaste, editBackspace and editDelete. The REA
search timed out. The local string inspection supplied those identifiers.
The string evidence does not establish live command delivery.

MarkerPresentation resolves preview colors against the original frame.
RulerMarkerPersistence commits the matched result. MarkerBoxScale keeps
authored dimensions separate from proportional display size and a one-line
label. MarkerBoxSession routes drafts to the owning pane. NativeMarkerBoxEdit
uses the native Done handler offscreen at commit. The edit-start popup path
was removed. RulerMarkerClipboard copies values and offsets. The macOS
transfer adapter handles native QAction shortcuts with a verified sequence,
visible marker targets and a native compound. Native menu activation, offscreen
deletion, unavailable native controls and asynchronous dialog delivery remain
gaps. The fixture tested supplied before/after maps, not native insertions.

TrackpadGestureBindings clears panel overrides for the active page, movement
and modifier layer. The assignment editor also exposes a panel-only action.
PageNavigationChoices replaces the OpenGate-only preference writer and
restores the native page actions and buttons. NativeTimelineStacks uses the
existing add-view button and splitter. Timeline Layout offers Stacked and
Side by Side. Existing single-tab panes can be repositioned. Shared-strip
tear-off, opening a missing Source view and reconstructing closed native
membership are still unresolved.

The macOS marker box, live, preview, pane, ripple, paint, timeline stack,
input assignment, keyboard gesture, workflow menu and paired first-open
fixtures passed. The standard native-entry fixture reported zero failures with
inactive QPainter warnings. An earlier run with paired startup flags failed
five Original Edit checks. The paint fixture measured 1.969, 2.572 and 4.021 ms
p95 for 24 solid, dashed and dotted gradients during cursor movement. These
are fixture measurements, not live timeline drag or resize timings.

Entry contract 1–3 and 5 use first-open, workspace selection, the paired
footer actions and restart with both native Edit and OpenGate hidden.
Items 4 and 6–10 use the native-entry Panels inventory, header drag,
band visibility, expansion, group and native return checks. Items 11–12 use
the Edit restart and retained unsaved layout checks. Other pages, actual
physical input, startup flicker, ordinary-launch shortcuts and command
submenu, GPU rendering, Relay/Deliver and the complete live sequence remain
unverified. Windows was not exercised. Live marker continuity, native
clipboard and undo, Index updates, Source docking and launch persistence
remain open.

## December 28 local installation f06f8aab

Jordan completed installation of the verified local package. Installer SHA-256
`5fd3835f1962e1efbff86d0a8007b94fabce441eb9b91c273a9bd5da7c1716fe`.
All 86 archive and installed files matched the manifest. The app, loader
and widget passed strict signatures. Transaction
84A43F37-7911-4C36-9F43-D802B734FF8E preserved all 86 previous files of
755c7312. All 29 sampled JSON settings matched immediately after installation.
After Resolve reopened, Workspace.json and MarkerBoxLayouts.json differed
from the preflight hashes. The other 27 still matched.

Resolve Studio 21.1.1 PID 29691 loaded f06f8aab and reported controls ready,
native keyboard attachment, workspace menu attachment, command discovery and
the workflow bridge. The preset loaded 66 commands and the Speed Editor
profile reported three mapped buttons. The ordinary-launch shortcuts, command
submenu actions and section 14 interactions require live checks. No push,
merge to main or publication.

## December 28 marker panes candidate f06f8aab

Built locally on integration/dec28-marker-panes. Both binaries contain arm64
and x86_64. Bootstrap and strict signature checks on the retained bundle
build/macos/candidates/f06f8aab passed. Widget SHA-256
`60cdb68cf2fbed5beb95beacb562c759ec327fe2c26c4aca236bc1e79cd97a29`.
Installed 755c7312, rollback a4b954b9. No installation, push, merge to main or
publication. Retained the separate header-speed build 722ded4e.

MarkerHover now follows the existing anchor while its preview is open. A
removed marker still dismisses the preview. MarkerBoxSession keeps the last
measured pin offset when only its owner point is visible. The visible duration
already excludes the handle margins. MarkerProjection reserves two units at
each end, and MarkerText uses the remaining width for the first field and
divider. A 120-unit range has 116 units before text padding. The installed
revision has the original hover and missing-scale rules.

NativeMarkerPanes replaces the single active-layer switch with one presentation,
box session and metadata history per identified sequence. NativeEditTiming
exposes the verified sequence. NativeEditMarkerProjection and NativeEditMarkerText
read the relevant document. NativeMarkerPaint coordinates the active edit.
NativeRulerMarkerDrag delivers the move result through the owning pane callback.
View discovery runs on attachment and ownership changes. The other visible
panes use their own paint events, with coalesced damage and no polling. The
clock pin stays inside the pane. The blue floating pin retains its window
behavior. An unknown sequence in a multi-view layout cannot safely be assigned
to a pane. Multiple views of the same sequence share one presentation.

Mac fixtures passed for independent same-frame pin placement, hiding on pan,
return, closing one box, point redraw, narrow and clipped labels, live marker
fields, paint, ripple metadata and timeline placement. The pane fixture uses
supplied identities. Actual native discovery, passive-pane editing, same-sequence
duplicates, live rendering, project restart and input latency are open.
The native-entry fixture returned zero failures with inactive QPainter
warnings. The workflow menu observer and keyboard gesture context passed.
Entry actions 1–5 and 11–12 use the paired startup, native return and restart
evidence below. Entries 6–10 use assembled native entry, viewport and pane
fixtures for the bands, Panels, title drag, maximize, layout and controls.
Ordinary-launch shortcuts, command submenu, key-hidden restart, physical input,
GPU playback, Relay/Deliver, Windows and the complete live flow remain open.

The mixed edit gap remains. A drag can submit one native compound. Copy and
Paste lack ruler transfer. A native change after Delete or Ripple Delete can
be reconciled with existing metadata. The test supplies before and after maps,
so it cannot establish a single native Undo entry for a joint deletion.

## December 28 track-header candidate 722ded4e

Built and signed on integration/dec28-timeline-snap. Both binaries passed
strict signature and bootstrap checks. The arm64 and x86_64 bundle is retained
in build/macos/candidates/722ded4e. Widget SHA-256
`e7bd4f6521e051455f69adbad58b1c9ca765d05ab3d04d867662dc08a813ced3`.
Installed 755c7312, rollback a4b954b9. No installation, push, main merge or
publication. Retained 24bdbba7 and standalone marker candidate 33dc51e0.

The track-header divider now applies the last pointer coordinate and finishes
once on release or loss of grab. TimelineContentViewport remaps the retained
frame during the drag and commits native geometry at the end. A long expansion
can still trigger an earlier native resize. TimelineContentScale updates the
other views without configuring the originating pane twice. The viewport test
covered final position, one save, loss of grab, input, native return and stacked
views. Six cursor checks failed initially. The isolated rerun passed. Native-entry
returned zero failures with inactive QPainter warnings. Native preview, both
trackpad drag directions and marker ripple fixtures passed.

The identical 40-move header fixture at 100% measured 34.436 ms p95 and 40
native resizes on 24bdbba7. On 722ded4e it measured 9.932 ms p95 and zero
native resizes during movement. One release including final grab took 28.933 ms.
The managed panel divider measured 11.782 ms p95 during movement and 29.216 ms
on release. The paint-only drag kept 20/20 samples current at five scales.
At 300% drag p95 reached 53.568 ms and resize peaked at 176.586 ms. General
resize and drag still exceed the 16.7 ms target. The 100% diagnostic observed
two captures of 740 clips per resize. Deferring presentation and ignoring empty
Qt scene notifications failed to improve those timings and were reverted.

Entry contract 1–5 and 11–12 use the paired startup, return and restart
evidence below. The assembled entry and viewport fixtures rechecked items
6–10, including band changes, direct dragging, visibility, sizing, header
input and native return. The ordinary-launch shortcuts, command submenu,
key-hidden restart, physical input, live GPU drawing, Relay/Deliver and full
live sequence remain open. Shared code was tested on macOS only.

All-track selection stores ruler frames independently of the native clip
selection. Mixed moves use a native compound. Copy and Paste have no mixed
selection transfer. Delete and Ripple Delete currently reconcile native marker
changes after the edit. The fixture covered metadata restoration for supplied
ripple, delete, Undo and Redo snapshots. A joint clipboard and a single native
history entry for mixed deletion remain open.

## December 28 timeline layout and zoom candidate 24bdbba7

Built and signed on integration/dec28-timeline-stack-foundation. Both binaries
contain arm64 and x86_64. Strict signature validation and the native bootstrap
passed. The copy in build/macos/candidates/24bdbba7 passed both signature checks.
Widget SHA-256
`09d79acdb29071269a5a00a73030237789472ea360d03cfaf6ebe0422e39752f`.
Standalone marker build 33dc51e0 retained. Installed 755c7312, rollback
a4b954b9. No installation, push, merge to main or publication.

The ARM64 input preview attaches to the shared native splitter in Original
Edit and OpenGate. A single-tab pane can move beside or above an existing
pane. The native tab bar handles clicks and in-strip reordering. A drag
preview lives inside the destination, with a single layout change on release.
TimelineStackLayout owns project-scoped order, direction and divider sizes.
It restores only surviving native views with verified sequence IDs. The
fixture covered four edges, 1,000 moves without an early write or resize,
cancellation, stale release, a button hit, reordering, delayed view arrival,
project isolation, pane closure and two headers. Native creation of a second
pane, moving one tab out of a shared strip, merging tabs and separate Source
docking still need a verified native membership operation. The fixture uses
Qt views and supplied identities. Resolve's actual splitter and tab classes,
startup and close notifications still need a live check.

TimelineAttachedPresentation replaced first-holder lookup with per-header
paths bounded by each pane. NativeEditTiming shares the verified scene handle
between playhead and sequence lookup. NativeMarkerPaint replaced first-visible
view selection with an active-sequence lookup and retains one layer. Trackpad
motion checks the pointed or focused view at gesture admission. No new periodic
playback work. Marker paint, live marker data, horizontal and vertical drag
fixtures passed. Test active-pane changes, inactive marker visibility and
physical gesture routing on both Edit pages.

The two flat rectangles in the zoom screenshot both measured RGB 129, 103, 134.
The old saturation and proportional coverage tests rejected the low-saturation
body and a narrow inset. ClipFillRegionMap now owns the shared geometry rule,
ClipStylePaint uses it for presets and ClipFillPaintDevice preserves the
nonempty narrow footprint. The regression failed on the sampled color before
the change. Solid, gradient and grain tests passed across widths down to one
physical pixel, including adjacent colors, waveform ink, zoom return and
overlap rejection. Native preview, skin, menu and dense paint fixtures passed.
Verify Resolve's actual compact draw commands, especially alternate skin and
raster paths. Shared paint and header changes were tested on Mac only.

Synthetic timeline performance kept 20/20 frames current at all five scales.
At 100% the input p95 was 0.023 ms, moving paint p95 0.068 ms and pan p95
16.013 ms. Resize reached 159.801 ms at 147%. These measurements cover a
Qt workload without media decoding or native GPU playback. The viewport suite
initially failed three physical cursor checks and returned zero failures on an
isolated rerun. No live latency conclusion.

Entry contract 1–5 used paired first-open, workspace protection, Native return,
footer visibility and unsaved restart fixtures. Items 6–10 used the assembled
native-entry and paired fixtures for flat Panels, both bands, direct title
drag, vacancy, maximize, viewer and Mixer ownership. The viewport fixture
covered native input and scaled drawing. Items 11–12 used page return,
fresh-process restart and the assembled entry fixture. Native-entry returned
zero failures with inactive QPainter warnings. Keyboard search and saved Cycle
Gesture Speed assignment passed. The workflow menu observer and gesture
context passed. Live ordinary-launch hotkeys, submenu execution, native title
drag, physical input, GPU paint, history, key-hidden restart, Relay/Deliver
and the complete assembled user flow remain open.

## December 28 marker candidate 33dc51e0

Built and signed on integration/dec28-marker-candidate. The standalone
arm64 and x86_64 bundle is retained in build/macos/candidates/33dc51e0.
Both signatures and the bootstrap passed. Widget SHA-256
`1f2d5310a8a767c322a2abc537a76d4d1e65a566eed8337407bc0ffe93dbf72d`.
Installed version 755c7312, rollback a4b954b9. No installation, push, main
merge or publication. The keyboard and gesture changes in the preceding
candidates are included.

An ambiguous match now hides affected ruler paint and boxes while preserving
the original assignments and layouts. The fixture checked that Undo restores
visibility and that a write to the uncertain frame is rejected. A duplicate
whose native identity cannot be resolved can still appear with stock color
until the move can be matched. Marker paint, live data, box, preview and
ripple fixtures passed. No additional playback polling. Native history,
ordinary-launch shortcuts, command submenu, live GPU painting, physical
input and the assembled native entry flow remain open as recorded below.
Only the Mac fixtures exercised these shared changes.

The 11:18:54 recording shows a drag within a timeline tab strip reordering
the tabs. Keep the native reorder path and use a drag outside that strip
for placement. Preserve explicit close decisions on restart. Timeline layout
development follows on a separate branch from this marker candidate.

## December 28 marker identity candidate f8d39f75

Built locally on integration/dec28-marker-identity-candidate. Both binaries
contain arm64 and x86_64. Strict signature and bootstrap checks passed.
Widget SHA-256
`b2f85f80d1a1a620cb20fd86b16e1fdd31f2841f61c41821356db7522c370c83`.
Installed version 755c7312, rollback a4b954b9. No installation, push, merge
to main or publication. This candidate includes d983503d.

The 21.1.1 ARM64 native marker move at 0x1053cacc4 uses the tag copy path
through 0x1053cfe38. The copy at 0x10011e378 includes an independent string
at payload offset 0x98. The native string copy at 0x100158c94 reads the size
at 0x2c. NativeEditMarkerText now uses the payload address instead of the
map entry address and compares a digest of that copied string in memory on
the verified baseline. Its semantics, uniqueness and survival across live
ripple edits are unverified. No native fields are written.

The marker fixture passed with distinct copied strings and different map
entries, swapped positions, a stationary prefix and a shifted suffix,
and the 108-frame ripple example. Ambiguous matches leave the saved metadata
intact. This can leave the box and paint at their old positions until a
later unambiguous state. The live marker, paint and box fixtures passed.
The shared changes were exercised on macOS. Native keyboard assignment,
ordinary-launch hotkeys, command submenu, native entry, GPU paint, physical
input, history and actual timeline response remain live checks as below.

The 11:10:03 recording shows two native timelines at 00:36, a single source
view after switching to OpenGate at 00:39, and a new tab at 00:41. The binary
exposes btnAddNewTimelineView, btnCloseTimelineView, timelineViewsSplitter,
and a separate AddTab control. The existing scaling fixture covers two views.
TimelineAttachedPresentation tracks a single tab holder and native motion
routing can decline a two-view target. The proposed layout options and
cross-timeline dragging are a separate design discussion.

## December 28 live marker candidate d983503d

Built locally on integration/dec28-live-marker-candidate. Both Mac binaries
contain arm64 and x86_64. Strict signature validation and the native bootstrap
passed. Widget SHA-256
`a1822cc2a4652bcd80da4a7d8c7428a22181ca54a93ff36ee552c8b80dd1d5b2`.
Installed version 755c7312, rollback a4b954b9. No installation, push, merge
to main or publication. This candidate includes the changes in 7b188c1f.

The marker box opens the native editor when inline editing starts. The link
synchronizes text changes in both directions while the native draft is open.
The previous finish-time handoff is retained only when the link is unavailable.
The Qt fixture checked name, multiline notes, native edits, continued typing
in the box, one Done click and zero Done clicks on Cancel. Confirm native
popup focus, edit ownership, Undo and Redo in Resolve. Marker box, live marker,
paint and AddressSanitizer preview fixtures passed.

NativeRulerEditHistory submits a reversible metadata action in the verified
held-edit compound on ARM64 Studio 21.1.1 when the ruler actually changes.
The shared operation session uses a single edit capture instead of the former
Move-only capture. The native operation fixture checked one capture and one
completion across twenty updates each for Move and Trim In. The marker ripple
fixture exercised the forward and reverse callbacks, repeated reconciliation,
deleted layout recovery and rejection of stale state. The native callback
itself still requires live verification. UiUndoStack exposes no completion
signal in its Qt metadata. Native mouse and menu edits use the completed
marker map and the ruler frames already collected during projection. No
new playback timer or polling loop. Edits with indistinguishable native tags
remain ambiguous. Native history inspection used the local ARM64 binary
after the analysis service timed out. No live process was instrumented.

Native operation, routing, command runtime and horizontal and vertical drag
fixtures passed. Native-entry returned zero failures with inactive QPainter
warnings. The viewport fixture failed one physical cursor assertion during
the parallel run and nine pointer checks on the next run. The same compiled
fixture then passed in isolation. No pointer routing source changed. The
performance fixture displayed 20 of 20 drag frames at all five scales.
At 100 percent, drag p95 was 14.909 ms and moving playhead loop p95 was
2.995 ms. These timings do not establish live project latency.

The entry contract review below remains applicable. Live ordinary hotkeys,
the command submenu, both Edit workspaces, unsaved layout and band visibility
across restart, native return, viewer and Mixer sizing, GPU playback and
physical input remain open. The shared code was tested on macOS only.

## December 28 candidate 7b188c1f

Built locally on integration/dec28-ripple-candidate. Both Mac binaries
contain arm64 and x86_64. Strict signature checks and the loader bootstrap
passed. Widget SHA-256
`3a181af87efec0662fef98f06b847b5caa1729b8835851f9bc4f23c4afaa5d92`.
Installed version 755c7312, rollback a4b954b9. No installation, push, merge
to main or publication for this candidate.

The regular Keyboard Customization Commands pane presents Cycle Gesture Speed
beside the results when searching for speed, gesture or toggle, and under
OpenGate UI. The field uses the active preset's draft and Save. The fixture
tested All Commands, two presets, revert, reload, and a key used for another
action outside an active gesture. Timeline Jog and Clip Drag now use resolved
actions instead of finger counts. The physical dial and vertical motion retain
their own routing. The held-operation fixture measured one capture and one
completion across twenty movement updates. Horizontal reversal and page follow
passed at 0.12, 1 and 8 pixels per frame. Shift movement passed in both Edit
fixtures. Live ordinary hotkeys, the command submenu, the actual keyboard
editor, held keys and physical devices remain open.

RulerMarkerChanges compares completed native maps. RulerMarkerPersistence
coordinates the paint, line, clock and selection changes. The old ruler-only
frame guess is bypassed with verified maps. The clip marker path remains
separate. Native grouped motion uses one measured displacement and checks
whether Resolve already moved the markers before submitting a marker action.
The ripple fixture covers 2898 to 2790, Undo, Redo, overlaps, resizing,
deletion, frame reuse, missing maps and restored layouts. The deletion inverse
is in memory for up to 64 changes. An ambiguous replacement cannot establish
identity from the map alone. Reconcile on observed edit boundaries. Live
native Undo, Redo, trim and ripple callbacks need verification. The fixture
does not establish behavior for unobserved edit paths or a closed project.

The box session now carries the authored offset with a clock pin. Screen pins
stay in screen coordinates. MarkerBoxScale separates zoom display from saved
size. The named native Done control replaces guessing from button geometry.
The native dialog mirrors name and notes while open. The marker paint layer
updates the previous and current damaged regions. The white selection rectangle
was replaced with a silhouette highlight. The marquee previews live membership
from its initial selection. The fixture checked reversal and unchanged band
pixels. Marker preview passed under AddressSanitizer. The marker paint fixture
measured moving playhead p95 of 1.749, 2.336 and 3.991 ms for 24 solid, dashed
and dotted gradients.

Both timeline presenters now pass the repaint region to the shared renderer.
The viewport suite passed. At 70, 100, 147, 213 and 300 percent the synthetic
drag showed 20 of 20 frames at each scale. Drag p95 was 22.822, 14.734, 12.946,
11.452 and 24.821 ms. At 100 percent the moving playhead loop p95 was 3.080 ms.
These timings describe the fixture. Actual project latency remains open.

Entry contract review. The paired first-open fixture exercises Resolve Layout
and Original Resolve UI, workspace controls, toolbar, page navigation, panel
visibility and retained layout. The native-entry fixture checks menu and band
owners, native return, title and placement paths, maximize and persistence.
It returned zero failures with inactive QPainter warnings. The workflow menu
observer and keyboard context fixtures passed. The assembled live path still
needs title drag, reclaimed space, all band combinations, flat Panels, group
recall, unsaved restore after restart, Native return, backtick, gold key and
independent footer choices. Confirm viewer and Mixer sizing, hotkeys, command
submenu, GPU playback, navigation, page changes and Relay/Deliver in Resolve.
Shared code was exercised on macOS only. Windows and live Intel remain open.

## December 28 local installation 755c7312

The local installer SHA-256 was
`9c5d7b3996f526f75b1c353ea841f0f7bb20d36e629aa6659e2ef11d06389c67`.
All 86 files matched the manifest before and after installation. The app,
loader and widget passed strict signature verification. Transaction
928C6171-19E0-40D4-8EB3-02F8E12A10D8 preserved all 86 files of a4b954b9,
verified against its manifest. All 110 sampled settings matched after restart.

Resolve PID 16917 loaded 755c7312 and reported controls ready, keyboard
and workspace menu attachment, command discovery and the workflow bridge.
The preset loaded 66 commands and the active Speed Editor profile reported
three mapped buttons. Live hotkeys, command submenu use and the interactions
in section 10 of the checklist remain open. No push, main merge or publication.

## December 28 Mac candidate 755c7312

The local universal widget and helper were built on integration/dec28-speed-candidate.
The bootstrap and strict signature checks passed. Widget SHA-256 `c9d4e4f71108f3404caea227eba371a8665b947e824224932481a6fea956db79`.
The installed revision remains a4b954b9 with rollback 613c1b5e. No installation,
push, main merge or publication occurred. The feature commits remain available.

At 8:12:27 AM the eight mixed drags logged six markers and 34 clips. The
five ruler starts recorded a marker move. The three clip starts lacked a
matching move record. RulerDragInput now owns the pointer threshold and
delivery for both origins. It replaces the passive clip path and protects
the transaction against nested events. The Qt fixture checked both origins,
a nested press, one mapped release and clicks without movement. The native
transaction still measures the actual clip positions and applies a common
frame displacement. Live snapped movement, rollback and single-step undo and
redo remain open. The preview translates selected markers and their automatic
boxes. Explicit placements retain their chosen timecode.

The hover fixture checked the same coordinate before and after the 180 ms
delay, the window press preceding the widget, direct header and body grabs,
the clock and 128 ignored child clicks. It passed under AddressSanitizer.
The box, marker data, paint, and timeline viewport fixtures passed. The
viewport suite initially reported five cursor failures during concurrent tests.
The isolated rerun reported zero. The synthetic drag test displayed 20 of 20
frames at each of five scales. Drag p95 ranged from 13.3 to 26.2 ms.
Real project playback and GPU rendering remain open.

The 8:09:20 AM recording showed intermittent four-to-three contact changes.
The drag now allows an 80 ms recovery with four raw contacts and the same
returning hand. Vertical movement uses half travel after the first track
crossing. The vertical fixture passed on Original and scaled Edit. The
horizontal baseline passed at three zooms. Physical track creation, linked
audio, offscreen starts, real contact recovery and drag feel remain open.

GestureSpeed owns the two session choices and fractional movement. The
monitor, keyboard assignment, keyboard context, physics and profile tests
passed. The contextual shortcut uses an independent preset binding under
OpenGate UI. The keyboard fixture checked B during each gesture, after
lift and during inline rename. Native delivery of the physical shortcut,
the native editor layout, the held Roll and Trim operations and physical
Speed Editor behavior remain open.

The paired first-open and assembled entry fixtures passed. The latter emitted
inactive QPainter warnings. The tests cover initial Resolve Layout, footer
buttons and independent Show Page choices through restart, direct title drag,
vacancy reclaim, flat Panels, band combinations, maximize and restore,
workspace protection and Native return with unsaved state. The workflow menu
fixture passed. Ordinary-launch hotkeys, command submenu use, physical input,
page transitions, GPU playback, Relay and Deliver still require live checks.
Windows and Intel runtime behavior are unverified.

## December 28 local installation a4b954b9

The package SHA-256 was
`a5dbe76cf944973f9d4a4038fa2e4f321bfa3ead69681ca403b76c1232e4804b`.
All 86 files matched the manifest before and after installation. The app,
helper bundle and widget library passed signature checks. Transaction
03F4FE83-72F6-453F-9206-D3C70239FDE8 preserved all 86 files of 613c1b5e,
verified against its manifest. All 110 sampled settings files retained
their hashes through installation and restart.

Resolve PID 13851 loaded a4b954b9 and reported controls ready, native
keyboard and workspace menu attachment, command discovery and the workflow
bridge. The preset loaded 66 commands and the active Speed Editor profile
reported three mapped buttons. The paired first-open and native entry
fixtures cover the workspace routes described below. Live hotkeys, the
command submenu, marker grabs, grouped movement and undo, vertical follow,
native rendering and the remaining checklist interactions are open.

## December 28 Mac candidate a4b954b9

The 12:50:02 recording of 613c1b5e showed Z selecting markers behind the
playhead, X changing from three markers to one after zoom, clips moving
without the selected markers and the hover header yielding to the timeline.
Horizontal motion and Shift switching worked. Vertical movement stalled at
the top. The blue pin and return to the timeline worked after menu entry.

Both December 27 Resolve crash reports (10:54:54 and 21:28:18) name the
same widget library and show MarkerBoxInput::deliver inside the application
filter. The 62f8480b logs recorded 3,865 and 7,732 clicks on the box and its
text in the final second of each process. 613c1b5e already guards recursive
delivery. The new candidate moves capture to the surface ahead of native
input and uses the visible event position. The preview fixture reproduced
the missed header with mismatched coordinates. The corrected route passed
header and body drags and 128 ignored child presses under AddressSanitizer.

The native 21.1.1 ARM64 scene stores the current frame at +0x388
(0x1049ab734) and uses the sequence handle at +0x168 for ruler moves
(0x1049a70e0). The Sm2TiItem Start and Duration getters use +0x188 and
+0x198. NativeEditTiming checks the image and owner. This removes the
geometry estimate from ruler selection and post-drop measurement. The
fixture checked fixed frame membership, matched clip offsets, changed
lengths, missing clips and fractional changes. Live verification of
the native reads, actual snapped movement, rollback and undo remains open.

TrackpadVerticalFollow scrolls the active section during a held drag.
The new edge test failed on the prior code and passed in both Edit layouts
with one press and one release. Horizontal swipes and turns passed at
three scales. MarkerBoxEditor now keeps the same four fields during viewing
and editing. The preview, placement, note, marker paint and viewport fixtures
passed. Time and Duration use the native dialog for editing.

The paired first-open and assembled workspace fixtures passed. The latter
reported inactive QPainter warnings. Entry checks covered the footer key,
Show Page, hidden choices after restart, native return, Panels, band controls
and workspace persistence. The keyboard and workflow command menu fixtures
passed. Ordinary launch hotkeys, the command submenu, GPU painting, physical
input, Relay and Deliver still need live checks. Windows is untested.

The signed universal Mac helper passed the bootstrap and signature checks.
Widget SHA-256 `66b96efd2b02181b6b0cf7c6dd8da079cecec7b5861d62ec9261988b3e2c556a`.
Built locally on integration/dec28-candidate. Prior installation 613c1b5e.
The four feature branches retain their commits. No merge to main, push,
installation or publication in this pass.

## December 28 local installation 613c1b5e

The Mac loader passed its bootstrap test. The local package SHA-256 was
`3f3aed4abe25f5cdbf8fa3655e97ec0027b2b12430ff6514be9f29a88e097ba1`.
All 86 files matched the manifest before and after installation. The app,
helper bundle and widget library passed signature verification at both stages.
Transaction CD88E145-4710-4CAA-9265-00CA85971735 preserved all 86 files
of 62f8480b, verified against the previous manifest. All 109 sampled
settings files retained their hashes through installation and restart.

Resolve PID 10692 loaded 613c1b5e and reported controls ready, native keyboard
menu attachment, workspace menu attachment, command discovery and native
workflow wake. The preset loaded 66 commands and the active Speed Editor
profile reported three mapped buttons. Startup left the live checks in the
candidate checklist open, including hotkeys, submenu use, the previous
marker grab crash, note handoff, mixed selection with undo and redo,
horizontal drag feel and the Original Edit flash.

## December 27 interaction review · Mac candidate 613c1b5e

Only direct Edit header selection and batch Lane Color targeting were merged
and pushed to personal/main at 62a40dae. The signed Mac helper on the isolated
main integration branch passed the header and Lane Color fixtures. The Mac
adapter replaced selector buttons with TimelineEditHeaderInput. The shared
viewport exposes the same inverse mapping to routing and hit testing. Windows
retains its selector path. The 11:02 recording demonstrates the operation
in the installed build. The 11:05 recording shows an Original Edit flash.
The candidate's reversing sweep fixture compared the painted body, clip and
playhead pixels at each step. It passed without reproducing the live flash.

The 10:53 crash report for 62f8480b shows repeated MarkerBoxInput forwarding.
MarkerBoxInput now accepts only surface events, and MarkerBox stops parent
propagation. The preview fixture covers an ignored child, padding, dragging
and clock clicks. MarkerBoxSession separates the clock from a floating window.
MarkerBoxLayoutStore saves placements and sizes by sequence, with no marker
content. NativeMarkerBoxes checks the native marker before reopening. The
fixture passed for float, pan, return, timeline isolation and reopening.

The 11:04 note edit stayed in the inline widget while Resolve's field was
empty. MarkerBoxEditor now publishes changes to the box. NativeMarkerBoxEdit
transfers the current text when the native dialog opens, and focus loss or
explicit completion requests one Done action. Tests verified field transfer
and a single Done click. Per-keystroke native document writes and live undo
are unverified. The document commit happens at completion.

The 11:17 recording shows native ruler-only group drags. The inspected
21.1.1 ARM64 ruler path calls the native marker move at 0x1053cacc4. Native
marquee release now updates ruler membership across the tracks and a selected
marker can initiate the selected clip drag. Unmeasurable movements no longer
commit the compound. Tests covered point and duration hits, manual extension
and clip marker exclusion. The live mixed move, exact playhead boundary and
single-step undo/redo still need verification in both layouts.

The 1b563f57 and 62f8480b sample streams matched. The latter routed the
legacy Shift pair through a simulated pointer even with Shift up. The Mac
router now retains native horizontal movement and its Page jump setting.
The runtime changes operation at the modifier boundary. The horizontal
fixture matches all 81 samples for each swipe and turn at 0.125, 1 and
8 pixels per frame, using simulated clip positions for the follow check.
The four-finger fixtures passed. Live gesture feel and track creation are open.

The clean universal helper passed signature verification. SHA-256
`d0815fdb0228c67e9950157612e52b5149aa5a57bc2b747f99efa143ecc3a1c3`.
The prior installation was 62f8480b. The candidate was integrated locally.
The numbered native entry contract was reviewed. The paired and assembled
fixtures passed for first open, workspace save and update protection,
native return and temporary maximize, paired visibility, hidden-key entry,
title drag, vacancy reclaim, flat Panels, band combinations, page return
and restart. Native GPU paint, ordinary hotkey dispatch, command submenu
use, live workspace navigation, hardware, Relay/Deliver and Windows remain open.

## December 27 local installation 62f8480b

The native bootstrap passed. The local package SHA-256 was
`03c408e1d5d364c73987ec92dbad772b1c7da296c0f9d2a59787d1fc429af9dd`.
Resolve was closed for the upgrade. All 86 expanded and installed files
matched their inventory. The app, loader bundle and widget helper passed
signature verification. Transaction `C4D31A07-5B22-41E4-8794-2DB0DA7BEF7A`
preserved all 86 files of 1b563f57. All 109 tracked settings files matched
before installation, after installation and after startup.

Resolve PID 5764 loaded 62f8480b. Startup recorded controls ready, workspace
menu attachment, native keyboard menu routing, command menu discovery, the
workflow bridge, 66 preset commands and three mapped Speed Editor buttons.
Live shortcut dispatch, command submenu use, marker box grabs, physical
gestures and the mixed move with one-step undo and redo still need testing.
The candidate was integrated and installed locally. Publication remains open.

## December 27 · 10:06:21 AM recording · Mac candidate 62f8480b

The recording shows Backward at 00:01 and Forward at 00:04 highlighting
markers. Clips move without those markers. At 00:25 and 00:30 the clips
highlight without the earlier ruler outlines. The log still records both
commands. The teal marker alone moves between frames 2147 and 2143.
At 00:33–00:43, presses reach the presentation layer and graphics viewport.
There is no mixed move event or marker box press in that interval.

The saved four-finger profile has four Move Clips directions and four
empty Shift slots. TrackpadGestureBindings resolves that complete legacy
pattern using the configured vertical drag key. The Mac router, gesture
session, assignment widget and drag summary share that resolution. The
fixture checks both directions, rotations, selection context, modifier
release and an explicit override in Original Edit and scaled OpenGate.

MarkerBoxInput sends a surface press to the hit child and retains the
recipient through release. MarkerHover keeps the existing preview through
updates to its text or selection. The preview fixture sends the initial
press, drag, release and clock click to the timeline surface. It verifies
the same widget, unchanged header geometry, timecode pin and pan.

RulerMarkerSelection uses the last directional command in a batch.
NativeEditMarkerProjection prefers the foreground cursor crossing the ruler.
TimelineClipDisplacement replaces mandatory color IDs and independently
rounded endpoints with live item matching and a common displacement after
accounting for pan. MarkerFrameAxis moved out of MarkerBoxSession. The
existing native compound remains the only mixed move writer. The live-data
fixture checks a competing guide, both directions, pan, clips without color
IDs and rejection of a trim or mismatched movement. The native sequence
move and grouped history still need a disposable Resolve project. A lone
point can lack a measurable scale. The native binding is 21.1.1 ARM64 only.

The clean integration build passed signature verification for arm64 and
x86_64. Helper SHA-256
`882a82367ff56ca34d7546964e2ed0061a89dec33c69b882e8879d5d459f4416`.
The prior installation was 1b563f57. No changes to the saved profile.

The paired Edit and assembled first-open fixtures passed against the numbered
entry contract. Checks 1–3 exercised first launch, Resolve Layout, Save as
New, Update protection, Native return and workspace re-entry. Checks 4–6
exercised temporary expansion, native title drag, independent Show Page
choices, hidden-key entry, header and monitor placement. Checks 7–9 exercised
band visibility, managed title drag, vacancy reclaim and flat Panels.
Checks 10–12 covered viewport sizing, page return, unsupported pages and
restart with unsaved state. Live panel navigation, native GPU rendering,
playback, actual hotkeys, Relay/Deliver, hardware gestures, marker history
and Windows remain open. The 100% synthetic timeline p95 was 3.199 ms for
the playhead loop, 18.604 ms for drag repaint and 30.625 ms for resize.

## December 27 local installation 1b563f57

The signed Mac helper and bootstrap passed verification. The package SHA-256
was `f45d7e46e58dc759c48e16de41ca02934135268ea5f2653b81f2421d5da4acc5`.
Resolve was closed during the upgrade. All 86 installed files and 86 rollback
files matched their inventories. The installer preserved 6670aae8 in transaction
`AE4A8A12-6D6B-4579-B637-09BD8B05ACDA`. All 71 profile hashes matched both
after installation and after startup.

Resolve PID 2275 loaded 1b563f57. The startup log recorded controls ready,
the workspace menu, native keyboard menu routing, the workflow bridge,
66 preset commands and three mapped Speed Editor buttons. It also reported
an unclean previous session with unknown cause. Live menu interaction, hotkeys,
playback, physical drag, marker history and the Show Page correction still
require testing. The candidate was integrated locally without publication.

## December 27 paired visibility, Mac candidate 1b563f57

At 02:11 in the 1:03:45 AM recording, Workspace → Show Page shows Edit
unchecked and Edit OpenGate checked. Both icons remain visible. The upload
timed out. Local frames from 02:09–02:16 confirm the footer state.

PairedPageMenus recognizes Resolve's workspaceShowPage and
workspaceShowPageEdit IDs alongside existing label lookup. PairedEditEntry
applies the native Edit check on binding, menu refresh and toggle.
FooterPanel schedules its existing refresh when Resolve shows the Edit button.
The fixture removed the direct checkbox-to-button connection that could mask
a failed OpenGate update. It now checks all four combinations, the full bar,
a native re-show, submenu rebuild, the hidden-key route, Fusion return and
restart with both hidden. The restart fixture supplies the native Edit choice.
The separate surface navigation fixture passed.

The numbered entry contract was reread. Paired first-open and navigation
exercised the entry, footer, visibility and return paths in items 1–6 and
11–12. The earlier assembled fixture remains the baseline for title drag,
vacancy reclaim, both bands, Panels, maximize and preset protection.
The runtime source matches 755f0fd0 apart from the visibility changes.
Viewport parity, native playhead damage, four-finger drag, clip assignment,
dense paint and timing fixtures passed. At 100% the synthetic 24-track
moving playhead loop measured 3.137 ms p95, full drag repaint 14.932 ms
and resize 28.096 ms. Twelve inputs on 1,500 clips produced zero rereads.
These measurements exclude native GPU playback and physical input latency.

The clean universal Mac helper passed signature verification. SHA-256
`6d2cae2e99d711155528f96566139431018f1181b374e006bcf8379f217690c1`.
The installed manifest reports 6670aae8. Live menu behavior, ordinary
hotkeys, playback, physical gestures, mixed marker moves and grouped undo,
Relay/Deliver and Windows remain open. No new installation or publication.

## December 27 direct selection, Mac candidate 755f0fd0

The 8:39:48 AM recording shows a marker on the split at 00:24, the forward
selection at 00:29 and the clip drag at 00:33. The request at 00:36–00:48
is to toggle individual ruler markers with Shift while keeping clips selected.
At 02:55 the existing ripple checkbox controls trim behavior. The 8:44:37 AM
recording shows the A2 to A1 sweep at 00:26 and Lane Color at 00:29.

TimelineEditHeaderInput now owns native hit testing and drag selection.
NativeEditLaneColors removed the Mac selector widgets and routes the existing
lane model into highlights, Index and Lane Color. The header fixture passed
in Original Edit and scaled OpenGate. Fairlight artwork and lane menu passed.

MarkerSelectionMenu shares a default-on preference between Timeline and
Timeline View Options. MarkerColorMenu recognizes Markers and retains the
native placement action. RulerMarkerSelection handles command IDs, clicks
and frame membership. NativeEditMarkerText shares the existing sequence
map traversal. NativeRulerMarkerDrag measures clip displacement at the
release and uses the native compound for the marker move and paint transfer.
The separate marker-only drag remains available.

The native marker, preview, box and paint fixtures passed. Tests cover
direction, the exact cut, manual toggles, empty space, clip isolation,
overlap, collision rejection and paint restoration. Synthetic paint p95
was 1.418, 2.194 and 4.009 ms for solid, dashed and dotted lines.
The native call at 0x1053cacc4 is limited to the verified 21.1.1 ARM64
image. A lone point marker may lack a measurable frame axis. Test actual
clip identities, native release, snapping, move, rollback and one-step
undo/redo in a disposable project before installation.

The numbered native entry contract was reread. The paired Edit fixture
passed with first-open, saved workspace entry, hidden key, paired page
switching, Native return and unsaved layout restoration. The prior
assembled run remains the baseline for panel drag, vacancy reclaim,
bands, maximize, Save/Update and restart. Live menu and hotkey dispatch,
GPU drawing, playback, physical gestures, Relay/Deliver and Windows
remain open. The signed universal helper built from clean source.
The installed build remains 6670aae8. The new candidate is local.

## December 27 shared marker box, Mac candidate 88f4e639

The 1:03:45 AM recording shows the preview disappearing at 00:10, the
right-click route at 00:12, the separate native title bar at 00:24 and
the request for inline controls at 00:59. The 12:12 AM walkthrough asks
for direct grabbing and native timecode. Jordan confirmed that moving
away without grabbing or pinning should dismiss the box.

MarkerHover now uses the same MarkerBox as MarkerBoxSession and hands
that widget to the session on interaction. The separate tooltip text
renderer and its drag handler were removed. The box handles the press,
movement and release. NativeMarkerBoxes provides the marker data and
NativeMarkerPaint wires the callbacks. The 450 ms leave timer is canceled
on entry. The explicit Float action uses a frameless tool window.

The preview test checked a timed crossing, dismissal, pointer identity,
header geometry, rendered pixels, the clock and competing native help.
The box, native marker, paint and paired Edit first-open tests passed.
The numbered native entry contract was reread. The paired fixture covers
first-open, visibility, panels, bands, layout and return (1–10). The prior
assembled run remains the restart baseline. Actual Resolve gestures,
playback, GPU drawing, page transitions, hardware keys, Relay/Deliver
and Windows still require verification (11–12).

Universal Mac build and bootstrap passed. All 86 payload hashes, scripts
and the app signature matched the expanded package. Package SHA-256
`974d07c874246dc08c0ce5a8ead0b8a16f89c95e58e604db7f95cf62381bdbe6`.
Installed version remains 6670aae8.

## December 27 marker box follow-up, Mac candidate a29e5704

The 1:19:40 AM and 1:23:08 AM recordings were inspected locally after
the video upload failed. At 01:51 in the second recording the preview
showed 00:30:14:02. The menu-opened box lost the time and the controls
appeared at the far end of its header. The edit at 02:08 changed the band.

MarkerHover captures a click or drag on the preview or its clock.
NativeMarkerBoxes passes the original timestamp and destination to
MarkerBoxSession in one operation. This replaces opening at the owner
and then moving the box. Manual placement wins over automatic spacing.
When no frame scale is measurable, the drop stays at the chosen pixel
until a scale is available. MarkerBox and MarkerBoxControl keep the
header inline and require movement before changing the pin. NativeMarkerPaint
allows the matching Resolve editor to arrive asynchronously for 500 ms.

The preview fixture tested release over the timeline, competing native
help and clock activation. The box fixture tested pan, zoom, owner changes,
independent pins, collision, resize and delayed scale. The rendered header
was inspected. The marker field, paint and paired first-open checks passed.
The entry contract was reread. The paired test covered entry and visibility
(1–5), panels, bands, layout and return (6–10). Previous restart evidence
remains the baseline for 11–12. Physical mouse routing, native timing, undo,
playback, GPU drawing, hardware input, Relay/Deliver and Windows remain open.

Universal Mac build and bootstrap passed. All 86 payload files, installer
scripts and app signature were verified after expansion. Package SHA-256
`67bcdfda74bf9fa2ded8efc52da27e980fd2150105fc51f980246dd4ca1f6c5a`.
The installed version remains 6670aae8.

## December 27 four-finger drag follow-up, Mac candidate f11ca7ba

The recorded Shift directions resolved correctly. The mapped press failed
before movement. TrackpadGestureSession now owns the drag plan previously
computed in TrackpadRuntime. TrackpadCommandRouter supplies the Mac native
availability check. TrackpadDragMotion separates an outstanding key release
from the starting axis of a new drag. TrackpadClipDragTarget identifies the
specific clip and TrackpadMouseDrag checks the actual scene grabber when
present. Passive graphics can ignore the press. A different grabber ends
the drag before movement. No new polling or settings writers were added.

The Qt drag fixture checked the old Move Clips assignment and the new
shortcut, selected clip coordinates, an A1 to A2 move with horizontal
scrolling, active and passive overlays, reversal, switching axes and a
single press and release in Original Edit and scaled OpenGate. The editor
fixture saved and reopened a copy of the profile with the cleared Shift
directions, preserving Application and Audio Level. The assignment flow,
paired first-open, Speed Editor command and native event checks passed.
The viewport test had seven cursor failures and passed on rerun.

The numbered entry contract was reread. The paired first-open fixture
rechecked entry and visibility (1–5), panel and band behavior (6–10)
and workspace return. The earlier assembled flow remains the baseline
for the full restart sequence (11–12). These checks use Qt fixtures.
Physical gestures on the actual Resolve clip, GPU painting, playback,
page changes, hardware keys, Relay/Deliver and Windows remain unverified.

The clean universal Mac build passed signature verification.
SHA-256 `1e2994dc28bb2e52f35d2436c02539ffc6fffc09b01782541b7782567b76ab11`.
Local installation remains 6670aae8. No user profiles were modified.

## December 27 recording review and Mac candidate b222e7b2

The video upload timed out. The local 354.87-second recording, on-device
speech transcript and Resolve log supplied the evidence. Between 03:26 and
04:54 the mapped mouse transport reported ten failed starts on a selected
audio clip. At 03:52 Application showed Drag Selected Clips while Timeline
already showed Vertical Drag Down. At 05:14 both Timeline Shift directions
were cleared. At 05:18 the unmodified native Move path delivered a gesture.

TrackpadClipDragAssignment writes both directional layers in one draft.
The editor exposes Timeline assignments beside their Application fallback.
The Mac hit test now uses the selected track view and its clipped bounds.
Trackpad physics, assignment, profile and drag fixtures passed. The viewport
cursor test failed once and passed on rerun. Physical movement on the
recorded audio clip still needs verification.

MarkerBoxEditor owns text drafts. NativeMarkerBoxEdit validates original
fields and invokes the native Done action. MarkerHover records observed
timestamps. The clock now unpins inside the timeline. Box position and
occlusion remain in MarkerBoxSession. Marker box, preview and native field
fixtures passed. Live tooltip suppression and native timing, edit and undo
are open. A box needs a native time source to display an absolute timecode.

PairedPageMenus forwards the native Edit visibility action. PairedEditEntry
applies its checked state independently of the gold key. DockedMixerFit
returns partial strip width to the sibling panel after layout or resize.
The paired first-open and Mixer fixtures passed. For contract items 1–5 the
fixture exercised first-open, paired navigation and saved visibility.
Items 6–10 include panel ownership, band combinations, native return and
Mixer sizing. The prior assembled native entry run remains the baseline.
Items 11–12 still require live navigation, playback, GPU painting, hardware
input and Relay/Deliver. Windows remains unverified.

The clean Mac helper passed arm64 and x86_64 signature verification.
SHA-256 `1f4db5766a0e2f23f8ee4c277db86bc1e382adef62daa2ddd5531392d34f9008`.
The local installation is 6670aae8.

## December 27 local installation 6670aae8

The bootstrap test passed. The local package contained 86 verified files.
Resolve exited before the installer ran. All 86 installed files and all 86
files in the 5bbdd995 rollback matched their inventories. The installed app,
bootstrap and runtime passed signature checks. The installer recorded backup
transaction `27E1705C-8D7F-4D63-BC3A-58F5D9945558`.

All 69 settings hashes matched after installation and after relaunch. Resolve
PID 91385 loaded 6670aae8, reported controls ready, loaded the keyboard preset
and registered the workspace menu and workflow bridge. The Speed Editor
profile reported three mapped buttons. These startup events leave actual
hotkeys, submenu interaction, physical gestures and playback open for testing.

## December 27 integrated Mac helper 6670aae8

The clean integration build passed signature verification for arm64 and x86_64.
SHA-256 `50fb9d29b7b04056f06ef79bcc3ed24c4cd0de3f530d5624310e7e2b61956a9a`.
Resolve PID 89352 still runs 5bbdd995. The live log recorded four-finger
left, right and rotation in edit:timeline:selected as Drag Selected Clips.
Event 1096 reported no visible drag target. The later horizontal attempts
had no delivery record. The saved profile pairs swipes with turns. The Shift
layer supplies vertical movement. Separate down gestures mapped to Audio Level.

TrackpadDragSummary uses the session resolver to display both key states.
The assignment table replaces the generic Assigned here text with the source
layer. The Mac drag target looks through noninteractive graphics and accepts
the containing timeline panel. The mouse transport handles a preheld key,
release back to horizontal motion and rejected moves. The input assignment,
trackpad preview, physics, vertical drag and viewport fixtures passed. Tests
covered actual clip coordinates in simulated Original Edit and scaled OpenGate,
horizontal reversal, a Shift transition and release. The shared drag target
also serves Speed Editor. Physical input and live drop behavior remain open.

PairedPageMenus replaces the old one-time menu lookup. The paired first-open
fixture checked Show Page, Switch to Page, a rebuilt submenu and stored
visibility. MixerWidthAllowance supplies measured strip width to docked groups.
The Mixer width fixture passed. NativeMarkerSwatches handles missing stock
colors. MarkerPaint owns both caps and the clipped range. MarkerBoxControl
replaces the previous toolbar, MarkerHover promotes the preview and the
session retains the owner separately from the drop position. The box, preview,
native marker and paint fixtures passed. The 24-gradient moving playhead
fixture measured 1.451, 2.212 and 3.713 ms p95 for solid, dashed and dotted
strokes. Actual GPU painting, native dialog opening and live timing are open.
The timecode fallback needs a native timestamp. A lone point without a
measurable frame scale cannot establish an arbitrary pin position.

The assembled native entry fixture passed with Qt painter warnings. For
contract items 1–5 it covered workspace entry, preset protection, Native
return and fresh-process restoration. For items 6–10 it exercised Panels,
band visibility, drag callbacks, groups, maximize and restoration of native
owners. The viewport fixture checked presentation and cursor damage. Items
11–12 still require live page switching, restart with the key hidden,
physical gestures, GPU painting, hardware remaps, Relay and Deliver.
Windows integration remains unverified.

## December 27 local installation 5bbdd995

The local package passed its bootstrap test. Resolve closed before the install.
All 86 installed files and all 86 rollback files matched their respective package
hashes. The installed app, loader bundle and nested helper passed signature checks.
Rollback transaction `FE66A6F7-F461-48FA-AFFA-BAA24604774D` holds `bb2b499a`.
Resolve PID 87577 loaded `5bbdd995`. Of 68 pre-install settings files, 67 matched
after relaunch. The current Workspace.json modification time coincided with a
workspace save at startup. The delivered screenshot shows the marker box and
frame-number fallback. The timecode display and direct opening interaction
need further work.

## December 27 integrated Mac helper 5bbdd995

The clean `integration/dec26-candidate` build includes the isolated input,
marker, menu and Mixer branches. The universal arm64 and x86_64 helper passed
signature verification. SHA-256
`8c90dc382d73a372b192ac53cfbb6fe8903883909594ddce02c42025fe2b76ad`.
The installed session remains on `bb2b499a`. See the [live checklist](opengate-dec26-candidate-checklist.md).

The assembled native entry fixture passed with Qt painter warnings. For the
numbered contract, the fixture covers menu and workspace entry, title dragging,
vacancy, visibility, pinned bands, maximize, saved restore and Native return
through PanelControls and WorkspaceHeaders. The project preset fixture covers
restore. The viewport fixture covers the reference playhead and cursor damage.
This run did not establish live launch, the full restart and hidden-key sequence,
GPU painting, all page transitions, Relay, Deliver or hardware acceptance.

The shared selector now supplies an opening-specific completion callback for
Speed Editor Hold. Other command releases retain their previous handling.
MarkerBox owns wrapping and sizing. MarkerBoxSession owns the open boxes and
pin positions. NativeMarkerBoxes binds ruler and index context menus and checks
the marker map when boxes are open. The box manager clears on timeline change.
Fields persist locally. The box docks at the timeline edge. The pin uses two
measured ruler positions or a known range. Without a measurable scale it can
only locate a known frame. Timecode depends on native timing data.

The color history adapter now owns native compound submission for lanes and
marker edits. The lane-specific duplicate submission was removed. Existing
marker recolor and line overrides use a guarded record swap. The first line
override no longer writes a separate stock record. Native marker moves follow
observed history transitions. Native creation and subsequent paint assignment
are separate paths. A single compound for marker creation and a custom swatch
has not been verified. The marker and lane fixtures exercised the record model,
not the live Resolve Undo stack. The macOS adapter changed. Windows was not built.

The slider preview refreshes cached paint separately from display preference
notifications. Synthetic p95 for 24 gradients was 1.519 ms solid, 2.308 ms
dashed and 4.009 ms dotted. These measure paint only. The one-strip Mixer
fixture verified narrowing, widening and restoration. The input fixtures
covered Split Clips, four-finger drag, held zoom, marker release and keyboard
contexts. Live playback and latency remain unmeasured for this build.

## December 26 local installation bb2b499a

Installed the combined Mac candidate with Resolve closed. All 86 payload
hashes, three signatures, 64 protected settings files and 86 rollback
hashes for a97fa313 verified. The recovery transaction is
`283385CF-094E-4979-882E-6CE3927EBBD8`. The bootstrap test passed.
Resolve PID 83159 loaded bb2b499a, attached the OpenGate UI menu and
reported controls ready. Startup loaded the keyboard preset and reported
one mapped Speed Editor button. Ordinary-launch hotkey execution, the
command submenu, device input and live timeline checks remain open.
The feature branches were integrated locally. No main merge, push or publication.

## December 26 integrated Mac helper bb2b499a

The clean integration/dec26-candidate build used input customization and
produced an arm64 and x86_64 helper. Codesign verification passed. SHA-256
`7d3984bb3cd6cbe6c6d80b2e5a322ac38b07eea4e50c31a59c35ee4b89c242b8`.
The comparison build was a97fa313. See the [live checklist](opengate-dec26-candidate-checklist.md).

The paired Edit fixture passed on the integration tree before the preview
member rename. The earlier numbered entry results below remain the baseline.
The timeline profile dropdown selected a saved profile, updated its label and
restored Native. The Qt reference comparison checked the red playhead and
old-pixel restoration on both Edit presentations. Live pointer gestures,
GPU rendering, actual playback, Fairlight transitions and hardware are open.

The change from 802820d4 covers 28 files. The Mac adapter follows the active
timeline to the root media-pool folder. MarkerPreviewOrder owns the local
project choice. The old global duration order reader and writer were removed.
New projects start with Name /// Notes. Both wheels retain separate saved
direction and Flick settings, with Flick on when unset. The shared painter
uses the cached order and the existing marker store owns paint and overrides.
The marker fixture passed two-project reload, root lookup, band rendering
and movement of a custom marker. This lookup needs a live 21.1.1 project.

ManagedPanelSession leases the Mixer minimum through MixerWidthAllowance.
The headless fixture verified one track and one fixed bus at 135 points
and restoration of native constraints. The native-window suite compiled
and skipped execution while Resolve was running. Windows remains untested.

The physical key inventory replaces the six-button list and the duplicate
keyboard delivery table. The Mac routing adapter owns native event capture
and the shared session resolves saved gestures. The fixture passed four runs
for 40 controls, including 11 held operations and four single-only buttons.
The command and admission fixtures passed. SHTL, JOG and SCRL change native
mode without paired queue edges. Page-specific native actions and actual
physical execution on Cut and Edit remain open. No live device pass is claimed.

## December 26 integrated Mac helper 27961b5b

Built the clean integration/dec26-candidate revision with input customization
enabled. The universal Qt helper passed codesign verification. SHA-256
`0554fcd9da88da0f614448d79bb77018a834c69775566ba308fdb69e9edd6d61`.
The live installation is a97fa313. See the [recording review](opengate-dec26-candidate-checklist.md).

The paired first-open fixture passed on the integrated tree. The native entry
fixture passed on the earlier integration revision 936199a6 with inactive
QPainter warnings. Evidence against the numbered entry flow follows.

1. First launch selected OpenGate and the key beside Edit. The restart fixture
   restored the hidden key and working view.
2. Workspace menu and repeated Resolve Layout restore exercised the built-in
   entry. Recheck new workspace creation and protection in the live menu.
3. Original Edit restored native viewer ownership. Switch to Page restored the
   unsaved OpenGate arrangement with the key hidden.
4. Native expansion and restoration have fixture coverage. Verify physical
   backtick and remapped shortcuts in Resolve.
5. Footer tests covered independent visibility, Fusion return and hidden-key
   restart. Direct native title dragging needs live verification.
6. The shared monitor floated in Original Edit and restored its separate
   placement. Inspect live header spacing, overflow and viewer controls.
7. The native entry fixture toggled both bands through Panels and checked
   workspace bounds. Check all combinations on the live workspace.
8. The fixture invoked the title drag callback and checked floating ownership.
   Actual pointer dragging, vacancy reclaim and retained group recall remain open.
9. The fixture used flat Panels actions. Check the hidden-toolbar entry, Mixer
   groups and the native navigation and Stabilize commands in Resolve.
10. Expansion fixtures checked host bounds. Native GPU painting, wide zoom,
    stacked timelines and resize thresholds need a live project.
11. The paired fixture switched through Fusion. Edit to Fairlight tint continuity,
    other supported pages and Windows remain open.
12. The fixtures cover portions of the sequence. Full live acceptance, physical
    Speed Editor buttons, V1 drops, Relay and Deliver remain open.

The shared marker menu now owns the two wheel menus and the inline thickness
control. The panel options size entry and its callbacks were removed. The
existing marker and lane records remain authoritative. Edit no longer forces
full repaint for tinted lanes. Fairlight uses cached row geometry and projects
the native marker map into visible ranges, reusing them during cursor motion.
The shared empty-track hit region has Mac and Windows callers. Only the Mac
fixture ran. Both native and scaled pinch now share Option-wheel delivery with
Speed Editor zoom. The new per-device gesture session replaced press-only
dispatch. Existing input admission still limits physical buttons and native
press fallback. The setup guide uses the existing profile owner and monitor.

## December 26 local candidate a97fa313

The installed Mac release includes 36a8b992 (marker text, native color
variants, live range edges and editor swatches), 63be19ed (old guide damage),
5d525d59 (inline Media Pool rename) and a97fa313 (timeline latency and
playhead repaint). Verified 86 files, three signatures, 63 protected settings
files and all 86 rollback hashes for f259eb22 in transaction
`0CDBF24C-06C1-4F25-83B1-FCB7EE0FC46B`. Resolve PID 71502 reported controls
ready and workspace menu attached on a97fa313. No live project timing yet.

The prior session showed 2.84 s and 2.06 s delays before Qt received two
timeline presses. Main-thread samples showed repeated top-level widget
discovery and native clip-color reads. The page lookup now checks live weak
references. Clip restore owns incremental discovery and bounded document
reads instead of clearing and reloading assignments on layout changes.
Original Edit uses the shared damage renderer for clip replay. Native viewport
paint observes cursor movement even without scene signals. The marker
projection handles narrow cursor strips without rereading marker notes.

The 1,500-clip fixture went from 18,000 reads over twelve input turns to zero
and read one newly added clip. Color history, native cursor repaint, lane
replay, marker paint, gesture context and workflow fixtures passed. Pointer
checks varied during live use and passed with zero failures after Resolve quit.
The paired first-open fixture exercised managed entry, detach and reclaim,
bands, maximize, preset protection, native return, page changes and restart.
Live project input latency, native GPU playhead visibility, physical gestures,
native title dragging, remapped keys, Relay/Deliver and Windows remain open.

## December 26 local installation f259eb22

Installed the verified Mac candidate with Resolve closed. All 86 installed
files, three signatures, 58 protected settings files and the 86-file f811e319
rollback passed verification. The installer recorded transaction
`4CF173FD-0EE6-4CAB-AE93-57718FA48036`.

Resolve process 64697 loaded f259eb22 and reported controls ready and
timeline presentation attached. This confirms startup. Live Shift four-finger
clip drops and marker hover behavior still need interactive verification.

## December 26 mapped Shift four-finger drag candidate f259eb22

Built the Mac candidate on `fix/shift-four-finger-drag`, including the marker
preview branch. Verified 86 hashes and the three signatures. The installed
files match f811e319. The f811e319 session for PID 60855 logged three
Vertical Drag Up routes at 11:02:03, 11:02:10 and 11:02:12 UTC with four
fingers and edit:timeline:shift+selected. The route log alone cannot prove
a drop. The old transport used only the final sample's displacement on
admission and could release within the original track.

The target finder now uses the selected clip and the adjacent visible header
in the same section. The mapped drag sends the first move through the Qt
timeline input path on admission, then tracks subsequent travel and releases
on lift. The runtime records dispatch separately from the actual clip result.
The original cursor transport remains for free and switchable drags.

The new fixture resolved Shift plus four fingers for both horizontal directions
and both rotations, sent press, move and release to a movable graphics item
through the original and scaled timeline, and checked the final x and y.
It covered immediate lift, reversal, and a missing adjacent track. The
trackpad, viewport, keyboard, clip color, panel menu, paired Edit, Native
entry and bootstrap fixtures passed. Native entry emitted inactive painter
warnings. The assembled checks included the native owners, title dragging,
band toggles, maximize, user preset protection, restart and footer handoff.
Live hardware input, Resolve's actual drop behavior, GPU rendering, full
Native entry, Relay and other Resolve versions remain unverified.

## December 26 marker text candidate f6be2487

Built the local Mac package on `feature/marker-text-preview` with the earlier
marker display and selected clip changes. Verified 86 payload hashes, the
three code signatures and the installed f811e319 file set. Installation
remains at f811e319.

The Edit adapter reads the graphics item tooltip. The shared formatter
handles the timecode, name and notes. The paint layer clips the inline
label between duration handles. The hover controller replaces the long Qt
tooltip for recognized markers, including routed native help on the scaled
viewport. The former paint-only projection gate skipped unpainted timelines
with lines disabled. The preview uses transient view state and the existing
marker store remains the paint owner.

The preview fixture exercised stock markers with lines off, a clipped range,
point and range help, wrapping, scroll overflow, changed text, drag dismissal,
and native tooltip replacement through the input router. The marker paint
fixture and bootstrap passed. The paired first-open fixture covered initial
entry, footer visibility and restart, original Edit owners, native temporary
maximize, monitor placement and return to the unsaved OpenGate arrangement.
The full Native contract still needs its assembled live checks, including
title drag, vacancy reclaim, pinned bands, preset protection and restarts.

Live Resolve must confirm whether the item exposes text before hover, the
actual duration bounds at each scale, the native dialog, marker moves and
Shift four-finger dragging. A help-only tooltip supplies hover text only.
Line controls and tints currently apply to ruler markers. Fairlight projects
stored ruler points. Relay transfer, Windows and live GPU timing remain open.

## December 26 marker drag and selected clip candidate

Built and verified the 86-file local Mac package `b6ebd4d4` on
`feature/marker-display-controls`. Resolve was running `f811e319`.
The recording showed Marker 15 moving from frame 6 to 7 while its local
paint remained at frame 6. The Edit drag tracker now previews the source
record and transfers it on release for a single unambiguous destination.
An occupied destination is protected. Previously orphaned records cannot
be matched safely from frame keys alone.

The marker fixture exercised drag, a duration change, independent colors,
line overrides, 70–300% geometry and a 26-swatch editor with size recall.
The dialog strip replaces the footer dropdown. The context menu combines
native and custom choices. Unknown native colors use a neutral line. The
panel-menu fixture confirmed that nested marker menus exclude panel actions.

The Shift four-finger route reached Vertical Drag Up with the pointer above
the selected clip. The new target lookup chooses a verified selected clip
inside the same timeline. Trackpad, keyboard, clip assignment, bootstrap,
paired Edit entry and viewport checks passed. The viewport suite passed on
rerun after intermittent OS pointer assertions. Live Resolve interaction,
native duration geometry, full Native entry acceptance and Windows remain open.

## Marker display candidate 23968897

Built the signed local Mac package on `feature/marker-display-controls`.
Verified 86 payload files and signatures against the expanded package.
The installed build is `f811e319`.

The Edit marker dialog adapter uses the native footer and shared palette.
The marker fixture covered staged color, Done, Cancel, Remove, inherited
depth and opacity, both range boundaries, playhead crossing and clipped
ranges. Tint is off by default with 15% opacity when enabled. The render
audit reports Qt dispatch for the expected region after a store write.
The keyboard and clip assignment fixtures covered Gesture Monitor updates
and cancellation. The Color Manager fixture covered panel behavior.

Paired Edit first-open and Color Manager entry passed. The latter emitted
Qt inactive-painter warnings. The live marker dialog, ruler ticks, GPU
presentation, full Native entry sequence and Windows remain unverified.
Fairlight still projects stored ruler anchors as points.

## December 25 marker wheel and frame identity

Installed `f811e319` locally on `fix/resolve-startup-command-lookup`.
Verified 86 installed files, 58 protected files, signatures and the 86-file
`a4c7e298` rollback in transaction `CA7AFCF5-CCF6-442F-B160-A853A676E671`.
Resolve reached the Project Manager with the new build loaded in process 58987.

The marker key handler uses a 150 ms hold. The keyboard fixture exercised a
70 ms tap and a held wheel by 200 ms, including native sequence focus under
OpenGate. Both pickers now use the visible timeline host. The verified Edit
marker reader uses the position frame at +0x60 instead of the shared display
metric at +0xb0. The paint fixture reopened two independently colored frames
with identical display values. The previous single saved key cannot recover
overwritten choices.

The viewport rerun, native bootstrap and paired Edit first-open passed.
Live marker interaction and the full Native entry sequence remain open.

## December 25 local startup and marker recovery

Installed `a4c7e298` on `fix/resolve-startup-command-lookup` with Resolve closed.
Verified 86 payload hashes, three signatures, 57 protected files and the 85-file
`113ccb57` rollback in transaction `A563DDF0-D1D2-4EF0-8819-2938A0F060A2`.
Resolve opened the Project Manager with the new build active in process 56751.
Four prior startup aborts traced to a hidden native keyboard editor created
by runtime command lookup. The lookup now borrows an open editor or uses
direct native actions. Qualified commands require an available descriptor.

The marker fixture exercised the native Add Marker menu, one new marker away
from the playhead, point and duration gradients, clipped ranges, 1 px strokes,
style inheritance and playhead occlusion. The keyboard fixture covered viewer
scope, the dedicated command, held-wheel previews and Escape. The viewport
fixture passed on rerun after cursor-position failures also seen on the prior
revision. Paired Edit first-open, command descriptors, Speed Editor and
bootstrap passed. Marker paint remains local to OpenGate.

The paired Edit fixture covers entry and layout dispatch. The numbered Native
entry contract still requires live pointer, GPU, workspace, remapping and
Relay checks. Live marker menu placement, duration geometry and Fairlight
projection remain unverified. Fairlight currently projects stored ruler
anchors as points. The Edit adapter obtains range width from the graphics item.

## December 25 manual vertical drag installation

Installed the local Mac candidate `113ccb57` from `fix/manual-trackpad-vertical-drag`
with Resolve closed. Verified 85 payload hashes, the app and both native code
signatures, and all 56 protected files. Transaction
`3E84FE79-B7B2-48C8-BCE5-DAE7AC570F9F` contains the complete verified
`6598b791` payload for recovery.

Trackpad Physics exposes Vertical Drag Down and Vertical Drag Up through the
existing command browser. The gesture fixtures covered Shift, paired swipes
and rotations, independent rotation overrides, persistence and reversed motion.
The paired Edit workspace fixture and bootstrap passed. The customization tab
outline assertion also failed on the earlier `d947ed14` revision.
Live dragging, cross-page markers, GPU presentation and Relay remain open.

## December 25 local candidate installation

Built and pushed `6598b791` on `integration/marker-paint-trackpad` to Jordan's
OpenGate fork. Installed the local Mac candidate at Jordan's request with Resolve
closed. No main merge or public release. The installer verified 85 payload files,
both signatures and all 55 existing profile files. The recovery transaction
`56563314-5889-4D67-B217-6C2076892F10` contains the verified `fbcd40bd` loader.

The paired first-open and Native entry fixtures covered the footer handoff,
unsaved restart, original owners, direct drag, band visibility and maximize.
The native preset, workflow command menu and panel command menu fixtures passed.
The marker and trackpad fixtures covered held shortcuts, cursor occlusion,
native and scaled pinch, jog routing and clip drag targets. The managed divider
reuses the last complete timeline image between native refreshes. The dense
fixture measured 9.0 ms median and 30.1 ms p95 during divider movement.

Live acceptance remains open for ordinary-launch hotkeys, the command submenu,
native pointer gestures, GPU presentation, marker edits, cross-page colors and
Relay/Deliver. Marker paint is local to a timeline, target and frame. Fairlight
projects ruler markers only. Premiere responsiveness parity is unverified.

## November 30 approved UX main integration

Jordan approved merging the installed `5cbc889` fixes and preceding `2285c9c`
UX follow-up into main. The remote main reconciliation preserves both older
remote commits while keeping source/tests/build infrastructure byte-identical to
`5cbc889`; only remote README/handoff documentation is added. See the
[reconciliation record](opengate-nested-panel-regressions-20261130.md#main-merge-approval-and-remote-reconciliation).
Existing fixture/build evidence applies; this source merge does not alter the
installed helper or expand live acceptance to all remaining rendering issues.

## November 30 nested panel candidate installed — live acceptance pending

At Jordan's explicit request, installed clean universal `5cbc889` while Resolve
was closed, preserving the existing input-customization configuration. All 18
payload hashes, strict signature and both rollback copies verify. All 144 protected
settings/profile files and 127 protected Keyboard-worktree files are unchanged.
See [installation receipt and remaining live checks](opengate-nested-panel-regressions-20261130.md#authorized-installation).
No launch, live Source/Media Pool acceptance, main merge or publication is claimed.

## November 30 nested panel regressions — merge held

Jordan paused the main merge after nested Media Pool expansion failure, difficult
whole-stack side docking, and Source scrub-bar loss following tilde. An isolated
candidate adds continuous stack side targeting, scoped Source transport visibility
preservation and native clipping for the expanded child. Four fixture suites and
universal compilation pass; live Media Pool/Source acceptance remains open.
See [scope, responsibility review and numbered acceptance mapping](opengate-nested-panel-regressions-20261130.md).
Installed `2285c9c`, main and the protected Keyboard worktree remain unchanged.
No installation, main merge or publication occurred for this candidate.

## November 30 UX response candidate installed

At Jordan's explicit request, installed clean universal source `2285c9c` while Resolve was closed. All 18 payload hashes and strict signature verified; all 144 protected settings files unchanged. Staged install/rollback and on-disk recovery copies verified. See [installation evidence](opengate-ux-response-followup-20261130.md#authorized-installation). No Resolve launch or live smoothness acceptance is claimed.

## November 30 UX response follow-up candidate

Jordan authorized building and GitHub branch backup. See [follow-up audit](opengate-ux-response-followup-20261130.md) for center-only tab targeting, retained presentation updates, timeline layout diagnostics, tests and Native-entry contract mapping. Native persistent Full Extent behavior is preserved pending any separate Fit Once decision. Installed payload and protected keyboard worktree remain unchanged. Live divider frame pacing and preset blinking are not declared resolved.

## November 30 curated UX/UI source integration

Approved local-main scope, exact exclusions, eight passing fixture suites, universal
build, numbered Native-entry contract review and remaining live gaps are recorded
in [the integration audit](opengate-ux-main-integration-20261130.md). Installed
`5d93354` remains unchanged (18 payload hashes verified); the isolated Keyboard/
Speed Editor worktree remains unchanged (127 snapshot paths verified). No push,
publication, new installation or full smoothness acceptance is claimed.

## November 13 accepted physical remapping checkpoint

Jordan reports the installed `ce2404c` mapping test worked and requests merging
this checkpoint to main. Logs confirm exact Zoom Out/Zoom In invocation from
Close Up/Place on Top and Native/custom profile transitions, with no input-error
reports in the accepted session. See [scoped acceptance](opengate-speed-editor-remapping-20261113.md).
This acceptance does not include doubles, holds, modifiers, custom dial modes,
context-aware dispatch, other physical buttons or Windows. Preserve the installed
binary and rollback transaction; this is a source merge, not another installation.

## November 13 limited command-routing installation

Installed `ce2404c`; all 25 payload hashes and strict signature verified. Final
combined universal build and command/native-routing fixtures pass; transactional
rollback restored the previous payload byte-for-byte. The existing Resolve process
still has `450844f` loaded and must restart. Physical acceptance is pending.
Saved Speed Editor profiles are unchanged. See
[installation and test scope](opengate-speed-editor-remapping-20261113.md).
No runtime merge to main or publication.

## November 13 limited Speed Editor command-routing candidate

Jordan authorized the next installation to execute supported saved commands with
runtime diagnostics, preserving the combined color/tear-off baseline and allowing
atomic replacement while Resolve is open. No installation has occurred for this
candidate yet. Current live build remains 450844f; accepted UX is retained on main.

See [scope and acceptance](opengate-speed-editor-remapping-20261113.md). Actual
saved test choices are Close Up / Zoom Out and Place on Top / Zoom In. Other
custom gestures and modes are explicitly unsupported by the first physical path.
Profiles, runtime admission, native identity/dispatch, assembled command execution,
customization, native queue/lifetime and assembled native-entry fixtures pass.
Universal feature compilation passed before the final lifecycle guard; the clean
combined build and installation/rollback checks remain pending. No live physical
replacement, Windows verification or broader native-entry acceptance is claimed.

Numbered native-entry review: 1–3 remain on existing workspace restoration and
arrangement entry points; 4/9 retain native keyboard/menu routing and flat panel
access; 5–8/10–11 retain native drag, group, band, viewport and page owners. Their
assembled fixture passes with the updated shared profile/status wiring. Item 12's
physical input/GPU/page/Native-return live checks remain open. No workspace state
writer was added. The profile store remains the sole assignment writer; native
model lookup was extracted and both callers migrated, and the old zoom-only
command dispatcher was replaced. Native queue interception remains in its focused
macOS adapter; coordinators only wire the shared owner and ports.

## November 12 contextual assignment candidate installed and loaded

Jordan explicitly requested installation. Installed clean combined source
`fef0ea6fc319ca5dc2db7597a1938c33bb7e085f`, universal runtime SHA-256
`c8eefa7d14e8cf0d489ebff56236cbeb60efd30fb579e4b084901253f84ed5f0`.
All 25 installed payload hashes and the strict bundle signature verify. With Resolve
closed, all 207 protected settings files were unchanged; the color profile was
captured before installation. Color and tear-off integrations remain included.

Resolve reopened and reported build `fef0ea6`, PID 96648, session
`4466b945-1d86-44d1-83b2-bd05947d0df3`, started `2026-11-12T21:05:32.407Z`.
This verifies installation/loading, not live catalog completeness or assignment UX
acceptance. Hardware remapping remains inactive; native naming gaps remain recorded.

Exact previous-install rollback transaction:
`/Library/Application Support/CineWaltz/OpenGate/Transactions/3EFCB66A-7A75-4F26-801A-95B620141DD8`.
Previous runtime `8bd5203` / SHA-256 `9225c0f7b010aea2c07637bdcd470d176d3b432d91af1196d480a03fb74851c2`.
Receipt: integration checkout
`build/speed-editor-context-ux-final-20261112/installation-receipt.json`.
No main merge, push or publication.

## November 12 final contextual UX verification — built separately from live acceptance

Final combined source `fef0ea6fc319ca5dc2db7597a1938c33bb7e085f` compiled clean
for arm64 and x86_64. Runtime SHA-256:
`c8eefa7d14e8cf0d489ebff56236cbeb60efd30fb579e4b084901253f84ed5f0`.
Stage: integration checkout `build/speed-editor-context-ux-final-20261112/`.
All 25 staged payload files and strict signature verify; temporary-root installation
and byte-identical rollback pass, with the settings sentinel unchanged. The current
installed baseline remains `8bd5203` / runtime `9225c0f7…c2`. No live installation,
main merge, push or publication occurred. Previous stage `dd63ba7` is superseded.

The numbered native-entry contract was reread. Items 1–3, 5–8 and 10–11 retain
existing workspace owners and the integrated tear-off baseline; items 4/9 preserve
Jordan's accepted native menu and only isolate shortcut recording while that editor
is active. The assembled native-entry fixture passed for the combined contextual
candidate. Item 12 still requires live pointer/GPU/page/Native-return acceptance;
those behaviors are not proved by this setup-UX fixture. Native catalog availability
and native remove/reassign also remain live checks, not claimed installation results.

The final native-gesture follow-up is `cfa26cd` on the feature branch and
`fef0ea6` on the preserved integration branch. It adds twelve verified original-key
labels (including Clear In, Clear Out, Undo and Add Marker) without treating held
transactions as independently transferable commands. Native command reveal is now
specific to the gesture; an unknown secondary gesture cannot reveal the primary
operation, and inherited Disabled/Unassigned cannot fall back to a native command.
The expanded assembled profile/context fixture reports zero failures, including
both regression cases. Evidence and remaining naming gaps are in
[the native-label audit](opengate-speed-editor-native-labels-20261112.md).

This follow-up changes the existing metadata lookup and coordinator wiring only.
No additional assignment, context-selection or persistence owner was introduced.
The read-only metadata remains separate from native dispatch. Complete naming of
all physical-key/gesture combinations is not established; uncertain cells retain
explicit native gesture/control labels. Native double-press-and-hold actions must
not be mislabeled as ordinary Hold. Optional monitoring panels and hardware
execution are not implemented or accepted by this setup-UX evidence.

## November 12 contextual assignment UX — source and fixture checkpoint

Implementation commits on the main-derived feature branch: `d2ac071` (native
context identity), `055cd87` (native recorder isolation), `d82b807` (contextual UI
and profiles). Integrated equivalents on the preserved color/tear-off branch:
`884ab8b`, `a7dc3c7`, `e624acf`. No installation, main merge or publication.

The single expandable Panel / Gesture → Command table and top context dropdown
share one selection owner. Five gestures appear under each context for action keys;
mode keys show both directions and modifier alternatives. Selected context drives
diagram labels/tooltips. The command chip's × sits beside its text, clears to an
explicit unassigned slot, and leaves the target ready for immediate replacement.
Clicking an occupied assignment reveals its command; Native/Custom/Disabled and
Inherit remain synchronized. Modifier and mode roles stay profile-wide.

Schema 3 retains contextual gestures/modifier alternatives inside each existing
control. Existing application bindings remain compatible. The single profile owner
still writes drafts, saves, selection and imports; schema upgrades keep the exact
older file as a separate checkpoint. No workspace, native preset or color writer
was added. The editor projection shows explicit context overrides over Application
assignments; this does not assert verified hardware dispatch precedence.

Native command identities now retain alias and full native context path. Registry
reads are bounded and copied, guarded against the exact image and code ranges.
Tests include real QMap/QString containers from Resolve's installed Qt library,
three same-base-ID contextual commands, aliases, scope metadata, model rebuilds and
mutation detection. Actual live catalog completeness remains unverified until a
new runtime is loaded; bounded failure diagnostics now identify the failing stage.

Read-only supplemental Speed Editor category exposes nine recovered native operation
descriptors in the device browser with gesture/lifecycle restrictions. This is the
user-authorized setup UX, not native QAction registration: native keyboard category
registration and physical dispatch remain future work. Unrecovered native gestures
are labeled explicitly rather than given invented names or keyboard approximations.

Current-session event evidence showed native tree focus followed by ShortcutOverride
and a competing QShortcut instead of KeyPress on three attempts. The focused guard
now accepts override events on that native recorder; it does not replace native
selection, removal, recording, conflict checks or persistence. The actual competing
QShortcut fixture failed before and passes after. Immediate removal/reassignment in
Resolve still needs live acceptance. Evidence:
`/tmp/opengate-native-keyboard-recording-investigation-20261112.json`.

Main-derived fixture results: native command identity, native keyboard recording,
Speed Editor profiles/context editing/restart, input customization/layout and native
keyboard entry route all report zero failures. Context tests exercise two-way context
selection, contextual preview, reveal/replace/clear/reassign, actual native reset,
disabling, both dial directions, modifiers, Save, Native/custom selection, import,
export and a separate process restart. Narrow labels elide with complete hover text.
These are assembled fixture results, not live acceptance or physical remapping.

Responsibility review: platform identity decoding remains in the platform reader;
NativeCommandCatalog retains only borrowed-native identity copies. Supplemental
operations are a separate read-only model; DeviceCommandProjection combines their
presentation without native writes. AssignmentRows now owns the unified selection;
the interim separate context table was removed. AssignmentField owns chip controls;
Customization only wires existing components. Existing profile ownership is retained.
Combined PanelCommands already uses PanelCommandContext::blocked throughout; that
richer implementation was preserved when resolving the cherry-pick conflict, so the
new shared recorder guard applies without losing color-command scope/toolbar logic.
Windows runtime remains unverified; its native catalog adapter remains unavailable.

## November 12 context-aware assignment investigation — no implementation

Jordan requires page/panel-aware Speed Editor assignments matching the native
keyboard editor's context model. Read-only native preset inspection confirms
`EditTimeline.Context_toggleKeyframeCurve`, `FirstCutTimeline.Context_toggleKeyframeCurve`
and `KeyframeEditorWidget.Context_toggleKeyframeCurve` are distinct saved keys.
The installed catalog reader flattened them to one bare ID, explaining the observed
collision. Static construction/export evidence preserves two context fields and
optional persistence aliases; menu categories must not be mistaken for activation
scope. See [context investigation](opengate-keyboard-context-investigation-20261112.md).

The partial-exclusion workaround was archived and removed, never installed. Next
implementation must recover qualified identities and preserve binding context through
the existing profile owner. Runtime precedence and held-event transitions still need
verification. Current installed combined build remains `8bd5203`; assignment is still
blocked. Jordan requested discussion/investigation before further building.

UX clarification: clicking assigned text reveals its command in the browser; × clears
while retaining key/gesture/context for immediate reassignment; dropdown resets to the
actual named/tinted native function. Expose genuine native functions as Speed Editor,
not OpenGate UI. Drag/drop is deferred. Investigate native keyboard remove/reassign
without closing/reopening as a separate reported regression.

## November 12 combined candidate installed — Speed Editor and tear-off

Loaded runtime verified after reopen: `8bd5203`, PID 90994, session
`f353b5f4-76af-40e3-9cb2-13e3e921bf59`, started 2026-11-12T14:04:11.695Z.
Actual catalog/assignment and tear-off live acceptance remain pending.

Installed compiled clean `8bd5203`, runtime SHA-256
`9225c0f7b010aea2c07637bdcd470d176d3b432d91af1196d480a03fb74851c2`.
All 25 installed payload files and strict bundle signature verify. All 207 protected
settings files, including colors, were unchanged with Resolve closed before reopening.
This contains the new Speed Editor fields/keycaps/catalog alias repair and the other
agent's exact panel tear-off repair. No main-only build replaced color work.

Rollback transaction: `/Library/Application Support/CineWaltz/OpenGate/Transactions/96382D59-74B8-48CB-B6E1-C8D69C44D60D`,
restoring runtime `7f0ec506ce5102b470e01ef1d5cdf179f3660d257fc0251179b974d2ad7e51e4`.
Receipt: combined checkout `build/speed-editor-fields-tearoff-20261112/installation-receipt.json`.
Installation is verified; loaded-runtime and live assignment/tear-off acceptance are
separate. Hardware remapping remains inactive. Prior standalone stages are superseded.

## November 12 combined Speed Editor and panel tear-off installation candidate

Jordan requested one installation containing both agents' branches. The other
agent installed the tear-off repair first: runtime SHA-256
`7f0ec506ce5102b470e01ef1d5cdf179f3660d257fc0251179b974d2ad7e51e4`, based on
`66c5474` plus recorded source changes. The old Speed Editor-only stage must not
replace that repair. Its exact six production headers and three fixture files were
verified against `compiled-source-hashes.json` and integrated separately, without
editing the other agent's worktree.

Combined branch: `integration/speed-editor-tearoff-20261112` in the color-preserving
checkout. Compiled clean source `8bd5203`, runtime SHA-256
`9225c0f7b010aea2c07637bdcd470d176d3b432d91af1196d480a03fb74851c2`.
Universal compilation, strict signature and 25-file install/rollback rehearsal pass.
Stage: `build/speed-editor-fields-tearoff-20261112/`. Exact rollback baseline is the
installed tear-off candidate above, preserving colors and the native-menu repair.

Combined fixtures pass: panel caller flow, title gesture, input customization and
native-entry flow. Initial caller failures were rejected workflow invocations with
`no-active-window` after hiding a headless editor. Fixture-only commit `0320c1a`
explicitly establishes active main/editor context and checks invocation acceptance;
the same production source then passes. No production change was made to bypass
command guards. Prior identity and profile round-trip evidence remains applicable.

Responsibility review: PanelTitleGesture supplies press/current points;
NativeArrangement captures source frames; NativeWorkspaceBinding and PanelGroup
coordinate their existing ownership transfers; WorkspaceFloatingHost places the
retained host before showing it. Original immediate-show/fixed-offset paths were
replaced. No duplicate settings/profile owner or firmware path was added. Both
shared callers are covered on macOS; Windows runtime remains unverified.

Contract review: items 5/8 retain the exact installed tear-off repair; item 4/9
project-open native menu remains accepted by Jordan. Existing startup/preset/native
return/band/page owners (1–3/6–7/10–11) remain unchanged. Combined assembled fixtures
support item 12 but do not prove live pointer smoothness, GPU painting, vacancy
reclaim, native radio-button handoff or physical remapping. Actual command catalog
availability and assignment UX still require live verification. Hardware remapping
remains inactive. No main merge, push or publication.

Before installation, Resolve was verified closed; 207 protected files and the
color trial profile were captured in `closed-install-20261112-085942`. All 25 current
installed baseline hashes still matched. Installation results follow separately.

## November 12 direct-field candidate — verified build, awaiting installation

Main-derived source commits `6d0b9a8` and `d67f2f0` are integrated into the
color-preserving checkout as `31efde4` and compiled clean `cc13ebc`.
Universal arm64/x86_64 compilation and strict bundle signature pass. Runtime SHA-256:
`956eed1143ae4fa6e805a4ceaa93e3a9ef12cf6ede0b81e999daa42bb2cdcbc7`.
Stage: `keyboard-speed-editor-colors-20261112/build/speed-editor-fields-20261112/`.
Its 25-file payload and exact rollback rehearsal pass, including byte-identical
baseline restoration and an unchanged settings sentinel. This is staging evidence,
not installation or protected live-settings verification.

Final main-derived and combined profile/layout fixtures report zero failures,
including modifier selection geometry at both tested UI scales. The native identity
fixture reports zero failures. Rendered assignment fields and long front-edge labels
were inspected. Actual diff review confirms presentation/picking responsibilities
are separated, the old dropdown/Assign-button path is removed, and the existing
profile owner remains the only assignment/persistence writer. No color, panel-session,
native-entry repair or hardware-dispatch implementation changed in this pass.
Windows runtime remains unverified; its native catalog adapter remains unavailable.

Numbered entry contract reread before installation: items 4/9 retain Jordan's accepted
project-open native-menu entry and its existing repair. This candidate does not change
workspace entry, native return, dragging, band ownership or panel placement (items
1–3/5–8/10–12). Existing assembled fixture evidence and live gaps remain, especially
workspace vacancy/GPU painting and physical event ownership. No new acceptance is
inferred for those flows from these UI tests.

Next live check: after loading this candidate, verify the real native command catalog
is available. Same-record alias acceptance is tested; the actual runtime ambiguity
is not yet proved resolved. Then, in a custom profile, click Single press's field,
choose a command from the native browser, and confirm Custom and the top label update.
Assign Double press and confirm the front-edge label; choose Disabled and confirm its
label. Verify Save, Native/custom switching, export/import and restart persistence.
Mode keys expose both directions; modifier selection hides the empty assignment table
without resizing. Hardware execution remains inactive and is not this acceptance test.

Installed runtime remains `66c5474`. Resolve PID 87836 was still running at staging
completion; Jordan was asked to save and close it before replacement. Existing colors,
settings and rollback checkpoints remain untouched. No merge, push or publication.

## November 12 assignment/modifier candidate installed

Loaded runtime confirmed: build `66c5474`, PID 87836, session
`12fc1454-c6cc-4fd4-9fa1-734227d1ed57`, started 2026-11-12T12:38:22.670Z.
Jordan explicitly confirms opening a project and using the DaVinci Resolve menu
opens the desired customization editor. This is accepted; do not keep retesting
or disputing it based on the separate Project Manager fallback. Computer-use
observation also showed the tabbed Keyboard & Speed Editor Customization window.
New assignment/catalog and physical-input acceptance remain separate; no command
or profile was edited during this menu observation.


Jordan authorized verification and installation. Compiled clean source `66c5474`
is installed, runtime SHA-256
`97d0eb134330f8d2168b195cd5cc9516b443d97019146ade9dccdab4ea9a4e8a`.
All 25 installed payload files and the strict bundle signature verify. With
Resolve closed before reopening, all 206 protected files were byte-identical,
including custom colors. The current native-entry/ownership repair is retained.

Exact rollback transaction:
`/Library/Application Support/CineWaltz/OpenGate/Transactions/CB7D63EC-085C-44FE-913D-39A78F8A9162`.
The checkpoint runtime hash matches the previously working native-entry repair
`73e1f6e19d5bed0df110c1eeec1e4c3a04421587a0640ee0c53c115dcd319a13`.
Receipts are in the combined checkout's
`build/speed-editor-assignments-native-repair-20261112/installation-receipt.json`
and `closed-install-20261112-073623/protected-verification.json`.

This supersedes staged-only status below. Installation is verified; loaded runtime,
real command-catalog availability, new UI/profile live acceptance and actual
physical remapping are separate. Hardware remapping remains inactive. No firmware,
keyboard preset, user workspace or color settings were written by installation.

## November 12 native menu accepted by Jordan

Jordan confirms the DaVinci Resolve menu now opens the desired customization
editor. Installed repair identity is `07c349f-dirty-native-entry-repair`, runtime
SHA-256 `73e1f6e19d5bed0df110c1eeec1e4c3a04421587a0640ee0c53c115dcd319a13`;
source subsequently committed as `9d08ed0` in the separate repair checkout.
This supersedes the earlier menu-failure and installed-clean-build statements.
The Speed Editor combined candidate retains that repair as `66c5474`; this work
has performed no installation. Workspace vacancy and hardware ownership remain
open. See the [plan](opengate-input-customization-plan-20261111.md).

## November 12 row/modifier configuration and live layout follow-up

Speed Editor source now exposes all gesture rows and both wheel directions,
explicit Use as modifier, per-row current assignments, retained modifier layers,
and version-2 migration through the existing profile owner. The gray-area and
selection-size repairs remain source-only. Fixture results and module review are
in the [current plan](opengate-input-customization-plan-20261111.md). Physical
remapping is inactive; native event ownership and catalog live acceptance remain
open. Installed color-preserving build is still `07c349f`.

Jordan's 07:11 screenshot reports a large unreclaimed upper workspace region.
This is an open item-8 vacancy/layout failure; right-pinned panels must reserve
space and other panels must fill the remainder. No claim that the Speed Editor
changes repair it. Jordan directed continued Speed Editor work. No installation,
workspace reset, main merge or publication is performed by this follow-up.

## November 12 assignment follow-up — source only

The source candidate adds native command assignment to the existing independent
profile owner and repairs selection-driven resizing/deselection. Guarded command
identities remain separate from labels and keyboard bindings. Assignment/save/
Native-custom/export/import/restart is exercised in an assembled model fixture;
real catalog availability and visible interaction remain live acceptance gates.
Hardware dispatch, modifier layers, repeat and wheel remapping remain inactive.
The installed color-preserving runtime is still `07c349f`; see the current
[plan](opengate-input-customization-plan-20261111.md) for the follow-up ledger.

## November 12 installed profile candidate

Installed `07c349f`; 25 payload files and strict signature verified. All 204
protected files were unchanged with Resolve closed, including custom colors.
Rollback transaction `DF258045-B164-4735-9593-B48ED3CBFE20` restores `cee2ef8`.
Live acceptance remains pending. New command selection in the Speed Editor
browser is not implemented; profile persistence is installed and hardware
remapping remains disabled. See the [plan](opengate-input-customization-plan-20261111.md).

## November 12 Speed Editor persistence candidate

Jordan prioritized independent Speed Editor save/import/export and restart
persistence before testing an alternate physical key assignment. The profile
owner and device preset UI are implemented and pass isolated round-trip,
separate-process restart, invalid-data, backup/failure and UI Save/reset checks.
Native hosting, caller flow, native-entry and both quit regressions also pass.
The menu candidate now covers actual Qt Cocoa synchronization and hidden merged
rows; visible Resolve menu acceptance remains open. The native command model
exposes a record pointer, so browser assignment requires verified identity/lifetime
before enabling it. No hardware dispatch, inspection capture or monitor is enabled.
Installed cee2ef8 and custom colors remain unchanged. Full status, module review
and numbered contract mapping: [input plan](opengate-input-customization-plan-20261111.md).

## November 11 native menu follow-up and keyboard-only merge scope

Jordan accepts the other UI fixes but reports the native application-menu entry
still opens the original dialog on installed `6cfb407`. Entry parity remains open.
The Mac adapter's explicit-target requirement excluded Qt's nil-target responder
chain. The correction stays within the platform menu adapter, reuses the existing
panel callback, preserves native fallback/validation and adds bounded routing
diagnostics. The extended native keyboard route fixture passes, including target
refresh and teardown. There is no new state owner, profile writer or shared/Windows
interface change. This correction has not yet been installed or live-accepted.

Merge discussion covers only `feature/keyboard-customization-panel-20261111` and
`fix/input-customization-panel-20261111` keyboard/Speed Editor work. Both inherit
non-keyboard history: isolate the keyboard commits and review shared panel
dependencies against current main before proposing the merge. Clip-color changes
and the combined keyboard/color trial are outside this approval. No merge occurred.

## November 11 UI repair installed checkpoint

Jordan quit Resolve and authorized installation. Clean source `6cfb407` is now
installed and loaded in PID 76286, session `71c5c7d9-4708-49b6-b061-b06ff970fe2a`.
Universal runtime SHA-256:
`cd25bbb174b84c06636b6fc1e1153ab46897036d7e61c5b1b84ce122120af1ed`.
All 25 managed file hashes and strict signature verify. All 203 protected files
were byte-identical across installation while Resolve remained closed; custom
colors and settings were preserved. The installer/exact rollback rehearsal passed.
Transaction `37150516-6721-40CB-84B6-AAF82B37314F` restores the prior `954a467`
installation. Earlier rollback transactions remain available.

Source and this checkpoint are on the isolated feature branch; no main merge or
release publication. Runtime loading is verified; native menu/Command–Shift–K,
Panels/toolbar parity, current-display maximize, expanded Close/recall and actual
restart geometry still need Jordan's live acceptance. The UI automation service
failed during shutdown; Jordan quit normally and no automated live acceptance is
claimed. Device profile persistence, physical input inspection and hardware
remapping remain later gates in the planning document, not installed capabilities.

## November 11 UI repair source and fixture checkpoint

Final review found that retaining a hidden editor's active expansion transaction
would intercept timeline tilde. Hidden expansion is now a saved preference, with
the global transaction released until recall. The geometry serializer preserves
that field, and toolbar checks update immediately on visibility changes. The
expanded-hide -> expand Timeline -> restore Timeline -> recall editor sequence
and saved-hidden startup now pass, alongside the broader native-entry regression.

The [repair checkpoint](opengate-input-customization-plan-20261111.md#ui-repair-checkpoint-after-planning-consolidation)
implements expanded Close as retained hide/recall, saved normal-frame plus
expansion state, the third toolbar toggle next to Program Monitor, the agreed
gesture preview, an AppKit application-menu adapter, and Edit-scoped Command–Shift–K.
The native entry failure was reproduced directly on installed `954a467` without
editing the project. The saved native shortcut remains Command–Option–K; the
additional Command–Shift–K does not replace its Fairlight assignment.

All four focused/regression suites pass. The assembled fixture initially caught
the recall path still restoring expansion; that path was corrected and retested.
Native AppKit behavior is tested in an isolated process. These changes are not
yet installed or live-accepted; no main merge or hardware mapping activation.
The previously interrupted preview edit is now incorporated and fixture-tested.

## November 11 Jogwheel behavior planning consolidation

The [customization plan](opengate-input-customization-plan-20261111.md#button-actions-jogwheel-mode-and-native-per-gesture)
now records Button actions versus persistent Jogwheel mode; Native at each
gesture; conditional mode help and inspectable dropdowns; temporary hold + turn
versus persistent activation of the same function; zoom, edit/marker navigation,
X/Y position, selected-clip frame nudges and audio level; explicit targets/units;
and reuse of Jog's natural response with appropriate sensitivity before inventing
curves. Profile round trips, mixed native/custom gestures, operation lifecycles,
undo and motion/queue handling remain acceptance gates.

This consolidation is documentation-only. The interrupted dropdown-preview edit
in `src/core/speededitorcustomization.h` remains uncommitted and unvalidated; it
predates the final terminology and per-gesture Native clarification. It is not
part of this documentation commit or the installed build. No new hardware
capability, installation, live acceptance or main merge is claimed.

## November 11 entry-point correction and input-focus contract

Follow-up: Jordan proposes a third, remembered show/hide toggle beside the
program viewer and reports expanded Close restores the panel instead of hiding
it. Source inspection confirms the expanded Close event calls restoreExpanded
before ordinary hide. The plan records immediate retained hide, expanded recall,
preservation of the normal frame for tilde restore, and synchronized visibility
across all entry points. Viewer placement is proposed; the close fix and third
entry are not implemented or installed by this documentation update.

Jordan reports that the promised two-entry experience is not delivered. The
source/fixture evidence below does not establish that live flow; entry parity is
open and needs reproduction and repair before it can be reported working.

The updated [implementation order](opengate-input-customization-plan-20261111.md#implementation-sequence-and-module-boundaries)
puts installed UI/entry acceptance first, independent profile round trips next,
then verified shared device state and event ownership, focused-editor inspection,
an optional observation monitor, and finally selective remapping. Physical input
in the focused editor must select/show controls without timeline actions. With
timeline focus, the monitor observes normal execution through that same state
owner and shows mode/command feedback. Selection, physical hold and persistent
dial mode are distinct. These are requirements, not features claimed installed.
This update changes documentation only; the installed runtime remains unchanged.

## November 11 input-panel corrections installed

Jordan explicitly authorized installation of the UI corrections. Clean source
`954a467` is installed and loaded in Resolve PID 74126; runtime SHA-256
`0b0315d2e547e5fd6efe15fe0b8d89c30d3f67a97d6551a775acb440b0888b68`.
All 25 installed file hashes and strict signature verify. The input, caller,
native-keyboard-entry and native-entry-flow fixtures pass. The initial broader
expansion regression was corrected by enabling screen expansion only for the
independent input editor. No color source files changed from installed `63abf9a`.

The installer/exact rollback rehearsal passed. Transaction
`6A5CDDC6-0AEE-47E8-8939-4009EBD5EE41` restores the preceding `048017e4…`
runtime; the original `35ef8ec2…` rollback remains preserved separately.
203 protected files were captured with Resolve closed. Resolve had already
reopened before post-install verification, so closed-session equivalence is
not claimed. Read-only comparison after reopening found only `Workspace.json`
different; palette and all other captured files matched. No project/color edit
was performed by the installer.

Native Keyboard Customization menu/assigned-shortcut routing and Panels have
source and fixture coverage, but Jordan subsequently reports the two-entry flow
is not delivered; it remains unresolved. Actual native entry, labels, pointer anchoring,
selection clearing, current-monitor expansion and restart persistence remain
live acceptance checks. Jordan requested main integration only if the UI passes;
no merge has occurred. The fixes are pushed on their isolated feature branch.

## November 11 additive keyboard preview installed

Jordan explicitly requested adding the keyboard branches while preserving the
installed color behavior, custom colors and an exact rollback. The combined
candidate is installed: runtime SHA-256
`048017e43c42aec13bfd146d21225c4c20002131daf0d3a3a9672a5b2065b499`.
All 25 installed file hashes and the strict bundle signature verify. All 203
protected settings/palette files matched the closed-session checkpoint before
Resolve reopened. No project command or color reassignment was performed.

Rollback transaction: `580BA32A-9968-48A8-97C2-623F231A4DFB`, under
`/Library/Application Support/CineWaltz/OpenGate/Transactions/`. Its
`Restore Previous OpenGate.command` restores the exact `35ef8ec2…` installation.
The install/exact-rollback rehearsal also passed before the real installation.

Color provenance is recorded in
[the preserved baseline review](opengate-keyboard-color-baseline-20261111.md).
The combined input-customization and color-assignment fixtures pass; universal
Mac compilation and signing pass. Resolve reopened as PID 69170 and OpenGate
startup events are present. Actual native editor scaling, Save/Cancel and device
preview acceptance remain Jordan's live test. Device mapping/profile writes
remain disabled. Original Resolve Keyboard Customization menu parity is still
pending; use the Edit page's Panels entry for this preview.

The binary was compiled from this combined source before committing, so its
embedded build label is `809c747-dirty`; the SHA above and retained source audit
identify it. The keyboard-only branch at `5a1a0fa` is pushed to personal GitHub.
No main merge or release publication occurred.

## November 11 input-customization preview checkpoint (before installation)

A separate feature candidate preserves the actual native keyboard editor inside
an existing managed panel session, with a physical Speed Editor preview tab.
Universal Mac compilation and hidden session/diagram checks pass; actual native
factory invocation, painted-key scaling, catalog coverage, Save/Cancel and quit
remain live checks. Device mapping/profile writes are disabled, and the native
Speed Editor command category is not registered. Original Resolve menu entry and
inner-tab/restart draft restoration remain gaps. See
[the plan and acceptance mapping](opengate-input-customization-plan-20261111.md).
No installation or change to the other thread's live color runtime occurred.

The size-persistence follow-up keeps this owned panel active in Native and
OpenGate modes, preserving its frame and scale through preset selection and
Native return. The caller harness exercises the actual coordinator and existing
settings store with a fixture native editor. The universal preview build and
strict signature verify; actual Resolve relaunch remains unverified. The explicit
local preview build flag makes the experiment available on ordinary relaunch.

Installation is blocked on the color task's live-session/source handoff. That
task is paused at an approval prompt. Its installed `35ef8ec2…` runtime contains
uncommitted color work absent from this feature branch; its latest worktree also
contains newer unsuccessful reader experiments. Do not replace that runtime
with this older-base feature binary or silently ship the newer color experiments.
The requested handoff must identify a combined source baseline and release the
live Resolve session before the already-authorized installation proceeds.

## November 8 current checkpoint

The explicit native history action/erase trial has not executed cleanly: its
first setup was interrupted by shortcut input. A new external input-evidence
guard distinguishes this from metadata/history failure. A real application-quit
Metal abort was captured and repaired in isolated source by saving without UI
refresh and abandoning restoration callbacks on quit. Native/floating quit,
ASAN, queued post-controller callbacks, assembled entry and retained
Close/restart/Native-return fixtures pass. Actual Resolve quit and color history
still need a fresh, untouched disposable test. Ordinary paints do not yet save
assignments. Current installed source remains `18153f7`; the quit repair is
integrated source-only. See [current evidence](opengate-color-manager-update-flow-20261105.md).
No feature-completion, Windows parity, main merge or publication is claimed.

## November 7 current color gate

Canonical per-instance save/reopen and DRP reimport pass in an owned audio
fixture; ordinary UI paints still do not save assignments. Corrected native
history tests now reach Undo: the tested implicit compound leaves paint B instead
of restoring A. Abort likewise leaves B while restoring native Orange to Blue.
Both disposable projects close; working projects are untouched. The explicit
per-key native action/erase candidate has offline guards and independent ABI
review but has not executed. Current installed `070ce9f` retains all prior
checkpoints; 25 managed files/signature and 203 protected files were verified at
installation. Exact results and remaining gates are in
[the color update checkpoint](opengate-color-manager-update-flow-20261105.md).
No user-flow completion, platform parity, merge or publication is claimed.

## Native Color Manager development — November 3, 2026

November 5 source/fixture follow-up: visible Update/Revert, committed-swatch
propagation to existing clips, explicit clip-over-track display precedence and a
clickable live color picker are recorded in
[the update-flow checkpoint](opengate-color-manager-update-flow-20261105.md).
This is not an installation or a project-persistence/native-history acceptance.

Jordan confirmed visible Red paint in OpenGate, but reports project-reopen loss,
incorrect checkmarks, native shortcut replacement and UI-mode parity gaps. The
installed `660cdfd` is retained. The new `feat/color-manager-paint` branch contains
a native Qt preset editor, generic preview, safety policies and existing-panel
integration; it is not a finished project-color transaction or installation.
See [the implementation/evidence checkpoint](opengate-color-manager-implementation-20261103.md)
and [agreed color task list](opengate-color-system-plan-20261103.md). All existing
non-color issues remain open. No merge to main or package publication.

## Persistence extraction review — 2026-10-25

Active worktree: `workspace-persistence-owner`, branch
`refactor/workspace-persistence-owner`, based on retained-close `2ecb46e`.
No installation changed. Last verified installed checkpoint remains `ee078c2`;
this does not establish current loaded process identity. Details and numbered
entry-flow coverage: [persistence extraction](opengate-workspace-persistence-20261025.md).
Mixer is a neighbor of Timeline and follows the same Panel rules. Maximized
contents must fill their available area without clipping. These clarified
requirements are documented, not claimed repaired by this extraction.

## Bounded loading experiment — 2026-10-24

Current installed payload remains 2642b15: all 54 files verified read-only.
Resolve is closed; latest session ad6840d9 records clean shutdown. Historical
installation claims below are superseded by these receipts and the current
handoff. Existing same-build native/floating/embedded controls are not repeated.

Isolated experiment/native-stash-visibility changes only the parked native tree's
visibility under an explicit launch flag, clipping it out of the unchanged full
managed arrangement. See native-stash-visibility-experiment-20261024.md for executed
paths, falsification, failed-patch differences and acceptance gaps. No loading
repair or architectural constraint is established. Hidden Source reveal, native
picture acceptance and blink remain open. Find/Match Frame remain separate.
No installation, live input, Resolve termination, merge, push or publication.

## Independent Claude review reconciled — 2026-10-23

Archived the supplied read-only report and its SHA-256 under
build/regression-evidence/claude-review-20261023 in the investigation worktree.
Its conclusions were checked individually, not adopted as established causes.

Verified: floating Source ancestry in working001 and failing 9eb69c5 has the same
shape (stack -> floating host -> main). This refutes reparenting being invariably
incompatible with loading. It does NOT prove Source-side state is equivalent or
exonerate hosting interactions. Working001 has 10 native Source contexts, 6 grouped
contexts and 2 floating contexts; the saved empty native_arrangement is a point-in-
time snapshot, not proof of one configuration throughout the session. No specific
successful load was correlated to those two floating snapshots. The Media Pool
wrapper/transfer/managed-ownership differences remain a strong isolation target.

Verified: 3bde0f7 changes toggled handling from reveal-on-divergence to scheduled
checked-state synchronization. Find setting that toggle is not captured, so this
remains a mechanism hypothesis. The report's claim that next-turn revelation
explains eb59502's failure is likewise unproven. Do not reverse the toggle rewrite
and reintroduce the documented Media Pool/Index feedback loop.

Verified: ResponsivenessProbe excludes UiMainWindow in its receiver filter.
Cross-layout ui.responsiveness samples therefore have different coverage; this does
not invalidate separately scoped ui.work measurements. Stage destination_lookup
contains the expensive native window-list query, but no substage timing separates
that API from the rest of target resolution. Do not claim all measured stage time
is the API cost. Crash breadcrumb/file flushing costs remain unmeasured. Avoid
per-drag z-order caching without handling external window/occluder changes.
PanelMenus::ownerOf's full scan also rejects conflicting attached owners, even
when its parent walk found one. An early return would change that safety behavior;
it is not an automatically safe optimization.

Corrections applied only in sibling native-loading-routes (not installed):
- Runtime inventory lists each candidate method, signature/type or absence on
  clip view, player and UiConformerPanelImp. Native handler execution is explicitly
  unobserved; slots are never invoked or treated as observable signals.
- Existing coalesced subtree discovery now observes lazy-created targets. Fixture
  creates a player after initial scan and checks a single explicit missing-method
  inventory, without another main-window Show.
- Trace-off returns before new navigation event casts/ancestor walks. Process-wide
  Resize tracking removed. Added trace does not provide resize latency measurement.
- Media Pool toggled observation logs emitted value and current value, then checks
  next-turn state. Fixture confirms visibility of a signal-blocked reversal without
  changing native input behavior. This is not proof Find follows that path.
- check-native-loading-coverage.py requires an explicit session and connected
  request/content signals plus conformer method inventory. It exits 2 on the installed
  old trace, correctly identifying missing coverage instead of missing loading.
  Even a passing gate does not prove a signal reached its handler or rendered a clip.

Hidden fixture passes tracing on/off; native input delivery/acceptance is preserved,
clip payload is absent, lazy observation and toggle state reversal are recorded only
when opted in. Source page observer absence in old logs was expected because that
observer was not in those binaries; it is not independent proof of attachment failure.
Existing source.presentation.boundary already contains stack selection snapshots.
No new software installed, no settings changes, no live inputs, no Resolve termination,
and no upstream push. Prior built diagnostic binary is superseded by the revised
source/build; do not install the earlier binary as though it contained this review.

Next discriminating live test: first pass the observation coverage gate. Hold Source
hosting fixed while comparing Media Pool native versus transferred ownership, and
capture double-click/drop separately. A fresh native starting state matters: returning
from a managed layout may retain state, so two failures do not automatically falsify
Media Pool ownership as a contributor. Capture named Find independently with toggle
state; Show Media Pool is not a substitute. Timing trials use baseline diagnostics
with added loading trace off and corrected measurement scope; causal trace-on trials
are not a latency benchmark. No causal repair is yet demonstrated.

## Independent investigation and next discriminating test — 2026-10-23

Installed runtime remains 9eb69c5. No new install, settings change, Resolve
termination, project input or upstream push occurred in this investigation.
Jordan additionally reports that 0.0.1 felt faster across many interactions.
Preserve this as a reported responsiveness regression, not a controlled benchmark.

### Loading observations prepared, not live-verified

Isolated branch diagnose/native-loading-routes (sibling native-loading-routes),
based on installed 9eb69c5, adds passive observations inside the existing
InteractionDiagnostics and ViewerDiagnostics. OPENGATE_TRACE_NATIVE_LOADING=1
opts into input drop/double-click delivery, runtime-confirmed native signals
PlaceClipOnSourceViewer / DragEntered / DropTriggered / MatchFrameTriggered,
CurrentItemsChanged / CurrentTitleChanged notifications, selected Source stack
page, ancestry, and coalesced show/hide/resize/reparent counts. No private native
method is invoked and no clip or MIME payload is read. Detailed observations
are off by default. Loading snapshots avoid allWidgets scans, layout size-hint
queries and forced immediate file flushing. Signal availability/connection is
recorded, so missing instrumentation must not be mistaken for missing emission.
Existing ordinary diagnostic behavior remains; trace-off is not logging-off.

Hidden interaction fixture passes with tracing enabled and disabled: native
receiver still gets its drop and double-click and accepts them; trace-off omits
new delivery records; clip payload is absent. Production translation unit passes
arm64/x86_64 syntax checks. These tests do not validate Resolve signal emission,
correct clip identity, rendered pictures, or visible flicker. Native content-change
notifications deliberately say clip_identity_verified=false. Sequence/timing links
are temporal observations, not proof that one event caused another.

Next live capture, once a diagnostic build is reviewed and installed: use two
visually distinct clips and record double-click and drop with Source in Native,
managed side-by-side and floating states. Separate tabbed Match Frame and named
Find in Media Pool. Reuse all existing reported failures; this capture is to obtain
missing internal events, not ask Jordan to reconstruct prior results. For each
input identify delivered event -> available/emitted native request -> content
notification -> selected page/visibility/owner -> actual displayed clip. A missing
native request narrows input routing; a request with no content notification
narrows downstream handling; content notification without the correct picture
leaves identity/presentation unresolved. Do not synthesize a native call or another
reveal callback from any of these outcomes alone.

### Responsiveness evidence and limits

Current session a3b86445-e438-417c-bd10-f8832da240ed contains workspace presentation
sections with median 197.48 ms / max 270.03 ms (5 samples), group drops median
183.74 ms / max 289.96 ms (6), workspace saves median 53.87 ms / max 169.87 ms
(106). These are scoped code durations, not end-to-end or GPU latency. Working001
also contains slow operations. Captures differ in gestures, layout, idle time and
session coverage; overall event-rate comparisons are invalid as a speed ranking.
Evidence: build/regression-evidence/responsiveness-comparison-20261023.json.

The buffered diagnostic sink and immediate click/request flushing already exist
in 78ae2ac; their presence is not a newly introduced cause. ViewerDiagnostics is
also nearly identical between 78ae2ac and v4. Changed event frequency, snapshot
volume, new layout work and interactions remain candidates. Measure the same
build/action with added trace off/on before attributing delay to this instrumentation,
then compare equivalent operations against 78ae2ac. GPU presentation and visual
blinking still require visual evidence. No performance improvement is claimed.

### Separate Mixer repair

Sibling v4-mixer-expansion-width starts at exact d749352. Captured native
frameEditAudioMixer maximum width is 864 while expanded host width is 1728,
consistent with Jordan's screenshots. The assembled first-open fixture reproduced
the cap failure before the change. A narrow temporary expansion lease removes only
that Mixer container cap while expanded, restoring its exact original maximum on
restore/session deactivation. Existing track sizing is untouched. The same fixture
passes after the change, including retained control interaction and restored cap.
Logs: sibling build/macos/mixer-width-before-unsandboxed.log (exit 1) and
mixer-width-after.log (exit 0). Initial sandbox attempt could not create Qt windows;
unsandboxed hidden runs are the behavioral results. Not installed, not live-accepted,
and not combined with a speculative loading repair.

## V4 viewer-parent diagnostic candidate — 2026-10-23

Preparation only; no installation, uninstall, Resolve termination or push.
Jordan requests a v4-based diagnostic trial and later a full uninstall/install,
with status updates and preserved settings/rollback. Installed October 21
32e3be1 remains untouched. Its Find/hotkeys work, but double-click loading and
the expected viewer experience fail. 78ae2ac is the working loading reference.

This isolated branch starts at exact public v4 d749352. The sole production
change removes added Source/Program scroll wrappers (50f7498), keeping native
minimum sizes and existing session/group ownership. Media Pool wrappers, root
layout ownership, slot suppression, toggle synchronization, grab zones, magnetic
groups/tabs, native commands and the shared Windows foundation are unchanged.
Rejected eb59502 and subsequent controller-ownership experiments are excluded.
Narrow viewers intentionally lose the added overflow scrollbars in this trial;
that is a diagnostic tradeoff, not a proposed final product regression.

Purpose: determine whether removing viewer wrappers on v4 changes actual
Media Pool double-click loading. A pass implicates this presentation boundary
but still needs controlled confirmation; a fail leaves Media Pool wrappers and
embedding/suppression unresolved. Find and tab selection are recorded separately,
not promised fixed. No fixture may claim native clip loading or GPU success.

The current work is build/fixture/package preparation only. Displayed fixtures
require Resolve closed; they must remain pending while it runs. Full uninstall/
install must preserve user settings and native mappings and retain byte-verified
October 21 rollback. Re-read the numbered entry contract before readiness review.

## Panel/stack docking and tab titles — 2026-10-22

Isolated repair derives section targets from the existing retained split/tab tree.
Individual panel edges retain their own bounds. Each section has bounded edge-center
handles on all four edges, with nested handles inset and a neutral halo. Preview
and release use the same subtree target. No whole-main-window or desktop target
is introduced; stale section targets reject before mutating session ownership.
Native and floating groups reuse their existing insert/rebuild/recovery paths.

Focused hidden checks pass individual and stack edges, subtree insertion in both
native and floating groups, invalid targets and Native ownership recovery. The
assembled first-open fixture passes the floating Media Pool -> whole vertical
stack release callback through PanelControls. Displayed window-stack hit testing
and combined clean matrices remain pending; no live docking acceptance claimed.

Jordan's screenshot/saved tree identifies a Program Monitor + Mixer section
inside a tab with Source Monitor. The old builder requested a leaf title for
that section's empty leaf ID and displayed Panel. Section titles now compose
actual registered panel names, with full tab tooltips. Individual titles retain
their own names. No parallel content UI, preset reset or duplicate title strip.
## Fresh-profile startup repair in progress — 2026-10-22

The live fresh-install session 0ee4e682 failed automatic assembly at Index.
Native visibility logged target_visible=true at 16:30:38.303 UTC, but deferred
readiness timed out at 16:30:39.254. Manual Resolve Layout selection restarted
assembly and mounted it. Revision 2 was withdrawn as a draft; no settings or
installed helper changed. The supplied installer default profile was correct.

An assembled hidden fixture now models Index briefly visible during activation
and hidden on the next native turn. The original source fails to assemble;
the repair acquires immediately after native activation when already ready.
Startup waits are event-driven and allow a 10-second deadline for delayed native
creation, retaining the default one-second deadline for ordinary requests. A
1.5-second delayed Index fixture passes and asserts one activation, not a retry
click loop. Full clean verification follows. Docking-scope work stays separate.

## Mixer repair verification and replacement release — 2026-10-22

Runtime e3caabf7761cf39830b489c708af3f8fe98cabb5 is merged and pushed to main.
The universal Mac helper/bootstrap/launcher build passes. Clean, unchanged-source
receipts in the reversible-prototype-installer worktree:
- build/macos/verification/e3caabf776-hidden-20261022T155441Z/receipt.json: 44/44.
- build/macos/verification/e3caabf776-displayed-20261022T155515Z/receipt.json: 9/9.

The numbered entry contract was reread. Repair coverage addresses native title
entry and ownership (8/9), temporary pointer maximize/restore (4/7), and the
assembled sequence (12): first-open nested Mixer -> pointer maximize/restore ->
title drag before placement-button use -> float -> hide/recall same host/frame ->
maximize/restore -> mount beside Source -> readable mounted title -> pointer
maximize/restore -> native-title detach -> dock -> Native ownership restoration.
The same fixture retains first-launch/unsaved restart, immutable Resolve Layout,
independent bands, page return and Native/OpenGate transitions. Named save/update
and other panel regressions remain covered by the passing existing suites.
These are synthetic fixtures; native GPU rendering, physical/remapped keys and
this exact repair inside Resolve remain live acceptance gaps. Jordan accepted the
previous Mac pass overall, with the reported Mixer failures; that is not live
acceptance of e3caabf. No new helper has been installed by the agent.

Windows run https://github.com/jordantetewsky/OpenGate/actions/runs/39809501592
passes compilation, shared/native fixtures and installer packaging at e3caabf.
Windows managed-workspace parity is still incomplete and disclosed prominently.

Apple accepted the replacement Mac package, with stapling, Gatekeeper and full
archived-payload hash verification passing. First 0.0.2 prerelease withdrawn as a
draft. Replacement: https://github.com/jordantetewsky/OpenGate/releases/tag/v0.0.2-prototype.2
Both published installer downloads were retrieved and checked against SHA256.
Version remains 0.0.2; tag, source/build identity and checksums distinguish revision 2.
Presets, settings, projects/media and the best known live installation are retained.

## Mounted Mixer interaction repair — 2026-10-22

Jordan accepted the overall 0.0.2 experience and authorized merging the existing
prototype baseline: local main is 76f0eb4. The first 0.0.2 prerelease is withdrawn
as a draft pending its replacement; installed/runtime source remains 13ae93d.

Live session 6c834dab logs title presses/movement without panel.title.drag, and
backtick expands Timeline after Mixer-title interaction at 15:17:07/15:19:50 UTC.
Detached Mixer expands/restores successfully. A regression using an empty-base-text
elided QLabel fails against the original title recognizer (exit 5), and passes
with canonical native-title recognition and bounded text hit-testing. The earlier
fixture only used a QWidget title and exercised dragging after a placement-button
cycle; those checks were insufficient for the reported native label variant.

The isolated repair uses existing title-gesture/session modules and a small shared
nearest-ancestor pointer-target helper. PanelControls becomes shorter. Header
wiring uses the existing panelSurface lookup after ownership transfers. Native
Mixer's title gets a drag tooltip; no replacement content, duplicate title strip,
new panel implementation, layout preset change or settings reset is introduced.
A displayed assembled fixture passes pointer-based nested Mixer maximize/restore;
additional remount/title/restore coverage and clean matrices follow this commit.
These are synthetic fixtures, not acceptance of the repair inside live Resolve.
Windows managed-workspace parity remains incomplete; its baseline build and
installer checks passed previously. No new helper has been installed.

## Developer ID distribution preparation — 2026-10-22

Resolve is closed. The displayed matrix at 59a1d6d passes 8/8, clean/source
unchanged, and production src is identical to runtime 13ae93d. Together with the
44/44 hidden receipt this permits packaging the exact runtime; live Resolve and
uninstall/reinstall acceptance are still open.

Usable Developer ID Application and Installer identities are available for the
same team. The existing CineWaltz notarization Keychain profile authenticates;
no OpenGate-specific account, password or profile is required. The earlier extra
credential setup was unnecessary. No secret values were read or stored in source.

Packaging now has a focused signing/notarization module: sign each native code
item with Developer ID, hardened runtime and secure timestamps; sign the outer
installer; submit using a named existing Keychain profile; require Accepted,
staple and validate the ticket, and assess the final installer with Gatekeeper.
Signing changes signature bytes, so both source and distributed runtime hashes
are recorded, and the complete archived payload is checked against signed hashes.
Normal distribution packaging requires signing and a notarization profile. Local
candidates remain explicitly distinguishable. Fixture tests verify rejection of
ambiguous/mismatched identities and rejected notarization, plus the required
accepted-ticket/Gatekeeper path; actual Apple acceptance follows separately.

GitHub push/publication remains on hold. Windows integration remains incomplete;
its manually dispatched build workflow is local and no Windows artifact exists.

## Local candidate archive built — 2026-10-22

Runtime 13ae93d; packaging source 0e4461c. The local, unpublished Mac package is
build/macos/candidates/0.1.0-prototype-13ae93d-pkg0e4461c/
OpenGate-0.1.0-Candidate-macOS-13ae93d-pkg0e4461c.pkg.
SHA-256: 404f7038ea5c44c374d199fac82347748fdabfba3a152499224dee0e75170ca3.
Every archived payload file matches its staged hash, and macOS Installer's
read-only showChoicesXML inspection accepts the archive. Displayed tests and live
Mac/Windows runtime validation remain pending. It is not an install-ready or
published release. Candidate notes explicitly describe these limits.

The four pkgbuild "write: Permission denied" warnings persist outside the sandbox
and reproduce on an unrelated one-file package. They are not specific to bundle
inference or this payload. Tool exit is zero; archive integrity and Installer
choices pass. The warning remains recorded in build/macos/candidate-review.json.
Installed helper hash remains the accepted a7ce036 hash; no install/profile reset,
project/media modification, push or publication occurred. Jordan holds publication
until Resolve is closed and local installation checks are completed.

## Local installer candidate preparation — 2026-10-22

User requests a double-click download/install rehearsal and explicitly holds push
and publication until Resolve is closed and local checks are completed. A local
candidate package may be generated with displayed/live checks explicitly pending;
normal release packaging continues to require matching hidden and displayed
receipts. Do not present the candidate exception as a passed verification gate.

Clean Mac runtime 13ae93d1a29f8ea64a5f344da9e9623d28ac15df passes 44/44 hidden
fixtures, source unchanged. Universal helper, I/O bootstrap and launcher build.
The earlier e25e5d0 matrix passed its suites but source changed mid-run, so it is
not an installable verification receipt. The expanded Mixer shortcut fixture's
missing active-window setup was corrected without weakening the production guard.

Branch build/reversible-prototype-installer reuses the existing packager with
focused input-validation, payload, transaction, legacy-loader and support-export
modules. VERSION supplies 0.1.0; runtime and packaging commits identify each build.
No existing profile is reset. Fresh seeding selects immutable Resolve Layout and
includes only the optional Jordan Tetewsky Preset. Newer schema writers are
rejected rather than rewritten; arbitrary historical/future downgrade compatibility
is not claimed. Applications/OpenGate Tools provides support export and uninstall.

Tests pass: real staged universal payload and complete file hashes; current preset
seeding and existing/partial profile preservation; real transaction scripts against
an isolated root for upgrade/reinstall/downgrade, corruption rollback, interrupted
recovery, newer-schema rejection, exact obsolete-command retirement, uninstall/
restore, unrelated workflow preservation and unchanged user-preset bytes; JXA
support export excluding private project/path/nested fields; release evidence
rejection for missing displayed checks, changed source and empty/failed suites.
Tests do not establish actual macOS Installer rollback, native Resolve return after
uninstall, first-user live rendering, Gatekeeper prompts or performance.

Read-only inventory found two prior OpenGate retired loader bundles still under
Resolve's I/O plugin directory. Their scanner behavior is not established. The
candidate transaction recognizes only timestamped retired directories with an
OpenGate build manifest and both expected loader binaries, checkpoints them, and
moves their active-tree copies out only when installation completes. Recovery
retains their exact prior state. No live files have been moved by development.

Support reports are local/user-exported and contain selected runtime fields,
installer phases and version metadata, not raw logs or project/media contents.
The candidate notes explicitly state that this runtime is not yet live-validated
inside Resolve on macOS or Windows, and no Windows artifact is supplied. Windows
managed-workspace integration is still incomplete. No push, release publication,
installation, profile reset or project/media modification has occurred.

## Mixer native title candidate — 2026-10-22

Branch fix/mixer-native-title-drag contains the menu optimization and shared Panels
extraction. A new assembled first-open fixture models lblMixerMeter under
frameMixerMeterTitle as a custom QWidget rather than a QLabel. It fails before the
repair at custom native Mixer title drag; the unchanged placement-button test
passes. The adapter now recognizes only this captured title identity, subject to
the existing shallow-header and gesture checks. No overlay, new host/session,
header strip, alternate Mixer alias or central controller growth.

Initial repaired first-open and title-gesture fixtures pass; expanded Mixer recall,
maximize/restore and ownership assertions are being checked. Universal helper
compilation passes; final clean-commit build and broader verification follow.
This is a candidate for a specific demonstrated custom-title gap, not proof that
it explains every screenshot/control-lifetime issue. Actual native title dragging
and GPU content remain live gates. Existing installed a7ce036 is unchanged.
## Windows build preparation — 2026-10-22

Branch feature/windows-workspace-parity now prepares a manually dispatched Windows
MSVC/Qt baseline build, the existing backend fixture checks, and a new shared
WorkspacePanelCallers regression. It does not package/publish or claim the older
Windows controller implements the managed Mac workspace. The shared regression
covers floating hide/recall identity and geometry, inactive-tab selection without
relocation, page-change cancellation and unavailable panels.

The GitHub API confirms Jordan's repository has no registered workflows. The new
workflow remains local: pushing/registering/dispatching it is not yet authorized.
No Windows compilation has occurred. A Windows build environment is required
before the native workspace/session port can be compiled and iterated safely;
shared Qt checks on this Mac are separate evidence, not Windows acceptance.

## Delivery requirements added — 2026-10-22

See opengate-prototype-delivery.md for the ordered implementation/acceptance list.
Jordan requests double-click per-platform installers, version/platform detection,
reversible upgrade/downgrade/removal, preservation of presets, explicit isolated
first-user previews, and user-exported diagnostic reports. Uninstall must return
to native Resolve on reopening. A macOS .pkg is not a Windows executable; offer
separate platform installers with one behavior and version/data contract.
No new installation, publication or claim of Windows parity has occurred.

## Follow-up in progress — menu refresh and Mixer review (2026-10-22)

Branch perf/panel-menu-refresh starts at accepted main e885918. It resolves the
current page once per Panels inventory render and excludes OpenGate-owned menu
mutations from native-command discovery invalidation. Native menu changes still
invalidate discovery; invocation still rechecks current page and availability.
No central controller changes, timers shortened or acquisition parallelism added.

Verification: hidden workspace-menu, native-unmodified workflow-command-menu and
assembled opengate-first-open fixtures pass. Regression checks cover one page
query for 20 panels, owned submenu churn without command rediscovery, and late
native command observation. The sandboxed first menu run aborted because macOS
window services were inaccessible; the unsandboxed synthetic run passed. This is
fixture evidence only: no claimed live restoration speedup and no installation,
main merge, push, package or Windows build.

Mixer diagnosis remains open. The 07:50 widget capture contains a visible
unboundNativeUndock_frameEditAudioMeter beside visible Edit Mixer options. The
unmatched frameTimelineMixer ancestry belongs to a different native variant and
does not establish the cause of the screenshot. Do not alias the Edit session to
that surface on this evidence. Confirm title-drag recognition and control lifetime
in the exact failing state. User's Source Monitor hotkey report was withdrawn.

Windows architecture audit: existing Windows release still runs core/controller.cpp
and SidebarFloatSession; the fuller managed workspace runs through the Mac
PanelControls/session/binding modules. Equal behavior is not implemented by the
current Windows backend. This machine lacks CMake, MSVC, Windows SDK and Windows Qt
development libraries; no Windows compilation or runtime acceptance is possible
with the installed toolchain. Port by extracting the existing Qt workspace modules
behind native adapters, with shared flow tests; do not create a second workspace UI.

## User-approved main baseline — 2026-10-22

Jordan reports the installed caller/Keyframes candidate is working and explicitly
requests: “i really think this is working now. Merge to main”. This supersedes
prior main-merge holds for this candidate only. Record this as user-reported live
acceptance for baseline promotion, not an exhaustive claim that every historical
case, GPU configuration, fresh installation or platform has been validated.

Installed and startup-verified source: a7ce036e5cdfd91cee1ea83232b2a91f122cf342.
Helper SHA-256: 8f9f12816895745cf340b2152c8ce8c744c4c4171ce99b39187b1db73ce58a66.
The clean source passed 44/44 hidden fixtures and 8/8 displayed fixtures; the
successful displayed run used foreground Terminal, with earlier failures retained.
Universal arm64/x86_64 build and signature audit pass. Detailed receipts remain
in the panel-caller-state-sync worktree's build/macos/candidate-review.json and
build/macos/test-install-receipt.json. Profiles, arrangements and native shortcuts
were preserved; the prior installation remains backed up there.

Merge scope: the tested integration/panel-callers-keyframes-live-candidate plus
this documentation-only acceptance record. Preserve isolated feature branches
and the live installation. No rebuild/reinstall is needed for this record.
Push, publication, prototype packaging, Windows implementation/runtime acceptance,
public-identity cleanup and repository migration are separate actions. No pristine
live first-user profile test was performed; the existing active profile was kept.
Resolve Layout remains the first-profile default, with Jordan Tetewsky Preset
available as an optional saved workspace.

Everything below is historical evidence unless superseded by this entry.

## Current integration review — caller state and Keyframes (2026-10-22)

User authorized implementation, isolated feature commits, combined verification
and installation of the correct candidate. Resolve is currently open: do not
replace its loaded helper or terminate it. Installed helper remains 53e23ee,
verified by SHA-256 d7e4c40820665b6e13fc53049296c21dbd6a52b1e4516c433cef5eb68810e6ce.
No merge to main, publication or prototype release is authorized by this repair.

Integration: integration/panel-callers-keyframes-live-candidate, built on 53e23ee.
- fix/panel-caller-state-sync: native checked notifications cannot generate panel
  commands; radio-like checks reflect selected/visible presentation. Header input
  calls the existing controller instead of operating leased native slots. Toolbar,
  Panels and workflow dispatch share the presentation query; queued recalls are
  invalidated across workspace transactions. Placement remains separate.
- fix/keyframes-panel-parity: reuse the native Keyframes btnUndock through a small
  NativePlacementCaller adapter, with the existing panel/session/group/expansion
  controllers. No parallel Keyframes host or content implementation.
- New assembled caller regression fails five checks against 53e23ee and passes
  the repair. A new Keyframes regression reproduced its native tray bypass before
  the placement adapter; repaired checks pass floating hide/recall, tab grouping,
  standalone/grouped maximize restore, page return, process restart and Native
  ownership return. These are synthetic Qt checks, not live Resolve acceptance.

First clean combined matrix: 42/43 passed at 0c8eea9; the manifest test
failed because added acceptance strings were descriptive rather than the schema's
required pending value. Corrected the source lock, preserving the test. Receipt:
`build/macos/verification/0c8eea9347-hidden-20261022T120314Z/receipt.json`.

Additional assembled checks reproduced two gaps and now pass focused repairs:
- Explicit floating placement goes back into the visible managed tree, using
  an existing dock target. It cannot silently return content to a parked slot.
  Grouped placement detaches the member; header doors never invoke this path.
- Native return reflects actual restored native slot visibility, rather than
  retaining OpenGate's last hidden/selected check. Normal Native signals still
  belong to Resolve. This is a state reflection, not another visibility command.
Keyframes maximize now checks exact workspace viewport bounds through all four
band combinations. The separate command-submenu fixture is added to the matrix.
Final clean-commit verification results and build hashes are recorded in
`build/macos/candidate-review.json`, alongside the per-run receipts. Read those
receipts for actual status; the earlier 42/43 run is retained as failure evidence.
Clean 6859e7e hidden matrix passes 44/44. Its first displayed run passes
6/8: panel-groups still expected a programmatic check notification to recall
Inspector, contrary to the repair's explicit intent boundary. That fixture now
asserts no recall on observation, then recalls by explicit activation; it passes
in isolation. The panel-session failure logged native-mouse-up during its synthetic
held-button grouping sequence; isolated rerun passes with unchanged production
input and fixture. Retain both failed and passing evidence. Final clean combined
source with this fixture correction is being verified; do not install from an
incomplete or failing displayed receipt.

Direct synthetic Keyframes title dragging also passes; physical pointer capture
and native custom rendering remain live gates. Displayed fixtures and replacement require Resolve closed.
The native GPU/keyframe content, actual pointer capture and physical remapped-key
behavior need live acceptance. Source/Program visual fit remains live review.

Public labels should be OpenGate. Internal Unbound identifiers/settings paths and
Wolfgang's inherited attribution remain. The exact reported “Unbound Test” label
has not yet been located; do not claim it fixed. Public release cleanup, capability
compatibility checks and repository migration remain separate follow-ups.
Windows implementation/release work follows the user's Mac flow acceptance;
no Windows install is possible here. Future prototype notes must distinguish Mac
live evidence, Windows build evidence and external confirmations.

## Live panel-caller follow-up (2026-10-21 after 53e23ee installation)

Open: Media Pool/Index automatic visibility feedback loop in OpenGate Resolve
Layout, floating Media Pool recall/placement inconsistency, and toolbar checked
states not matching actual presentation (including visible Mixer). Logs from
session 2370aadd-a044-4120-9153-cbecb206ba25 show repeated tab selection between
Media Pool and Index without corresponding input clicks. Do not mark live flow
accepted on the strength of the prior fixture passes.

Add Keyframes to this same acceptance sweep. It is already registered as
frameEditPageKeyframeEditor / KeyframeEditor / contents-session in PanelControls;
registration alone does not establish working native surface discovery or behavior.
Verify its real widget, detach control and title dragging, floating and grouped
show/hide/recall, toolbar/native caller and checked-state synchronization,
backtick maximize/restore, saved placement and Native/OpenGate/page transitions.
Reuse the existing panel/session controllers; do not build a parallel Keyframes UI.
No live Keyframes acceptance has been established.

## Current follow-up: Native to OpenGate restore repair (2026-10-21 evening)

Branch `fix/native-workspace-entry-transaction` includes the viewer toolbar fix.
The installed `dbb5c8d` is still the live build; this repair is not installed,
merged or published. Live acceptance remains open.

Evidence: the installed session repeatedly dispatched Inspector through invisible
`btnEditToggleInspectorInEFTM`, then timed out. The user's visible SSM Inspector
click triggered Resolve's native action; Resolve Layout and Jordan then logged
complete restoration. The recorded hierarchy puts EFTM/DSM in non-current toolbar
stack pages. The new assembled regression reproduced acquisition failure before
the repair (three assertions failed).

Repair reuses the existing native control and workspace coordinators:
- Select the current native toolbar branch, including when the complete band is
  hidden; reject inactive variants. Reconcile a mirrored checked state against
  actual target visibility before one native activation, then await real readiness.
  No Inspector-specific click, native ancestor force-show or new UI layer.
- Suppress ordinary session vacancy/visibility reconciliation during native return,
  and vacancy collapse while the managed plan is still acquiring its panels.
- Keep checkpoint writes deferred through forward restoration and asynchronous
  rollback. Completion is connected to deferred native-plan mounting. Preserve
  the prior selected workspace alongside its layout; selection requests alone do
  not persist. Capture unsaved current geometry before beginning a new request.
- Readiness timeout fails acquisition instead of trying to detach an unavailable
  surface. A superseded forward pass cannot mount after rollback starts. Rollback
  failure blocks checkpoint overwrite and reports its own failure, without recursion.

Focused assembled checks pass for stale checked states, inactive EFTM preceding
SSM, mutually exclusive sidebars, hidden-toolbar restoration, failed managed
restore returning to the prior tree and selection, and failed Native restore
leaving no partial floating hosts. Hidden-band comparison checks tree/tab identity
and split proportions: captured pixel heights grew from [333,332] to [372,371]
when the band was hidden, as required. Coordinator checks cover pending rollback,
rollback failure and save protection. Broader final validation/build receipts are
recorded under `build/macos/native-entry-repair-verification`; fixture evidence
cannot establish actual Resolve initialization or native rendering acceptance.

Required live check after reviewed installation: close Inspector in Original
Resolve UI, select Jordan and Resolve Layout without manually opening Inspector,
repeat with Workspace Toolbar hidden, switch projects/pages and verify the saved
tree, floating placements, selected name and absence of native background leakage.
Confirm both monitor callers are visible and preserve their panels' locations.

## Current follow-up: visible monitor callers (2026-10-21 evening)

Branch `fix/visible-viewer-toolbar-callers` corrects the existing toolbar accessory,
without adding a second toolbar or changing panel caller callbacks. Its controls
used an Ignored horizontal size policy and only a maximum width; the layout could
allocate zero width despite the outer strip having room. Assign the calculated
bounded width to the controls so Source Monitor and Program Monitor are visible.
Existing label/icon/overflow selection remains in place.

The assembled native-entry fixture now checks actual visible button and controls
width. It fails on the previous sizing (one failure) and passes with the correction
(zero failures). This is fixture evidence, not live Resolve acceptance. Not installed,
merged or published. Native-to-OpenGate acquisition/transaction repair remains open;
this toolbar correction does not resolve that separate failure.

# OpenGate task audit — 2026-10-20

This is the current acceptance list reconstructed from Jordan’s requests, source,
installation receipts, branch state and reported live failures. Historical
checklists and build notes are evidence, not proof that this list is complete.

**Task-list review completed; implementation is resuming from this list. Further
installation, publication, merge to main and live-project changes remain on hold.**
Jordan required this review before another install. Do not continue the pending
temporary-project proposal as if it were approval.

## Displayed-test repair — floating restore continuation

The displayed candidate run caught real restore failures: sequential acquisition
only scheduled its next step for a pending managed native plan, so floating-only
workspace/group reload could stop after its first panel. Fixed continuation to
advance while any desired session is still inactive. Pending groups also block
checkpoint replacement, and final group assembly runs the completion reporter.
Focused eleven-panel session, group reload and native-workspace UI suites now pass.
The isolated reliability rerun passes with the application active (prior displayed
run reported inactive state and focus assertions failed). Final clean-commit
combined displayed run remains required. Retain the failed displayed receipt;
no repair from these branches has been installed or merged into main.

## Native-binding fixture correction — supersedes timing-only diagnosis

The clean 978bcce follow-up still failed, so fixed waits were not sufficient.
Inspection found fixture diagnostics, generated workflow scripts and keyboard
presets shared one watched temporary directory. Creating those unrelated files
could invalidate NativePresetBindings before queued dispatch. Production separates
these directories. The fixture now mirrors that separation, isolates legacy
Shortcuts.json too, and retains bounded expected-count delivery and per-key state.
The isolated corrected fixture passes. Production shortcut code is unchanged.
Earlier passing timing-only runs did not establish the cause; retained failure
receipts remain part of the evidence. Final clean follow-up and displayed checks
are still required before installation review.

## Combined candidate verification — review pending

Production source 47f747a: 40/41 hidden suites pass; native-preset-bindings retained
an intermittent synthetic-input failure. Single processEvents / MetaCall delivery
was insufficient: a later preset rewrite could precede queued dispatch. A short
fixed wait also failed intermittently. The fixture now waits for its explicit
expected invocation counts with a one-second deadline while processing events;
negative cases still drain events and assert no invocation. Per-key focus/counter
diagnostics retained. Two isolated runs of the bounded fixture pass. No production
shortcut code changed. Final clean-commit follow-up and displayed suites pending.

Helper, bootstrap, launcher and universal architecture audit passed at 47f747a.
Task scope is still preinstall review, not installation or main merge. Physical
multi-display/project-switch behavior and user preset visual match remain live gates.

## Verification follow-up — display policy and failed acquisition

Combined 6b27fd6 matrix: 40/41 suites passed; panel-commands exposed clamping of
intentional partial off-screen placement on an unchanged display. Corrected policy
preserves that placement and clamps when display bounds change or disappear.
Focused display and panel-command fixtures pass. Native-frame-adjusted fallback
coordinates are recorded separately so automatic saves preserve original identity.

Added rollback on preset acquisition failure: capture prior complete page checkpoint,
release partial hosts and resume that view; clear the request identity before rollback
to prevent recursion. A fixture that disables Media Pool activation passes: prior
Native view returns and no partial floating hosts remain visible. Existing Original
Resolve UI command is unchanged. Final clean-source matrix/build still required.
The multi-display feature currently concerns OpenGate window placement; toggling
Resolve's own native Dual Screen configuration is not implemented or claimed.

## Display-aware workspace follow-up — implementation under verification

Branch feature/workspace-display-placement builds on the viewer-button/preset
branch. Shared display-placement policy records logical screen identity and local
coordinates without assuming two displays. The macOS Qt adapter supplies screen
inventory. Floating panels, groups and primary-window snapshots retain placement;
Qt-maximized state is stored separately from normal geometry. Missing-display
fallback preserves the original record during automatic saves; intentional moves
record a new placement. Legacy coordinates remain readable.

Isolated tests pass four-display placement, negative desktop coordinates, display
reordering/relocation, lower resolution, missing-display fallback, unchanged saves,
reconnect and ambiguous-identity geometry tie-breaks. Physical multi-display and
Windows adapter acceptance are not established. Independent page-state fixture
passes. Assembled flow, final matrix and production build remain pending.
No install before Jordan reviews; preserve the installed main baseline and local presets.

## Toolbar/preset follow-up evidence

Branch feature/workspace-toolbar-viewer-buttons integrates the isolated restore fix.
Existing Source/Program callers are reused, moved into available space in the same
native toolbar rather than the bounded native left-button row. No duplicate caller
or panel commands added. Hidden assembled entry fixture passes readable allocation,
constrained-width overflow, native show/hide, drag and Native-return behavior.

Bundle now contains only immutable Resolve Layout and the captured saved Jordan
Tetewsky Preset (stable shipped id opengate.preset.jordan-tetewsky.edit). Other
local arrangements are untouched. Fresh-profile and prototype-installer fixtures
pass visibility, single user-preset inventory and no-overwrite checks. No package
was built, installed, merged to main or published. Preset rendering still needs
Jordan's live comparison after review. Multi-display work follows separately.

## Follow-up after approved baseline — preset restore failure

Jordan reports selecting saved OpenGate presets or Resolve Layout after a project
switch leaves separate floating panels with the native workspace exposed. Original
Resolve UI recovery works. The best-so-far tag remains a preserved checkpoint,
not a claim that this newly reported case works. No repair installed yet.

Incident logs at 22:01 UTC show Media Pool activation fails, no native-plan assembly
request follows, yet arrangement.restore is logged. The saved Jordan Tetewsky
Preset exists with a managed tree, proportions, tabs and visibility; backed up
locally along with logs. Do not overwrite it or ask the user to rebuild it.

Repair isolated on fix/project-switch-workspace-restore: sequentially acquire
native surfaces so mutually exclusive sidebar activation cannot hide another
pending surface; resolve native callers from the main window (toolbar may be a
page sibling). Resume assembly after each acquisition. Report completion only when
required sessions/groups are ready; preserve last complete checkpoint while pending.
The new deferred-sidebar regression fails against the installed baseline and passes
with the repair. Assembled first-open and restore ordering checks pass. Live acceptance
and broader checks remain pending.

Next requirements: each page retains its own mode/unsaved state; unsupported pages
stay Native; an OpenGate arrangement must not leave native background or placeholders
exposed. Bundle only Jordan's saved preset, retain Resolve Layout. Existing viewer
callers need visibility/overflow review. Multi-display snapshots must preserve screen
identity and placement across n screens with reversible missing-display fallback.
No install before user review; next install must use a backed-up fresh-user profile.

## User-approved baseline — 2026-10-21

Jordan reports installed 32e3be1 is working very well and explicitly approves
merging this basic-flow checkpoint to main, pushing to the personal OpenGate
repository and tagging it as best so far. This supersedes earlier merge/publication
holds for this checkpoint only. This is user-reported live acceptance, not a claim
that every prior case or platform has been tested. Installed source: 32e3be1;
startup helper match and Ready verified. Fresh-profile reset did not complete;
do not claim the current session was a pristine first launch.

Next isolated branch: add Program Monitor and Source Monitor buttons to the
existing Workspace Toolbar. Discuss placement/behavior before implementation;
reuse existing panel commands and native styling. Keep this approved baseline.
Fusion and platform validation remain separate. Private clip-color notes stay private.

## Latest status — 2026-10-21 preinstall repair review

This section supersedes historical “current state” and install-authorization notes
below. Installed helper remains c033f3d, a failed live candidate. Resolve is closed.
Repair branch: feature/macos-opengate-default-flow. Nothing newer is installed.
091268b is the recorded known-best baseline; it is not proven to be the exact build
in the “closest to good” screenshot. Preserve it and all user-state backups.

8621617 passed 39 hidden suites; displayed checks passed 6/8. Panel-groups retained
obsolete independent-Timeline-toolbar assertions and an unsafe narrow-Timeline
expectation. Reliability exposed a real repair defect: the empty-transfer-host
check also prevented ordinary widget recovery after native reparenting. Narrowed
that guard to transferred layouts; the displayed reliability suite now passes.
Updated group assertions preserve the attached toolbar and native painting minima.
Final clean-source checks and production rebuild remain required before install.
Live Timeline painting, divider behavior and latency remain acceptance gates.

On the next authorized install, back up current OpenGate state, then present the
first-user Resolve Layout experience without old arrangements/setup controls.
Do not delete user work or alter Resolve keyboard mappings. No publication.

## Historical state — earlier 2026-10-21 flow review

- Installed runtime remains **6f395c4**. No changes in this flow review have been
  installed, merged to main, pushed or published. The known-best **091268b**
  software checkpoint remains preserved independently of current user settings.
- Candidate branch `fix/macos-workspace-viewport-maximize` includes separate preceding
  menu, native header-drag and native footer-band commits. This is a development
  candidate, not an accepted release.
- Final basic-flow production build **d717d12** passes all34 hidden and all8
  displayed suites on the clean unchanged commit. Exact receipts are below.
  The assembled test includes direct native controls, all four band combinations,
  Native return, grouped maximize, smaller-workspace resizing and process restart.
- Universal helper/bootstrap/launcher and30 workflow targets built; signature,
  architecture and matching-dSYM checks pass. These are local fixture/build checks.
  No new live Resolve startup, native pointer/rendering, physical-key latency or
  Relay/Deliver acceptance is claimed.
- Maximize decision is settled: the current workspace viewport between visible
  bands, expanding into either hidden band's space. The viewport follow-up is
  implemented and passes the strengthened assembled fixture; see latest evidence
  below. This supersedes older monitor-gate notes.
- Fusion panel docking/arrangement backend, full native Timeline body scaling,
  GitHub fork separation and live Windows/older-macOS compatibility are **not done**.
  These were not completed by the Native Edit flow fixes.

## Historical state at original audit (superseded)

- Installed runtime: **541cd25**, branch `fix/macos-visibility-independent-commands`.
  It was installed before the latest request to stop and audit; do not describe it
  as merely built or as an accepted release.
- Installation receipt: `build/macos/command-test-install-receipt.json` in that
  worktree. The prior helper, Stabilize script, settings and native keyboard
  preference files were backed up under `build/macos/checkpoints/pre-541cd25-20261020T150740Z`.
  Installer hashes verified arrangements and native keyboard preferences unchanged.
- Fresh Resolve startup logged helper 541cd25 and the active native keyboard
  preset without parse errors. This is startup evidence only. The last read-only
  API query reported Media page, project open, no current timeline.
- This session was launched with `OPENGATE_NATIVE_PRESET_SHORTCUTS=1` and
  `OPENGATE_TIMELINE_TAB_SCROLLING=0`. **Hotkeys are not enabled by ordinary launch
  without the opt-in flag.** Closing/reopening normally is not equivalent to this test launch.
- Remote `personal/main` remains **3c9b2a7**, landing-page documentation on the
  published prototype. The release is unchanged. New command work is on separate
  feature/fix branches, not main. Never push to Wolfgang’s `origin` remote.
- GitHub reports `fork: true`, parent `wolfgangw/unbound`, default branch `main`.
  Fork separation has not happened.
- The tab-scrolling improvements are **uncommitted** on
  `feature/macos-timeline-tab-scrolling`, based on 92e6e6c. Its latest isolated
  fixture passed. They are not in installed 541cd25. Preserve these edits.

## Current work order — Jordan's instruction

1. Finish the basic Native Edit user flow, including workspace-viewport maximize,
   run the assembled checks, then review honestly before installation/live testing.
   Jordan will live-test this basic-flow build first. Consider merging that verified
   baseline to main before beginning Fusion; no automatic merge or release claim.
2. Implement Fusion using the same interaction structure, in separate functional
   branches. Keep layouts page-aware; do not invent cross-page panel ownership.
3. Address Wolfgang's branding/artwork, licensing presentation and standalone
   repository requests after Fusion. Preserve inherited notices and all work.

The reported Resolve Free missing-menu case and installer coexistence/capability
checks remain release-compatibility work; Free support is not claimed. This order
supersedes any suggestion to interrupt basic flow/Fusion for branding cleanup.

## Status meanings

Implemented means source exists. Fixture-tested means an isolated modeled test
passed. Live-verified means the requested behavior was observed in actual Resolve
on the identified build. An unchecked acceptance item remains open even if its
implementation or fixture is complete. A successful command dispatch is not proof
that stabilization or scrolling actually happened.

## Commands and crashes

| ID | Requested behavior | Reviewed status | Remaining acceptance / work |
| --- | --- | --- | --- |
| C1 | Stabilize works with Inspector hidden, using selected timeline clips | Implemented in 541cd25: original native workflow action runs the internal selected-clip API script; no visible-button fallback. Seven API tests, generated-wrapper tests and hidden-Inspector routing fixture pass. | **Open:** actual native workflow-host execution from menu and remapped hotkey with Inspector hidden. Check selected video, multiple selected items, no selection, audio-only selection, outside Edit and real completion logs. The earlier user success with Inspector visible is not acceptance of this replacement. |
| C2 | Fixed Playhead toggles Edit scrolling with either state, independent of panel visibility, focus or clip selection; excludes Cut | Implemented in 541cd25: native menu preparation signal, semantic custom-painted row lookup and its actual QAction. Ineffective global scrolling QAction removed. Hidden page/menu/row fixture passes without focus movement. | **Open:** native signal preparation, row discovery, actual scrolling on/off, hidden Timeline, other-panel focus and menu/hotkey parity in Resolve. Qt checkmark changes alone do not pass. The shared shortcut filter still blocks text editors/dialogs; review modified-key focus behavior rather than silently promising every focus context. |
| C3 | User-remappable keys; native keyboard editor remains authoritative | Native preset reader and live file watcher implemented. Fixture now routes real Stabilize command registration through a native workflow action, including old-key removal, alternates, floating window, preset switch and parse recovery. Earlier live logs proved a user remap reached the registry. | **Uninstalled fix:** ordinary-launch adapter implemented on this branch; full helper/bootstrap build and native-preset fixture pass, including a subsequent rerun. Installed 541cd25 still requires opt-in. Live save/switch timing, keyboard layouts and exactly-once operation remain unaccepted. No hard-coded Option+Shift bindings may substitute for the user preset. |
| C4 | Commands appear in a sensible submenu as well as keyboard customization | Current native workflow scripts remain in their original menu locations. OpenGate’s shortcut entry opens the native keyboard editor. | **Built, uninstalled:** branch `feature/macos-command-submenu`, commit 7dd6a60, adds an independent Commands menu delegating to shared IDs. Command-menu and workspace-menu fixtures pass; full helper compiles. Cocoa/live backend acceptance pending. Native workflow actions stay in place. |
| C5 | One reusable maximize/restore operation; backtick and per-panel commands use it | Registered panels share `PanelExpansionController`; hovered and explicit panel commands exist. | **Partial:** verify exact geometry/group/tab restoration and target behavior live. Current hover lookup does not implement the historical checklist’s last-active fallback when no panel is under the pointer. It is not a generic maximizer for every arbitrary native Resolve window. Clearing a native hovered-panel assignment can re-enable the legacy backtick fallback; clearing/remapping semantics need explicit acceptance. |
| C6 | Existing native assignments and contextual commands keep working | Page-aware conflict handling and text/dialog guards are fixture-tested. Native preset input is read-only. | **Open:** user’s real conflicts, Source/Program independence and native shortcut behavior in main/floating layouts. Alt+Shift+W has a known native collision; do not silently override it. |
| C7 | Full command names readable in Keyboard Customization | User screenshot shows native Command-column elision, including OpenGate labels. | **Implemented, uninstalled:** branch `fix/macos-keyboard-command-readability`, commit addc855, wraps command text with computed multiline row heights and full-name tooltips. Narrow-width, row-separation and teardown fixtures pass; rendered fixture inspected. Native custom-delegate acceptance remains open. Registered labels and binding identities are unchanged. |
| S1 | Stop the shortcut/menu crash regression | Native workflow regrouping and host mutation removed; observer fixtures pass. Reported helper stacks implicated the old mutation path. | **Mitigation, not proven resolved:** repeated real menu/editor opening, key use, remapping and lifetime/teardown checks without a new matching crash. Own-menu refresh behavior also needs actual Cocoa acceptance. |
| S2 | Investigate Fairlight crash and reliable page switching | Evidence review complete: reported fault is native Fairlight code, no helper frame in that stack. Unsafe synchronous Edit Hide ownership work was deferred; fixtures pass. | **Open:** root cause not established. Cycle Edit/Fairlight/other pages, native context menus, project reopen and layout restoration. Do not claim the defensive ordering change fixes the reported crash. |
| S3 | Log evidence that can identify OpenGate’s involvement in crashes | Build/PID/session, breadcrumbs, clean-shutdown state and bounded native archive correlation implemented. Matching binary/dSYM retained for earlier implicated incidents. | **Open live acceptance:** verify useful incident output and timestamps; time correlation is not causal attribution. Do not replace Resolve’s crash handler. |

## Headers, layout and scaling

| ID | Requested behavior | Reviewed status | Remaining acceptance / work |
| --- | --- | --- | --- |
| U1 | No overlapping project title and added controls in Native Edit UI | Bounded OpenGate accessory container, labels/icons/overflow thresholds and title-space fixture implemented. | **Reported defect still open:** verify Native Edit UI, especially after Workspace Toolbar removal/float. Do not treat the working Native Emulator screenshot as proof this case is fixed. |
| U2 | Compact one-strip attached and floating manager; no wasted title row; floating defaults pinned | Compact toolbar wrappers, standalone-strip native chrome and remembered default pin are implemented. | **Open:** real narrow/wide attached/floating layouts, moving/redocking and no wasted space. User reported difficult docking above windowed groups. |
| U3 | One clear placement symbol with understandable states; respect Wolfgang’s artwork request | macOS uses OpenGate’s independently drawn gate/arrow glyph through shared placement controls. Original licenses preserved. | Code audit complete. **Open visual acceptance:** verify every toolbar/header/menu route uses the same symbol and descriptions; do not claim entire UI consistency from one shared class. |
| U4 | No duplicate Timeline / Program Monitor labels or redundant per-panel controls | `GroupPanelHeader` hides the separate name row when tabbed and moves controls into the selected tab strip; old native-added headers are hidden in managed groups. | **Open:** native layouts, native nested headers, tabs, switching selected members and other pages. A native label plus an OpenGate label can still require targeted diagnosis. |
| U5 | Title shortens by available width, full title on hover, controls stay stationary | Outer native header title truncation and full tooltip implemented; fixtures pass. Panels button is bounded to its title-strip height. | **Open:** Native Edit UI’s separate native project label, long/renamed titles, display scales and floating strips. No hover expansion/animation into controls was implemented or promised. |
| U6 | Cramped controls remain reachable using scroll/overflow, across other panels/pages | Sidebar/toolstrip overflow wrappers and several reachability fixtures implemented. Added OpenGate doors compress; original native controls are preserved. | **Incomplete coverage:** Media Pool, both viewers, Timeline toolbar, Inspector and other pages need narrow-width review. Existing native controls can still clip; added OpenGate controls can disappear at zero accessory budget. Do not claim an application-wide fix. |
| U7 | Inspector reset controls accessible; cue to scroll when too narrow | User located reset buttons; no missing-reset bug established. Horizontal overflow hints added to Inspector; fixture passes. | **Open:** live discoverability, scrolling to all reset controls and hit testing at small widths. Do not invent a reset-button restoration fix. |
| U8 | Sensible UI scaling, including cramped Timeline | Native font/control/layout metric scaling and percentage/reset controls exist. | **Not complete full-panel scaling:** custom-painted Timeline tracks/GPU surfaces are not covered. User reported toolbar/tab scaling while tracks stayed unchanged. Confirm the intended product scope and verify native input/rendering and overflow. |
| U9 | Page Navigation behaves as a native-like footer: attached/permanent or intentionally hidden, remembered | Timeline attachment, hide/show callers and persistence/reopen fixtures exist. | **Open:** actual page switches, independent detach, native restoration and restart. No extra blank footer/header rows or lost recall path. |
| W1 | Multiple magnetic surfaces, each header controls its contents; global bar can recall all; callers stay synchronized | Shared panel caller/visibility owners, multiple group hosts and per-window/global header menus implemented. | **Open:** at least two independent floating surfaces, hide/restore, native caller state, no duplicate traffic lights and selected-tab preservation. Broader native anchoring claims require live evidence. |
| W2 | Existing named arrangements retain mounted elements instead of floating duplicates | Stable panel IDs, saved trees and native/group owners implemented; many restoration fixtures exist. Installation preserved saved arrangement bytes. | **Reported regression still open:** restore each existing user arrangement, compare intended mounting, splits, selected tabs, hidden states, pinning and scale. Unchanged install hashes do not prove correct runtime restore. Never overwrite a named preset automatically. |
| W3 | Reliable float/detach/redock, including manager above a windowed group | Existing placement and docking owners implemented with restoration fixtures. | **Open:** reproduce disappearing-on-undock and difficult toolbar docking reports, verify drag/release targets and recovery paths. |

## Repository, experiments and release

| ID | Requested behavior | Reviewed status | Remaining acceptance / work |
| --- | --- | --- | --- |
| G1 | OpenGate name, correct GitHub landing branch, restrained attribution and no lost code | Verified OpenGate identity, main default, landing-page update, feature branches, MIT and historical source preservation. Full-history bundles, release files and GitHub metadata backups exist. | Complete for default-branch/name preservation. Refresh preservation snapshot before any irreversible repository step; check uncommitted branch work separately. |
| G2 | Proper independent OpenGate repository, respecting Wolfgang | **Not done:** GitHub still reports a fork of wolfgangw/unbound. | Review the exact Leave fork network confirmation and its metadata effects against backups. No delete/recreate or force-push solution. No message to Wolfgang/support is authorized. |
| G3 | Easy Mac install and lower minimum OS in a later pass | Published prototype package retained unchanged; current exact artifacts require macOS 27. | **Not fixed:** lower deployment target/compatibility requires a separate build and actual supported-OS testing. Do not relabel the existing binary as compatible. Signing/notarization also remains outside the current prototype’s delivered guarantees. |
| G4 | Merge accepted work branch by branch, without regressing Stabilize | Branches/checkpoints preserved; main has only prototype plus landing docs. | **On hold:** new Stabilize, Fixed Playhead and UI work are not live accepted. Do not merge or publish merely because they compile or fixtures pass. |
| T1 | Timeline-name tab scrolling in addition to native arrows, isolated and removable | Separate branch has scrollbar/wheel adapter. New uncommitted fix passes two-way drag monotonicity, small trackpad-delta accumulation, selection preservation and teardown fixture. | **Open experiment:** native arrow route remains discrete, not pixel-smooth. Live rename/font/resize/close/add tab coverage and usability needed. Improved branch is not installed/merged; must remain independently excludable. |
| P1 | Responsiveness LAST, investigate before optimizing, stop/discuss if scope grows | Prior bounded synthetic viewer-latency report exists; it does not establish input-to-video or export/playback improvement. | **Explicitly ON HOLD.** No new responsiveness optimization, performance spiral or claim about Thunderbolt/storage cause. Revisit only after higher-priority acceptance and an agreed bounded measurement. |

## Before another installation

- [x] Read back the full audit, correct stale status notes and present the open items honestly. Implementation may now resume; this does not approve another installation.
- [ ] Resolve source gaps that were missed: ordinary-launch hotkey policy, safe command submenu, focus/backtick clearing semantics, unresolved header/overflow and arrangement reports, with a clear scope for the next candidate.
- [ ] Review candidate contents by branch and record what is included/excluded; preserve the tab experiment separately.
- [ ] Record exact fixtures and their limits. Do not label C1/C2 successful from dispatch logs alone.
- [ ] Plan live acceptance without changing working clips or closing a user session. The temporary-project question is pending; it is not approval and no such test has run.
- [ ] Confirm build identity, rollback and protected settings before any later install. Installed, built, pushed, merged and published are different states.

Historical custom-color work and unclosed low-level workspace tests remain in
`macos-workspace-checklist.md` and `opengate-next-pass.md`; they have not silently
become completed. They do not authorize additional scope or responsiveness work.

## Uninstalled follow-up: normal-launch hotkeys

Branch `fix/macos-normal-launch-hotkeys` changes the native preset provider to
start without a launch flag, retaining `OPENGATE_NATIVE_PRESET_SHORTCUTS=0` as a
recovery opt-out. Its fixture passes ordinary launch, remap/preset-switch dispatch,
shared maximize command dispatch and clearing the native maximize assignment
without resurrecting a legacy key.

This branch is not installed. Important behavior to review before integration:
a native maximize command row with no assignment means unassigned. If the current
preset contains an empty row, bare backtick will need an explicit native-editor
assignment; silently retaining an independent binding would contradict clearing
semantics. Do not describe this as preserving every previous backtick default.

## Latest runtime investigation (2026-10-20, PID 40430)

The user's subsequent normal restart still loaded installed 541cd25, but no
`command.preset.loaded` event appears for that process. The installed version
requires the opt-in launch flag; this explains the lost adapter path on normal
restart. One Stabilize result reports attempted=1, completed=1, success=true at
15:34:41 UTC. Its origin is not established by that result alone. Fixed Playhead
failed independently with two matching settings owners at 15:40:37 UTC. Do not
select the first owner or infer successful native mode switching.

Normal-launch branch bb178ce has now compiled the full helper and passed bootstrap
checks. The native-preset fixture passed on rerun; an earlier hidden activation
run failed dispatch assertions, so fixture activation stability remains under
review. Nothing from this branch has been installed or merged.

## Current priority clarification

Responsiveness is excluded from active work per Jordan's latest instruction.
The remaining task list is not complete. Duplicate Fixed Playhead ownership has
a source fix on its isolated branch (8a72808): Edit/timeline ancestry scopes the
settings owner and menu; genuine ambiguity still fails closed. Duplicate-owner
fixtures pass and the full helper compiles. This does not prove the current
Resolve layout has a unique scoped owner or that scrolling changes correctly.

Normal-launch hotkey fixture passed again after the earlier activation failure.
Treat that first failure as a test stability concern, not evidence of a confirmed
production command regression. No new installation or live project changes.

## Assembled priority candidate

The four install priorities are assembled on
`integration/macos-priority-live-candidate`, runtime f03d165, with installed
541cd25 as ancestor. See `opengate-priority-live-candidate.md` for branch contents,
passed combined checks, limits and live-test steps. Header and overflow source
gaps now have candidate fixes and passing fixtures. Native acceptance remains
for the next live test; it is not a prerequisite to producing that test build.
GitHub standalone conversion and responsiveness are outside this candidate.
No new installation, publication, main merge or live-clip operation has occurred.

## User acceptance and main merge

After installing a6fdcf6, Jordan reported Stabilize and other hotkeys working and
authorized merging to main. This supersedes the earlier main-merge hold for this
candidate. It is not blanket acceptance of every UI/page/restoration case. The
installed runtime and feature branches are retained; main receives the combined
candidate with the repository landing page and upstream notices preserved.

## Isolated Source docking live test

Jordan requested installation for testing after the arrangement investigation.
The candidate is based on main plus 71a2886, retaining the installed a6fdcf6
hotkey/UI foundation. The only production-source delta from that installed
build is NativeArrangement's retained initialization-page identity.
Footer preflight ad7780a is explicitly excluded because its broader regression
checks failed. First-click arrangement restore is still an open issue.
The new Source ownership fixture passes; compile/bootstrap, native-preset and
full panel-session checks are required before installation. Preserve current
settings and snapshot the installed runtime for rollback. 0.0.2 remains on hold.

## Surface footer redesign requested

Jordan requested a build of synchronized surface footers: default at the bottom
of the primary docked surface, optional on other surfaces, accessible through
Panels, synchronized to native Show Page Navigation/hotkey, and never truncated.
Work is isolated on feature/macos-surface-page-navigation, based on installed
ca505c1. It retains hotkeys and Source docking and excludes failed footer-preflight
experiment ad7780a. The new design removes native-footer lease/reparenting rather
than weakening ownership guards. See opengate-surface-page-navigation.md.

Hidden navigation/migration checks pass; full group and cross-process restart
checks are compiled but deferred while Resolve is running. Build is requested;
installation, main merge and 0.0.2 publication remain separate. Responsiveness is
excluded. Do not mark W2/U9 or the historical restore failure live-accepted yet.

Surface navigation build review: hidden fixture covers duplicate inactive native
page-button modes and keeps Home outside the overlay. Native preset tests still
pass. Full helper/bootstrap build passed for the first implementation; the final
primary-surface refinement is being rebuilt. No installation or main merge.

## Pinned footer band build

Jordan refined the request to pinned/unpinned reserved bands, with no footer
docking and normal independent-window overlap. Production footer float/dock/lease
paths are removed. Hidden reservation, unpin/reclaim, content replacement, native
main/secondary visibility, migration and hotkey fixtures pass. Displayed group
and cross-process restart fixtures compile, but cannot run while Resolve is
open. Build and save the isolated branch; do not install or publish from fixture
results alone. Current installed runtime remains ca505c1.

## Authorized footer installation review

Jordan explicitly requested installation after the completed pinned-footer build.
Resolve is closed. Displayed group validation exposed a null QWidget event-filter
comparison when the native footer is absent; the guard now requires a real widget.
The group suite passes with that fix. Cross-process restart passes both placements;
its assertion now captures the surface identity before teardown restores native panes.
The group fixture explicitly shows its dynamically added native page button.
Rebuild and backed-up installation follow; hotkey mappings remain untouched.
Live footer acceptance, main merge and release remain pending.

## Pinned header source candidate (not installed)

Installed baseline remains 091268b. feature/macos-pinned-workspace-header isolates
permanent native/custom title-bar Panels access and a dedicated native-toolbar
controller. Header visibility routes share one state; the toolbar is reserved above
custom content, restores to its native sibling-of-page slot on departure, and old
floating-toolbar groups migrate in memory. Required native-tree toolbar restoration
remains compatible. Hidden ownership, migration, page-return, visibility/recovery and
accessory regression fixtures pass; panel-session and native-workspace suites compile.
Resolve is running, so displayed combined suites remain deferred. Automatic full
Native Emulator transition is not claimed complete; current header follows existing
primary surfaces without loading a starter preset. Native styling and compatibility
follow on isolated branches. No installation, main merge or publication.

## Compatibility research branch

research/macos-platform-compatibility builds the helper, bootstrap and Swift launcher
for macOS 11.0 with arm64 and x86_64 slices. Binary/architecture/plist/signature audit
and current-host self-tests pass. Older-OS, Intel-hardware and Windows feature parity
are not verified. Installed 091268b is unchanged; public packaging remains unchanged.
See opengate-platform-compatibility-20261020.md for selective upstream module analysis.

## Continuous tab viewport experiment

experiment/macos-timeline-tab-viewport replaces arrow stepping with a public Qt scroll
viewport only in recognized slots. Scrollbar owns a separate padded row; hidden one-pixel,
trackpad, dynamic-tab, selection, plus-button and restore checks pass. Resolve custom-tab
parent assumptions still need live acceptance. Branch is not installed or merged.

## Timeline scale range experiment

Native font/control scale accepts 70–300 percent in experiment/macos-timeline-scale-range;
fixture verifies 150/200/300 metrics, signal identity, no baseline drift and restoration.
Custom-painted track body and ruler scaling remain unimplemented and explicitly labelled.
Installed runtime unchanged. No claim of full timeline scaling or older OS live support.

## Combined header/style build review

The integration/macos-header-style-live-candidate combines the isolated header, native
footer style, compatibility, continuous scrolling and 300% metric branches. All six
combined hidden suites passed, including native preset hotkeys. The installed 091268b
remains unchanged. Full Auto Emulator conversion and track/ruler scale remain open;
this is a candidate for testing the implemented pieces, not task-list completion.
Build and compile remaining regression fixtures; displayed/live tests await Resolve
closed. No packaging, main merge or installation.

## Flat Panels menu review

`fix/macos-flat-panels-menu` lists every registered panel directly in each title-bar
Panels menu and removes All Panels/This Window duplication. Visibility checks and
Show/Hide delegate to canonical owners. Hidden workspace-header regression passed;
panel-session compilation passed. No install, main merge or publication. Fusion work
remains after the existing arrangement task list, isolated on separate branches.

## Complete native footer follow-up

`fix/macos-complete-native-footer` moves the original complete native footer into the
primary custom surface via reversible bottom-band ownership. Home/Settings are original
controls there, with native-painted callable proxies on secondary surfaces. Hidden
navigation regression passes; restart fixture compiles with updated ownership checks.
Displayed restart/live testing remains pending. This supersedes the earlier primary
page-only copy design. No install, main merge or publication. Fusion remains later.

## Interaction audit follow-up

`fix/macos-interaction-audit` records hidden and dynamically-created native button
activations, page transitions, per-session identity and monotonic event sequence.
Panel caller request/rejection/dispatch, header visibility, footer visibility/placement
and native accessory ownership requests now have explicit records. Crash markers retain
the session id and bounded native-ownership/page breadcrumbs; no fatal signal handlers
are replaced and signal observations do not assert native success or root cause.
Hidden interaction and crash-correlation tests pass; durable flush/rotation tests pass;
existing reliability suite compiles. No install, main merge or publication.

## Timeline cramped/stacked content follow-up

`fix/macos-timeline-overflow` uses the established PanelOverflow wrapper for Timeline
instead of relaxing its native width with no scroll path. Original native constraints
remain intact; dynamic stacked content can extend the range. Show attached Timeline
Toolbar now reveals its hidden ancestor chain through the existing recovery helper.
Hidden overflow fixture passes horizontal/vertical reachability, dynamic width growth,
unchanged native constraints, toolbar reveal and ownership release. Panel-group suite
compiles. Actual stacked timeline native paint and input still need live acceptance;
geometry overflow alone did not establish a GPU clipping defect. No install/main merge.

## Updated combined candidate verification

Flat Panels, complete native footer, interaction audit and Timeline overflow are now
assembled on integration/macos-header-style-live-candidate, with each feature's source
commit retained separately in the feature lock. The reviewed hidden matrix now includes
pinned header, complete surface navigation, continuous tab viewport, native preset
bindings, hidden interactions and Timeline overflow. Full helper rebuilding and hidden
matrix verification follow this checkpoint. Resolve remains running; no install or
live project interaction. Auto Emulator conversion, full native-painted track/ruler
scale and later Fusion support remain open; cross-platform stability is unverified.

## Command provider fixture isolation

The combined hidden matrix passed all suites except three legacy command-catalog
assertions. The fixture expected private bindings while normal-launch native preset
routing deliberately suppresses that store. `test/macos-command-provider-isolation`
explicitly selects the existing recovery opt-out only inside that legacy test block.
The corrected hidden command fixture passes. Production shortcut routing is unchanged;
ordinary native remapping/alternate/clear tests passed separately in the matrix.
## Shared page workspace state foundation

`fix/macos-page-workspace-state` adds a shared Qt-only PageWorkspaceState module and
routes Edit's existing last-view saves through it. Each page retains independent
last mode, selected arrangement and modified view; explicit Native return preserves
the previous managed view. Saved arrangement captures exclude the per-page ledger.
Native-return intermediate saves cannot replace the last complete page checkpoint.
Legacy Edit fields remain readable, and unknown page-state versions fail closed.
Core persistence fixture passes migration, independent Edit/Fusion mode/selection,
cross-page rejection, restart, interrupted-transition recovery and no recursive capture.
Panel-session/restart integration compilation passes. Fusion panel/coordinator wiring
is not enabled or claimed complete. No install, main merge or publication.
## Page-aware workspace controls foundation

`fix/macos-page-aware-arrangements` removes the controls' hardcoded Edit list/order,
retains selection independently per page in memory, and rejects cross-page restore,
update and dialog completion. Existing Edit callers retain their default behavior.
A hidden Qt fixture passed for same-named Edit/Fusion presets, filtered lists,
independent selection and mismatched capture rejection. This is a controls foundation:
page-switch coordinator wiring, per-page persisted selection and Fusion session
ownership/restoration are still pending. Fusion stays disabled until those exist.
Reuse Edit interaction/native styling; no mixed-page windows or alternate Fusion UI.
No new install, main merge, push or publication.

## Automatic workspace mode semantics

`fix/macos-automatic-workspace-mode` verifies and records Native→managed state from
actual saved panel/group ownership. It retains existing native and managed surfaces,
geometry and selected preset identity; it never loads the Native Emulator starter
preset on an undock. Explicit Native return uses the established docking/restoration
route, preserving the last managed page view. Existing NativeWorkspacePresentation
keeps surviving native editing content and retires only an empty shell; the shared
pinned bars follow the existing primary-surface policy. No extra root-layout conversion
is needed for this transition. Earlier notes calling for a separate Auto root conversion
are superseded by this retained-layout strategy. Hidden page-state tests pass; live
transition/bar ownership acceptance remains required. No install or publication.

## Read-only lazy page inventory

`research/macos-page-panel-inventory` captures bounded native page hierarchies after
Show/lazy child construction, including stable within-capture object/parent ids,
widget geometry/native flags and exposed scale/panel method/property names. It does
not call layout hints, property getters or methods, read control text, move widgets
or change native state. Four captures/page/session and 32 retained files bound storage.
Hidden fixture passes anonymous/duplicate ancestry, limits, no text, no detached
cross-page window and zero layout-hint calls. Existing startup snapshot only exposes
Fusion's outer container; actual per-panel ownership still needs a loaded Fusion
page capture before undocking can be implemented responsibly. Likewise native-painted
Timeline body scaling has no verified hook. Do not claim either feature implemented
from invented fixture object names. No install or live Resolve interaction.

## Tab viewport and scale integration

`fix/macos-tab-viewport-scale` marks the generated viewport as an adapter-owned metric
container while continuing to scale its real native tab child. This prevents scaling
an already-derived viewport height twice. Hidden integration fixture passes native
text fit, separate padded scrollbar/ruler geometry, selection-preserving scroll and
original-row restoration at 100/150/200/300 percent. It does not establish native-painted
Timeline track/ruler scaling or actual Resolve tab-layout availability. No install.

## Combined checkpoint before full rebuild

The assembled candidate now includes page workspace state, page-aware preset controls,
automatic retained-layout mode, read-only lazy page inventory and tab/scale integration.
Feature lock records each exact source branch tip and the legacy command fixture fix.
Tests do not close live acceptance. Full Timeline body/ruler scaling and Fusion panel
undocking remain pending actual native capability/ownership evidence. Older OS/Intel
and Windows runtime validation remain pending; no universal stability claim. The
installed 091268b remains unchanged. Run full universal build/audit and updated hidden
matrix from this clean source. Do not install, publish or merge main at this checkpoint.

## Preserve invalid workspace files

`fix/macos-preserve-invalid-workspace` refuses automatic writes after unreadable,
malformed or unknown-version Workspace.json input. Original bytes remain available
for recovery; failure appears in the page-state log. Hidden persistence fixture passes
both malformed and future-version preservation in addition to page isolation/restart.
This matches the existing arrangement-store preservation policy. No install.

## Resolve host compatibility provenance

Installed Resolve Info.plist identifies version 21.1.1 (build 21.1.10010), with macOS
15.0 minimum. `build/macos-resolve-host-provenance` records the build host's app/version,
minimum OS and Info.plist hash plus the current Qt 5.15.2 runtime contract. Compatibility
reports distinguish that application requirement from the helper's target 11.0.
Manifest fixture passes using an isolated fake application; no other Resolve version
or older OS is thereby validated. No install or publication.

## Final persistence/provenance review checkpoint

Clean source 94e8704 passed all 31 hidden suites with source unchanged and full universal
build/self-tests/audit. Subsequent isolated fixes preserve invalid Workspace.json bytes
and record the real Resolve build host; both dedicated fixtures pass. The candidate
notes now distinguish implemented fixes, live acceptance, missing Fusion/Timeline
capability evidence, platform limitations and standalone GitHub status. GitHub read-only
check confirms default main and isFork=true. No installation, main merge or release.
Run the final assembled rebuild and hidden matrix after committing this checkpoint.

## Expansion persistence isolation

User authorized speed fixes while preserving grouped maximize. Separate branch
perf/macos-defer-expansion-persistence extracts existing panel-state capture from
save(), uses it before expansion and coalesces persistence via existing250 ms save
timer on both expansion and restore. Shutdown/page checkpoints still explicitly
save. No host lifetime change or keyboard binding change. Adds synthetic latency
fixture assertion that active standalone/split/tab toggle dispatch does not perform
workspace.save synchronously. Fixture compilation passes; displayed benchmark
execution deferred while Resolve runs. Native reliability compilation passes.
No measured live speed gain claimed and no installation. Outer-band ownership,
logging overhead and other identified costs remain separate unfinished changes.

## Targeted input diagnostics

Separate perf/macos-targeted-input-diagnostics retains startup/dynamic button and
ActionAdded observations but stops rescanning all actions/buttons on window activation.
Full per-key command-context inventories require OPENGATE_VERBOSE_INPUT_CONTEXT=1;
ordinary key metadata and command routing logs remain. Hidden audit passes hidden
button, dynamically created hidden button, dynamically added action and page change
with one event each. No runtime installation or speed claim.

## Band transfer boundary

Live attach records identify standalone Timeline as band owner; MacPanelSession
attachToGroup subsequently donates its entire layout to a group cell. This carries
band wrappers into the leaf while the lease retains the old host as owner. Added
beforeLayoutTransfer boundary releases both native bands before donation; dockAll
also restores footer as well as header before Native return. Hidden fixture passes
standalone bands -> grouping -> outer group bands -> native slot restoration.
Fixture also exposed native-window recreation warnings in QScrollArea::takeWidget;
Qt5.15.2 source confirms it temporarily sets the native content parent to null.
Address this separately before live acceptance. No installation or claim the entire
workspace-band topology is complete.

## Native band release without transient windows

Qt5.15.2 QScrollArea::takeWidget source setsParent(nullptr). Replaced that release
with direct reparenting to retained native parking, removal of the scroll-area
observer and destruction of the owned wrapper before native restoration. Failed
native-slot restoration leaves content parked for an explicit safe retry, rather
than constructing a temporary top-level native window. Hidden accessory fixture
passes including zero parentless native-control transitions and no prior KVO
warnings. Hidden pinned-header and complete surface-navigation suites pass.
No installation. Baseline091268b restored at Jordan's request while development
continues; current settings and keyboard assignments were hash-verified unchanged.

## Automatic background flow

Ordinary layouts now use automatic native-shell visibility instead of inheriting
legacy hide_background/native_workspace_mode switches as manual requirements.
Explicit advanced manual-hidden policy remains available under collapsed Advanced
controls in Panel Manager and persists independently. Saved arrangements are not
rewritten; comparisons normalize legacy background state to automatic. Hidden
background-flow fixture passes default/legacy migration, hidden advanced controls,
explicit override persistence and return to automatic. Header/footer Show/Hide and
saved arrangements remain. This is flow policy, not a claim all viewport placement
or Native-return live acceptance is complete. Added fixture to hidden matrix.

## Native return transaction and result

Native Edit now receives an explicit dockAll result, reports/logs incomplete
restoration and does not continue as if a failed return succeeded. Band release
precedes panel transfers; each panel no longer performs a full workspace save
inside the Native return transaction. One completed native result is persisted
after transfer. Main-window maximized state is preserved; showNormal is used only
for a minimized window. Saved arrangements remain untouched. Native workspace UI
fixture compilation passes; displayed/live acceptance remains required. No install.
Confirmed single-entry flow recorded in header/platform plan.

## First maximize directly from Native UI

The first expansion may call requestUndock before surface readiness, whose tail
still performed an immediate full save. Route that case through the same deferred
save timer as already-floating expansion; ordinary explicit Undock retains its
existing checkpoint. This closes a second persistence path before maximize can
complete. No visible readiness or safety checks removed. No measured latency claim.

## Startup regression and sampled hot path

c9fdaa9 failed live startup acceptance. User force-quit and authorized rollback;
091268b restored with settings/mappings preserved. Backup before rollback is
header-style-live-candidate/build/macos/checkpoints/before-baseline-restore-20261021T040403Z.
A3-second sample of process72579 contains569 main-thread sample observations,
552 under PinnedWorkspaceHeader::eventFilter -> PanelControls::page -> recursive
QObject findChild during native construction. This is measured sample attribution,
not merely a speculative expensive path. Earlier launch exits had no new native
crash report; sample does not prove every startup failure is explained.

perf/macos-cached-page-discovery removes discovery callbacks from header event
filters entirely, retaining the observed page from refresh and scheduling page
Show events by known object-name prefix. PanelControls retains a QPointer Edit page,
resolves newly shown Edit pages directly and limits missing-page retries to100 ms.
Normal lookups on an existing page have no retry delay. Regression fixture sends
1000 construction events and asserts zero header discovery calls. Hidden header
fixture passes; native workspace fixture compiles. Full startup/runtime validation
still required. No new installation authorized or performed by this change.

## Authorized displayed validation before startup replacement

Jordan closed Resolve and authorized displayed tests, then replacement and a fresh
launch only if checks pass. First panel-sessions run stopped at two stale legacy
background preference assertions. Updated those to the confirmed automatic policy,
adding explicit manual-hidden and automatic-policy cases; no runtime behavior
changed to satisfy the old expectations. No installation. Continue all displayed
native-window tests, then rebuild exact final source and verify fresh startup.

Displayed panel-sessions passes after policy assertion update. Group fixture still
expected Workspace Header to have a float control; updated to assert pinned header
has none, Timeline Toolbar can float, native mode selection and Native return are
preserved. This updates the fixture contract only, not production behavior. Run all
remaining suites even when an independent suite fails, but never install until the
combined receipt passes.

Displayed reliability comparison:091268b itself fails the Cinema assertion because
it requires player->parentWidget()==host, despite existing viewer overflow wrappers.
New Timeline wrapper similarly invalidates the direct-parent expectation. Updated
assertions to require same retained host ancestry/window plus visibility, retaining
original-slot Dock assertions and repeated page-return cycles. This does not relax
ownership to an arbitrary visible widget or claim a production Cinema fix.

## User rejected incomplete Native entry flow

Jordan explicitly requires direct drags/controls from Native Edit, one flat Panels
entry with Header/Footer, reserved hideable outer bands, unsaved persistence and
Native Edit return. New acceptance contract lists observable steps and requires an
assembled fixture plus live evidence; no narrower component interpretation may be
substituted. Native-entry-flow removes Edit/Workspace categories from the menu-bar
Panels route and uses the same Show/Hide dispatch as title-bar Panels. Visibility
no longer calls requestUndock from the menu-bar caller. Removes the ordinary footer
placement submenu from title-bar access. Hidden workspace-menu and workspace-header
fixtures pass flat structure, shared state and page-switch cancellation. Remaining
Native header drags, native visibility and assembled proof are not yet implemented
by this menu change alone. Installed6f395c4 unchanged.

## Native header working branch — not installed

Source/Program header buttons now use the existing drag control and shared native
panel-drag coordinator. Click uses visibility without creating a floating host.
Native surfaces without Resolve toggle actions retain native ownership and record
visibility changes; explicit Native return validates all tracked owners before
restoring them. Show under a hidden owner reports unavailable rather than success.
Hidden native-surface-doors regression passes; page-workspace-state regression
passes including native visibility ledger round trip. Native-workspace-ui compiles.
These do not establish assembled flow, physical drag capture, or live acceptance.
Footer still has secondary per-button layout and optional pin model, both pending
correction. Installed6f395c4 remains untouched.

## Native footer reserved bands — not installed

On fix/macos-native-footer-bands, the primary surface leases the complete original
native footer without compressing its width. Secondary surfaces paint the complete
original footer at its logical size, including its native layout/background and
Home/Settings; clicks target the original native buttons. This is a whole-widget
mirror, not a second native widget or a reconstructed icon row. Narrow mirrors
scroll. No paint-event polling or render-triggered refresh loop is installed.
Footer is reserved on every supported workspace surface while globally shown;
ordinary per-surface pin choices are removed. Native visibility remains authority.
Hidden surface-page-navigation fixture passes complete native pixel comparisons at
1x/2x, original Home/Settings signal execution, page-button dispatch, hide reclaim
and show restoration of body bounds, narrow Settings reachability, original-slot
return and teardown ownership/constraints. Native-workspace-ui compiles. These are
Qt fixtures, not proof of live Resolve custom painting or latency. Header topology,
maximize gates and assembled flow are still pending. Installed6f395c4 untouched.

Confirmed with Jordan: visible bands gate docked/grouped/maximized content; hiding
a band removes its gate, and showing it restores that bound. Detached floating
windows may intentionally overlap bands; do not impose floating placement limits.

## Visible-band maximize gates — not installed

Expansion previously used screen availableGeometry without consulting visible
workspace bands. The expansion controller now obtains content bounds from the
header/footer owners. An expanded host with its own reserved band does not lose
that space twice; an external expanded host avoids visible original bands. Hide
removes the corresponding gate; Show reinstates it and refreshes current expansion
geometry. Different screens are not constrained by unrelated bands. Ordinary
floating movement has no gate callback or new restriction. Geometry changes log
panel.expand.bounds. Hidden header/footer owner fixtures and shared geometry/state
fixtures pass; native-workspace-ui compiles. Physical maximize/restore and assembled
flow still require a displayed fixture and live validation.

### Assembled Native Edit flow fixture

New native-entry-flow fixture passes one sequence through actual PanelControls,
menu registry, header controls and native drag callback: native entry with manager
hidden; direct flat Panels; Source/Program native Show/Hide; narrow header overflow;
both bands hidden/shown with content bounds reclaimed/restored; Source header drag
callback and first scoped docking; grouped maximize avoiding visible bands; hide
enlarging current maximize and Show restoring it; maximize restore; public Save As
with named arrangement; Native Edit original-slot return; saved arrangement menu
restore; and unsaved native visibility plus hidden bands across an actual child
process restart. This exposed/fixed saved Footer-hidden being discarded when the
native visibility QAction was discovered. The fixture uses synthetic native widget
names/layouts, hidden test hosts and a hidden naming dialog. It does NOT exercise
physical pointer capture, actual Resolve custom painting, startup injection, native
keyboard dispatch, page-crossing runtime or Relay/Deliver. Those remain live gaps.
Existing workspace-reopen expectations now require unified reserved footer bands
instead of independent per-surface pins, including legacy-pin migration coverage;
its displayed run remains pending.

## Footer discovery cleanup and initialization follow-up

Complete-footer mirrors no longer rebuild a separate per-page model or scan every
page button on refresh. Footer/widget/native-menu pointers are retained safely;
QAction discovery stops once found and missing-action retries are throttled. The
legacy native caller menu is discovered once, then retained when shown. Saved
Footer-hidden intent remains pending until the native visibility command appears,
rather than being discarded by early construction. Complete-native mirror clicks
log both request and dispatch. The assembled hidden flow passes after this cleanup;
a focused delayed-action startup test is included. These reduce avoidable work by
inspection; no measured live latency improvement is claimed.

## Review checkpoint — production source9545bb4

All34 hidden regression suites pass on clean unchanged9545bb4, receipt
`build/macos/verification/9545bb47d6-hidden-20261021T093444Z/receipt.json`.
Universal helper/bootstrap/launcher and30 workflow wrappers built; signature and
architecture audit passes. Minimum helper target11.0 does not lower installed
Resolve21.1.1's macOS15.0 requirement. Displayed group/reopen/reliability compile;
not run on this candidate. A further test-only assembled sequence passes fully
detaching Source/Program/Timeline through native drag callbacks, mounting original
bands on the outer primary surface, regrouping without donating bands into leaves,
and restoring original native panel+band slots via Native Edit.

User clarified that detached windows may overlap deliberately. Maximize of a
workspace smaller than the monitor is still awaiting a choice of workspace bounds
versus monitor expansion; do not claim that UX decision is settled. Current code
retains monitor expansion with visible-band gates. No physical-pointer, native
Resolve rendering, newly built startup or Relay/Deliver validation has occurred.
Secondary footers are complete native-painted mirrors with original-button click
dispatch, not independent native widget instances; hover/pressed feedback and
custom native painting need live review. No installation, main merge, push or
publication occurred. Installed6f395c4 and best091268b checkpoint are unchanged.

## Jordan clarification and Wolfgang external report — 2026-10-21

- Maximize decision is settled: fill the workspace viewport between visible
  header/footer; reclaim either hidden band's space. Current9545bb4 still starts
  from the monitor rectangle, so smaller-workspace bounds require a follow-up
  implementation and fixture before that flow is called complete. No new install.
- Add release-blocking investigation: Wolfgang reports installation succeeds but
  OpenGate UI menu is absent on his Mac mini running Resolve Free, both with and
  without Unbound. Obtain exact OS/CPU/Resolve edition+build/package version and
  bootstrap/helper startup logs. Compare Free/Studio and clean/coinstalled setups;
  do not diagnose this as a Windows executable problem or claim support yet.
- Packaging coexistence audit: current Mac prototype payload installs
  IOPlugins/Unbound.dvcp.bundle; postinstall retires Unbound.py to the backup;
  settings use Application Support/Unbound. These are concrete Mac shared-path
  behaviors. Separate OpenGate runtime identity/settings with safe migration and
  rollback before promising coexistence; never delete current user state.
- Licensing presentation audit: root LICENSE currently names Wolfgang only and
  package-prototype.py copies it directly into the installer license screen.
  Add appropriate OpenGate/CineWaltz copyright for original contributions and
  preserve inherited Wolfgang MIT notices. Branding/art cleanup is separate from
  required legal notices; inspect the exact reported folder before deletion.
- Verify which shortcut branches are actually pushed before telling external
  users they are available. Local feature branches are not publication evidence.

External-report evidence: the locally installed CodecPlugin/README.txt states its
plugins are supported in Resolve Studio; Workflow Integrations/README.txt likewise
describes Studio. OpenGate currently uses both routes. This makes Free-edition
bootstrap availability a leading compatibility question, not a proven diagnosis
of Wolfgang's machine. Installer currently checks major Resolve version but does
not establish edition capability before reporting success. Add capability-aware
preflight/clear unsupported-edition reporting to the packaging audit.

## Workspace viewport maximize follow-up — basic-flow branch

Work order is basic-flow install/live test and possible verified baseline merge,
then isolated Fusion branches, then Wolfgang's product identity/licensing/repository
requests. No install/merge/push/publication performed by this follow-up.

The expansion owner now retains its originating workspace before any temporary
detachment. Native layouts supply their actual page content rectangle; custom
groups supply their laid-out content union excluding visible native band wrappers.
No monitor rectangle substitutes for a smaller workspace. Native frame margins
remain inside the content bounds. Active expansion keeps the native bands on the
retained workspace rather than letting primary-surface selection chase the
temporarily expanded panel. Expanded secondary hosts hide their redundant footer
mirror and restore it afterwards. Standalone primary surfaces keep their outer
frame and let their existing layout reclaim/show band space, preventing repeated
self-shrinking. Ordinary floating placement is not routed through these bounds.

Strengthened hidden assembled fixture passes exact Native Edit viewport bounds,
all four header/footer visibility combinations, workspace resizing during maximize,
standalone primary frame stability, fully rearranged group-local viewport bounds,
grouped restore, saved arrangement/Native return and fresh-process unsaved state.
This remains synthetic Qt evidence. Production build/full regression recheck and
physical/live Resolve checks are separate gates, not implied by this pass.

## Wolfgang follow-up — updated task scope and acceptance

Wolfgang clarified the main report is that OpenGate would not load. A conflicting
path remains his hypothesis, not a diagnosis. He encourages obsolete-code cleanup,
OpenGate's own copyright identity and a fresh standalone repository. He is willing
to retry0.0.2. Jordan's work order remains basic-flow live test/possible baseline
merge, then separate Fusion branches, then the requested identity/repository cleanup.

Post-Fusion cleanup acceptance:
- OpenGate/CineWaltz copyright for original contributions appears in the project
  and installer; inherited portions retain applicable Wolfgang MIT notices.
- Audit obsolete code, copied artwork and installer/runtime entry points by actual
  references and build coverage before removing them. No blind folder deletion or
  global replacement of compatibility identifiers. Preserve working foundations.
- Propose a fresh/standalone repository migration only after backing up all refs,
  branches, tags, local changes and relevant repository metadata. Verify the new
  default branch presents OpenGate. Keep the old repository recoverable until the
  migration is verified; no force-push/history loss or fork detach by assumption.

Release compatibility acceptance (separate from branding priority):
- Trace cold-start bootstrap/helper/menu logs on known Mac/Resolve edition/build.
  Investigate actual loading capability on Free versus Studio before claiming
  Free support; missing log directory alone does not prove helper never loaded.
- Audit shared Unbound runtime/script/settings paths, backups, uninstall behavior
  and both installation orders. OpenGate must not unexpectedly retire/overwrite
  the other product or user settings. A path conflict remains unproven.
- Provide Wolfgang a0.0.2 candidate only after the relevant compatibility checks,
  with accurate tested requirements and useful diagnostics.

## Displayed basic-flow regression findings and corrections

First displayed run at332f79a had three failing suites: panel-sessions synthetic
regional-preview case, panel-groups late native footer caller discovery, and viewer
expansion timing's old screen-width readiness assumption. Native-arrangements,
native-workspace-ui, workspace-reopen, reliability and controls-hidden passed.

- Production correction: explicit FooterPanel::wireMenu now invalidates the
  one-time caller search, preferring the current native root's menu. This discovers
  late-created menus without reinstating full-tree scans on ordinary refresh.
  New hidden late-caller regression and displayed group suite pass.
- Synthetic-drag fixture correction: a native hover with no physical button held
  arrived while the fixture yielded230 ms, finished its synthetic drag and grouped
  the windows before the regional-preview assertion. Diagnostic logs show
  button-no-longer-down and both old hosts hidden. The fixture now excludes
  spontaneous mouse moves only during its explicit held-button synthetic sequence.
  Explicit Qt moves, covering-window occlusion, native-release tests and all
  production drag handlers remain intact. Displayed panel-session suite passes.
- Timing-fixture correction: stateReady now checks exact originating workspace
  viewport bounds, rather than host.width>=original frame.width. The latter is
  false when maximizing a large floating panel into a smaller workspace, which is
  now the agreed behavior. Retain host identity, expansion property, original-frame
  restore, no synchronous saves, exact tree restore and observed proxy-paint checks.
  Timing rerun passes with zero timeouts. First Qt proxy-paint p50 expand/restore:
  standalone7.93/2.86 ms, split27.99/27.50 ms, tabs28.37/25.15 ms. These measure a
  fixture and changed viewport geometry, not physical-key/GPU/Resolve latency;
  they do not establish a live speed improvement.

## Final basic-flow pre-install review — d717d12

- Hidden matrix:34/34 PASS, clean unchanged source; receipt
  `build/macos/verification/d717d12f0f-hidden-20261021T101833Z/receipt.json`.
- Displayed matrix:8/8 PASS, clean unchanged source; receipt
  `build/macos/verification/displayed-d717d12f0f-20261021T102131Z/receipt.json`.
  Suites:panel-sessions,panel-groups,native-arrangements,native-workspace-ui,
  workspace-reopen,reliability,controls-hidden,viewer-expansion-latency.
- Complete native-entry flow, exact viewport maximize, all four band combinations,
  late footer command/caller initialization, original-slot Native return, optional
  named arrangements, unsaved restart and group-band ownership have fixture proof.
- Primary native footer identity is preserved; secondary footer mirrors paint the
  complete native source and dispatch its original controls. Actual native custom
  painting, hover/pressed feedback and physical pointer capture need live review.
- Existing ordinary-launch hotkey/remap/workflow dispatch foundation is included;
  native-preset and workflow regression suites pass. No new live remap, Stabilize
  completion or Fixed Playhead result is claimed on d717d12.
- Software built and audited; installed6f395c4 remains unchanged. No install, push,
  merge or publication. User requested this review before installation.
- Next: review, install for live testing, fresh startup, Native entry/drag/bands/
  maximize/save/Native return, remapped keys and Relay/Deliver. If accepted, consider
  a main baseline; Fusion work starts afterwards on isolated branches. Wolfgang
  identity/repository cleanup follows Fusion. Free support is still unverified.

This final documentation checkpoint does not change the production source tested
and built atd717d12; compare src/infrastructure/tests to establish that explicitly.

## Background/Native UI carryovers explicitly reviewed before installation

Jordan requested an explicit review of the former Native UI/Emulator/background
flow. NativeWorkspacePresentation now automatically hides only an emptied native
shell, restores it on content return/page departure, and keeps native arrangements
as the real main window. Native Edit returns original slots and clears the manual
override. No Emulator starter is loaded as a prerequisite for dragging/rearranging.

Remaining carryovers, not silently claimed removed:
- Panel Manager Advanced retains Hide native shell (manual override), restored
  only from explicit background_policy=manual-hidden. Old hide_background and
  native_workspace_mode fields alone do not enable it. Existing explicit override
  settings can therefore affect startup until Native Edit resets them.
- A saved arrangement named Native Emulator remains as a legacy preset; user saved
  arrangements are not deleted/renamed. It is not a second rendering engine.
- The old0.0.1 package/profile bundle still defaults to that Emulator preset and
  its installer text describes the old flow. This was not clearly stated in the
  pre-install review. Update first-install defaults/instructions before0.0.2
  packaging to present Native Edit plus optional saved arrangements. The current
  live-test software replacement must preserve settings and must not run the old
  seed-profile/package-prototype path. No packaging or installer change performed.
- Resolve's main window/native owners remain alive when its NSWindow is ordered
  out. This is ownership-preserving hiding, not unloading Resolve or proving zero
  background processing/latency. Actual shell/page behavior and Relay/Deliver
  remain live acceptance gates; fixtures are not proof of native GPU behavior.

## Reversible clean-start arrangement view — current install request

Jordan authorized hiding manual background controls and the existing arrangements
without permanent deletion, then installation after checks. Use per-arrangement
hidden metadata, preserving IDs/layouts and all existing user settings. New Save
Arrangement As entries remain visible. Advanced > Show Hidden Arrangements reveals
old entries without changing the current layout. No new Emulator/profile mode is
introduced and no sample preset is seeded for this test. Keep existing runtime
backup and verify preferences/arrangement content before and after installation.

## Lowest priority research — clip colors via Qt meta-object interface

After basic flow, isolated Fusion work and Wolfgang cleanup, investigate the
provided lead: clip colors may travel as a typed Qt signal payload (Sm2ClipColor),
and Fusion composition settings may be exposed by UiFusionCompositionSettingsWidgetImp.
Reuse keyboardprobe.h's metaObject()->method(i).methodSignature() inventory technique
to inspect actual objects/signatures, payload type registration, valid arguments,
ownership and GUI-thread invocation. Enumerability alone is not execution proof.
Use an isolated research branch, logs and reversible fixture/live experiments; no
Resolve binary patching or current-session probing. Do not claim clip-color support
until the real signal/slot route and observable result are verified.

### Clip-color research addendum — lowest priority, not current install work

Provided lead names exported delegate types UiMediaPoolClipThumbItemDelegate,
UiMediaStorageFileThumbItemDelegate, UiConformEffectListItemDelegate and UiDBItemDelegate.
Verify the actual active QAbstractItemView/delegate instances rather than inferring
view coverage from exported names. A proposed wrapper delegates original painting
and sizeHint then overlays a hue strip. Preserve original per-view/per-column
delegates, interaction/editor/tooltip/accessibility behavior, ownership, lifecycle
and native delegate replacement; restore only when OpenGate's wrapper is still
installed. Qt's public delegate API is not evidence BMD supports this integration.

Reversible magenta-row probe may establish whether the delegate reaches the chip;
never assume its duration or success. If not, evaluate transparent viewport overlays
with visualRect, clipping, scrolling and model/reset tracking; QProxyStyle applies
only where rendering actually goes through QStyle. Timeline custom painting versus
QGraphicsScene and its overlay route remain unverified. No such probe is authorized
inside the user's live project as part of basic-flow installation.

Proposed extended-color model: stable OpenGate ID/name/hex plus one native fallback
color. Investigate SetThirdPartyMetadata and SetClipColor on actual supported item
types, including whether TimelineItem has the needed metadata API and how repeated
uses of one source clip behave. Native collaborators/filters/sorting retain only
the fallback family; exact-hue ordering/filtering is not thereby supported. Verify
persistence, project round trips, removal of OpenGate and no clip/edit data loss
before claiming extended-color support.

### Clean-start implementation evidence before final build

Old records use hidden metadata, not a new profile/Emulator mode. ArrangementStore
retains all records/find-by-ID, visible lists omit hidden entries and page reorder
preserves hidden record positions. Advanced reveals hidden records without loading
a layout. Save Arrangement As is directly on OpenGate UI; new records are visible
by default. Hidden manual-background checkbox and expander remain in code for
compatibility but have no normal presentation. Current runtime automatic policy
and native shortcuts are unchanged.

Assembled native-entry fixture passes clean startup with two hidden legacy records,
no old preset choices, direct Save As, hidden manual control, new preset creation,
Advanced reveal (four total selector entries including Unsaved) without native
layout change, the existing drag/bands/maximize/Native return sequence, and restart.
Python clean-preparation regression proves unchanged profile/workspace/shortcuts,
record/layout preservation, byte-preserving backup and rejection of a modified
workspace. Hidden workspace-menu suite passes. User now explicitly authorized
installation after final checks; no further review stop is required.

## Current OpenGate / Native flow correction — 2026-10-21

### Live repair checklist after c033f3d (not accepted)

Reference: Jordan's `closest to good.png` / 2026-10-20 07:26:34 screenshot.
Reuse the existing Workspace Toolbar and native Page Navigation. Do not redesign.

- [ ] Permanent main-window top strip: window controls, project title and Panels.
      Panels remains there when Workspace Toolbar is hidden; it does not migrate
      to Inspector or another floating panel. Avoid project titles on panel hosts.
- [ ] Reclaim the existing Workspace Toolbar from the parked native page tree.
      Pin it directly beneath the permanent top strip. Show/hide independently;
      hidden toolbar releases only its own space. No background toggle or setup.
- [ ] Reserve the actual native title-bar safe area. No panel, tab, scale control
      or toolbar may overlap the window controls/project title/Panels.
- [ ] Keep native Page Navigation pinned below content, complete with Home and
      Settings. Hide releases its band. Both/either/neither band works with maximize.
- [ ] Keep Timeline and its toolbar together for now. Remove separate toolbar
      detach control/menu entry; guard independent detach commands. Narrow Timeline
      uses horizontal overflow without clipping native controls or blank painting.
- [ ] Give Mixer the existing float/dock glyph and title drag in its existing
      header. Being nested inside Timeline must not suppress its own controls.
- [x] Close/recall report withdrawn: Jordan confirmed the hotkey was mapped
      incorrectly. No production behavior change is authorized for that report.
- [ ] One readable title per panel/tab. No duplicate Timeline row, raw widget
      identifiers or unexpected project-name substitutions after transfers.
- [x] Shift-W mapping report resolved by Jordan; do not change mappings or
      describe it as a confirmed OpenGate regression.
- [ ] Compare latency against preserved working builds. Trace repeated layout,
      menu/header refreshes, widget scans, persistence and diagnostic work; measure
      drag, maximize/restore and page changes. Logging stays diagnostic and useful.
      Do not claim the main cause or improvement without evidence.
- [ ] Remove whole-Timeline scrolling wrapper. Keep Resolve's native track/ruler
      viewport and its own scrolling; only the attached toolbar may overflow.
      Verify track headers remain painted while resizing and scrolling. This
      rendering failure predates the new flow and is not fixed by rollback alone.
- [ ] Divider drags must resize only. Limit panel-title gestures to the actual
      text/control hit area, reject stale gestures, and diagnose empty retained
      hosts. No claim of resolution until the reported live sequence is tested.
- [ ] Dock targets: retain broad edge targets; use one bounded center tab target
      and neutral interior around it. Passing over a panel does not dock. Release
      on a highlighted target commits; neutral release leaves the window floating.
- [ ] Verify assembled real ownership topology (toolbar inside parked page),
      recovery, persistence, native clicks, rendering and overflow. Fixture passes
      are distinct from live Resolve acceptance. Review differences before install.

Installed c033f3d is a failed live candidate. Uncommitted repair work has not been
installed. Keep the prior builds, user arrangements and rollback checkpoints.
Fusion/platform expansion and release work follow the basic-flow repair.

Repair checkpoint 7687b5e: 37/39 hidden suites passed. Native preset fixture
initially looked focus-dependent. Retained logs from a later failure showed the
stronger issue: immediate assertions preceded queued command callbacks, and the
fixture changed presets before delivering them. Explicit MetaCall delivery fixes
the focused fixture with exact counts; production key dispatch is unchanged.
Native-entry maximize failed for an entirely vacated page; repaired the empty
content fallback and its focused suite passes. Subsequent repair work adds
toolbar-only Timeline overflow, bounded title hit areas/neutral dock space and
last-panel toolbar release ordering. These need a final matrix and live tests.
Installed helper remains c033f3d; no repair has been injected into running Resolve.

45244e8: 38/39 hidden suites passed; the queued-callback fixture correction above
was verified afterward. Final nested-Mixer follow-up removes the window-name
heuristic too: only its own group cell can suppress a panel's native control.
The focused workspace/menu suite passes that additional case. A final source
build and displayed tests are required; Timeline painting, accidental undocking,
empty hosts and latency remain live acceptance gates, not closed by fixtures.

The installed 85fc822 build failed live vacancy reclamation and header overlap.
It is not accepted. The agreed flow now defaults to the existing emulator-shaped
OpenGate workspace, with immutable Resolve Layout, independent Native recovery,
one primary band owner, persistent working state and Native gesture transitions.
See the updated opengate-native-entry-flow-acceptance.md and implementation/evidence
in opengate-workspace-flow-v2.md. Work is isolated on feature/macos-opengate-default-flow.
No new installation or publication has happened. Source checkpoint61679a9 builds;
its expanded hidden matrix had38 passes and a completion-log timing failure that
passed in isolation. A bounded event-consumption wait is being verified in that
fixture; working hotkey production code was not changed for that failure. Final
matrix/displayed checks and live rendering remain open. Do not mark flow complete.

## Revision 3 repair release and fresh-user reset — 2026-10-22

Mixer baseline remains on main. New startup acquisition, individual/stack docking
and real section-title repairs remain on integration/startup-and-stack-repair,
not merged to main pending live acceptance. Runtime 88988d4; packaging/test
checkpoint 75e8217 has identical production source. Universal Mac build passes.
Final clean receipts: 75e8217205-hidden-20261022T172058Z (47/47) and
75e8217205-displayed-20261022T173004Z (9/9), under build/macos/verification.
The first concurrent displayed run failed viewer latency; isolated and final
serial runs passed. No performance improvement or proven concurrency cause claimed.

Numbered entry contract reread: first-open assembly exercises one-shot lazy Index
acquisition, unsaved restart, independent bands, Mixer native-title drag and
maximize, actual floating-host stack drop, and Native ownership return. Geometry
fixtures cover individual/all four section edges and readable composite titles.
Real Resolve rendering, physical/remapped inputs and this candidate's complete
live sequence still require Jordan's acceptance. Windows managed-workspace parity
remains incomplete; its unchanged e3caabf installer is retained and disclosed.

Revision 2 withdrawn. Revision 3 published as prerelease, not latest:
https://github.com/jordantetewsky/OpenGate/releases/tag/v0.0.2-prototype.3
Mac package signed, Apple notarization accepted, stapled, Gatekeeper/payload
verification passed. Both published installer downloads match SHA256 checksums.

At Jordan's request, with Resolve closed, the installed package was uninstalled
using its transactional uninstaller; only its package receipt was forgotten.
Every inventoried installed path is absent, with no matching plugin autoload
leftovers. Current settings moved with verified hashes to Desktop/OpenGate Before
Fresh Install Revision 3 20261022-134904/Settings. Original pre-test presets remain
in Desktop/OpenGate Before Fresh Install 20261022-111757/Settings. Native Resolve
preferences, projects/media and diagnostic logs were not reset. Recovery:
/Library/Application Support/CineWaltz/OpenGate/Transactions/2FC8056B-A91C-4B67-9CD4-6E93BD92332A/Restore Previous OpenGate.command
No revision 3 installation performed: Jordan will download and double-click it.

## October 26 takeover reconciliation

The latest runtime/launch evidence and current acceptance gaps are recorded in
[the reconciliation](opengate-native-loading-reconciliation-20261026.md). It
supersedes historical installed/pending statements: installed ffc7c98; isolated
normal-launch candidate built and locally checked, not installed or live accepted.
Native loading works in the flagged live session; hidden Source reveal and
floating blink fail. Find is unresolved. Ordinary-launch shortcut and command
submenu fixture checks pass; no new live remap/Fixed Playhead/Stabilize result.

## Native command reveal candidate — October 26

Installed ordinary-launch candidate remains unchanged. Its new live diagnostics
prove Source recall rejects Resolve's custom clip view as not-abstract-item-view.
The subsequent uninstalled behavior repair adapts native release-time Source Clip
activation and actual Find/Match Frame QAction triggers to the existing retained
panel doors. Custom-view and standard-view assembled suites pass; universal build
and bootstrap checks pass. See [native navigation repair](opengate-native-navigation-reveal-20261026.md)
for evidence, diff, organization review and exact live gaps. Floating blink is not
claimed fixed. Native Find selection, matching frame/pictures and reveal require
live acceptance; candidate-specific installation permission is still required.
The rest of the product checklist remains open and speed optimization stays paused.

### Find native shortcut path identified — October 26

The latest three-command test accepts tested double-click and Match Frame, but
Find fails. Native R dispatch maps to clipFindClipInMediaPool in the current saved
preset and does not emit the QAction trigger our observer expected. A bounded
uninstalled repair now observes the existing QShortcut activation and reuses the
sole preset reader and panel door; it creates no custom Find command or mapping.
Assembled remapped-key/ambiguity/reassignment checks and native-preset regression
pass; universal compilation passes. See opengate-native-navigation-reveal-20261026.md.
Keep checkpoint c7920d6 recoverable; no main merge or contract completion claimed.

## Accepted navigation checkpoint; blink remains open — October 26

Jordan reports the three tested native navigation paths working and authorizes
merging/pushing their fixes, then investigating floating Source blinking. This
supersedes the earlier pending Find result. No full contract acceptance is claimed.
See [checkpoint scope and evidence](opengate-native-navigation-checkpoint-20261026.md).
Installed payload and user settings remain unchanged by this source checkpoint.

## Mixer panel candidate — October 26

Native navigation checkpoint remains merged in main (`6833b68`). Jordan deferred
the floating Source blink trial after reporting no improvement; it remains
isolated and unmerged. Installed `0f092e3` was reverified read-only against all
four staged bundle files. Mixer development is on `fix/mixer-panel-repair` from
accepted main, excluding the blink trial. No Mixer installation or publication.

See [Mixer repair and evidence](opengate-mixer-panel-repair-20261026.md) for the
independent default leaf, reversible header/expansion constraints, reproduced
retired-wrapper discovery fix, organization review and live gaps. The native GPU
crash is not yet claimed fixed. Startup Timeline compression and the rest of this
checklist remain open; changing the default recipe does not rewrite saved layouts.

Default presentation follow-up: the Mixer-only candidate is superseded. Jordan's
whole-preset clarification led to a reproduced small-weight/pixel-size allocation
defect. The shared embedded/floating sizing repair passes before/after proportion
and saved-position tests; see the Mixer repair note for final build/live status.

## Authorized installation — October 26

Jordan authorized installation of the Mixer/default-presentation candidate.
Installed `6833b68-dirty` from `fix/mixer-panel-repair`, helper SHA-256
`314fd16443c594bc1b296215b407bd33ca21f0d9de6bcb7918e2745ce10dd8f8`. All four installed bundle files
match the staged candidate; Current metadata matches; all 24 protected settings
and preference files are unchanged. Resolve was confirmed closed before install
and checked again by the installer. Rollback checkpoint:
`/Library/Application Support/CineWaltz/OpenGate/Transactions/7FB5D8FC-A564-4E7E-B3E0-1C0B03E4F486`.
Receipt: `build/macos/mixer-default-presentation-candidate/receipt.json`.
This supersedes earlier uninstalled statements. No merge, push or publication.
Native live acceptance remains pending. Launch normally; preserve the current
view with Save as New before selecting Resolve Layout to inspect the updated
default. Check complete panel presentation, then Mixer maximize/restore and
close/recall after Timeline expansion. No launch flags are required.

## Live feedback and nested-section follow-up — October 26

Jordan reports Mixer mostly working and the default's initial appearance mostly
correct. Remaining problems begin during drags/rearrangement. Preserve the new
default proportions; do not redesign the preset to avoid the failing structure.
Evidence: `build/macos/live-mixer-source-20261026/`, including screenshots and all
rotated logs captured at investigation start. Session
`67755275-5c94-4e3d-be38-83f06721e8f8`, PID 34577, installed `6833b68-dirty`.

Source below Media Pool becomes a split section inside the default's Media
Pool/Index tab group. NativeArrangement looked for ANY ancestor tab and suppressed
every descendant leaf header, competing for the section's corner controls. The
other preset's ordinary neighbor structure does not enter that branch. This is
a shared presentation inconsistency, not evidence of a Source loading failure.
The new assembled regression fails all three header/corner assertions before the
repair and passes afterward (`section-headers-before.log`, `section-headers-after.log`).

GroupPanelHeader now determines direct tab-page membership for both embedded and
floating callers. Descendants of a split section retain individual headers; only
a direct tab leaf uses the tab title. Duplicate membership logic was removed from
both coordinators. The shared layout builder specifies right-side text elision
and scrolling for long tab titles. Native styling and real content are retained.

Existing drag logs show active targets alternating with no target, but omit pointer
and destination bounds. They do not establish a Mixer-specific target failure.
Only one Mixer drag appears in the captured session and completes successfully;
most recorded repeated target searches are Source drags. The existing
`dock.target.selection` event now includes pointer and candidate bounds to separate
missing destinations from neutral drop zones. No speculative target-selection
behavior change, new controller, or timer was added.

Jordan later could not readily reproduce after restart. Do not ask for repeated
layout tours: the screenshot structure and deterministic local failure are already
preserved. Exact restart-state differences remain unproven. The follow-up remains
uninstalled; the mostly-working live installation is preserved. Windows runtime
verification remains open.

## Authorized header-repair installation — October 26

Installed approved nested-section header repair at 06:58:58 UTC with Resolve closed.
Helper SHA-256 `e260d08b8992b844b3957f29c752f3bed42fac8e64340d0e4621505d7b408d99`; all four installed payload files and
Current metadata match. Rollback checkpoint: `/Library/Application Support/CineWaltz/OpenGate/Transactions/2EC009F8-CF62-4E57-8329-C39B34CB6333`.
Receipt: `build/macos/section-header-candidate/receipt.json`.

Resolve reopened at 06:59:06 UTC (session `ab819ac1-c778-46b4-a4dc-bac64c15332d`)
during verification. Twenty-three protected files remain identical; Workspace.json
changed with recorded successful runtime saves beginning 06:59:18 UTC, after
installation completed. Its pre-install copy is preserved; the live workspace
was not overwritten to force a checksum match. Earlier uninstalled statements
are superseded. Live header/tab acceptance and docking-target investigation
remain open. No merge, push or publication.


## November 1 Timeline scaling regression and requested rollback

c92fe3b was installed and loaded, then failed live acceptance: missing header
scrollbar, native shortcut/cursor problems and reported audio/video overlap at
300%. Correct click placement and improved content rendering are partial evidence,
not acceptance of the complete scaled workflow. Tab is the user's native Go to
Mouse Pointer assignment; native shortcut events are present in the loaded logs.
The captured topology does not establish the 300% overlap's exact runtime cause.

Jordan requested the earlier fractured checkpoint while repairs continue. Restored
6c3ffb4 at 19:50 UTC, verified 21 managed files/signatures and 197 unchanged protected
paths. No settings/project data were replaced. The complete c92fe3b candidate is
preserved separately. Its follow-up repair branch is
`fix/timeline-header-overflow-input`; detailed responsibility/behavior evidence is
in the November 1 follow-up of the Timeline content plan. Installation, compilation,
fixture passes and native acceptance remain distinct. The restored checkpoint
remains installed; no new live acceptance, merge, push or publication is claimed.

## November 1 pre-install performance and cursor follow-up

`perf/timeline-render-work` adds reusable bounded section rasters and separates
native content damage from geometry reconciliation. The old stateless full-frame
renderer, extra composited image and viewport's inline scene-observer path are
removed. Cursor mirroring moves from the input router into a focused local-event
relay; later native viewport cursor updates retain their artwork and hotspots.
There is one native scene/model and no new global filter, command registry or
preference writer. Both platform callers use shared Qt code; Windows native
compilation/runtime remains unverified.

Six optimized regression suites pass: Timeline content viewport, panel scale,
assembled native entry flow, panel commands, native preset bindings and Timeline
presentation probe. Timeline AddressSanitizer and build-manifest checks pass.
Native contract actions remain mapped to their existing entry points as recorded
in the Timeline plan; component results do not close clauses 9–12. Native trim,
roll, transition cursors, page-return bands/tabs, full GPU rendering, native keys,
restart persistence and playback while editing remain live acceptance work.

The matched optimized synthetic comparison shows lower playhead and pan cost at
all measured scales. At 300%, playhead-loop p95 is 1.173 ms versus 49.714 ms before;
full-pan p95 is 23.907 ms versus 81.609 ms. Panning at 70%/300% still exceeds a 60 Hz
budget in this workload. No promise of arbitrary native playback frame rates is
supported. See the [performance review](opengate-timeline-performance-review-20261101.md)
for workload, evidence, responsibility boundaries and limitations.

The source checkpoints are local. Compilation/staging evidence belongs in the
candidate receipt. The requested 6c3ffb4 installation is preserved; this entry
authorizes no silent replacement and records no new live acceptance, merge, push
or publication.

### Authorized installation — November 1, 23:01 UTC

Jordan explicitly confirmed Resolve was quit and requested installation. Runtime
`61aceef` is now installed. All 21 managed-file hashes and the bundle signature
verify. The clean-source runtime manifest records O2 optimization. Transaction
`6DBDAE32-41E6-4F7A-9C64-D8F83E16D23E` preserves the prior `6c3ffb4` files and
restoration command. Project/preferences are outside the installer inventory.
Local receipt: `build/timeline-performance-install/installation-receipt.json`.
Earlier statements that `6c3ffb4` remains installed are superseded. Native live
acceptance and playback verification remain pending; no merge, push or publication.

### Live failure and requested rollback — November 1, 23:17 UTC

`61aceef` failed live acceptance. Jordan reports stale visual Undo/Redo, failed
Go to Mouse Pointer and feedback dependent on backtick/maximize or maximized
geometry. Pinned blue/red controls working are partial evidence only. Correct
commands, native editing and immediate feedback at every scale/window size are
required; a visually coherent raster or passing fixture alone is insufficient.
Captured logs show 11 Undo/Redo shortcuts and 11 corresponding native action
signals (9 Undo, 2 Redo). They do not show resulting model or pixel changes, so
the redraw/geometry cause remains unproven. Raw session logs and findings are
preserved under `build/timeline-live-undo-redo-review/20261101T231332Z/`.

Restored `6c3ffb4` after Resolve closed, using the authorized rollback transaction.
All 21 managed hashes and bundle signature verify; all 197 protected paths remain
unchanged. Receipt: `build/timeline-performance-install/rollback-receipt.json`.
The failed candidate is preserved separately; no repair, native acceptance,
merge, push or publication is claimed. Earlier installed-61aceef statements are
superseded.

## November 2 Timeline command/result repair candidate

Isolated fix/timeline-native-command-presentation reproduces queued pointer
coordinate failure and stale paint-only edit/Undo/Redo pixels. Native/OpenGate
command tests check state and pixels; trim/roll, workflow completion, scope and
typing are covered. Header/timecode size and all-control scrolling retain native
row alignment. Whole-header pinning replaces selective blue/red freezing.
See the [repair/evidence review](opengate-timeline-native-command-repair-20261102.md).
Timeline/ASAN and relevant regressions pass; synthetic paint-only drag has 20/20
current frames versus 10/20 for rejected 61aceef. Full redraw/drag at 300% remains
about 23 ms, so native 60 Hz/arbitrary playback smoothness is not established.
The header fit limit and native/Windows verification gaps are explicit in the
review. Installed 6c3ffb4 remains unchanged; no new live acceptance, installation,
merge, push or publication is claimed by the source/fixture checkpoint.

### Authorized installation — November 2, 05:13 UTC

Jordan requested installation of the staged command/result repair candidate.
Runtime `503a969` is installed; all 21 managed-file hashes, installed runtime
identity and the strict deep bundle signature verify. All 197 protected paths
remain unchanged. Resolve was closed for replacement. Transaction
`ABB4A3BE-5E18-41C0-AA4A-36943BD9822D` preserves `6c3ffb4` and its restoration
command. Receipt: `build/timeline-native-command-install/installation-receipt.json`.
Earlier statements that this candidate is uninstalled are superseded. Native
command/cursor behavior, page-return toolbar/stacked tabs, Media Pool experience
and playback remain live acceptance gaps; installation does not close them.
No merge, push or publication.

## November 2 temporary custom clip-color painting trial

Jordan authorized installation of isolated `37a90e7` after reviewing its temporary
paint-only scope. It is installed; all 21 managed hashes, runtime identity and the
strict deep bundle signature verify. All 197 protected paths remained unchanged
before launch. Transaction `E216CFDE-9683-483E-AEF6-632B73FA7618` preserves the exact
prior `503a969` installation. Resolve was then launched with the explicit
`OPENGATE_EXPERIMENTAL_RED_PREVIEW=1` environment. Ordinary launches leave the
experiment disabled. Receipt: `build/red-clip-preview-install/installation-receipt.json`.

Native Red painting, menu/selection compatibility and command/edit/playback
behavior remain live acceptance work. Persistent custom colors, the shared
HSL/RGB/hex picker and closest supported native fallback are retained requirements,
not implemented by this temporary trial. Rendering contract/evidence:
`opengate-custom-clip-color-rendering-proof-20261102.md`. No merge, push or publication.

### Timeline-only menu repair installed — November 2, 07:52 UTC

Jordan requested immediate installation without Media Pool. `0480ac1` is installed
and loaded, with corrected unnamed/nested context-menu routing and two Timeline
Red/Clear workflow mapping targets. All 23 managed hashes and the strict deep
signature verify; all 197 protected paths were unchanged before launch. Resolve
was reopened with preview enabled and Media Pool explicitly disabled. Transaction
`856F8A59-EF23-4C88-A4EF-84FCC3414CFD` preserves 37a90e7; the earlier
`E216CFDE-9683-483E-AEF6-632B73FA7618` still preserves 503a969.

Painting, graphics-effect ownership, Timeline selection/cleanup, Media Pool
delegate painting/cleanup, native menu integration and command registration now
have focused modules. The old viewport-owned Timeline menu/filter path was removed;
menu tracking dispatch is shared with the existing command menu. Real nested menu
and native preset mapping fixtures pass optimized/ASAN; Timeline paint and existing
command-menu fixtures pass. Media Pool scale/rename/delegate sanitizer fixtures
pass but Media Pool is not enabled or live accepted. Windows remains unverified.
Native submenu/painting/editing/commands/playback acceptance is pending. No saved
custom color, native fallback, shared picker, merge or publication is claimed.
Receipt: `build/timeline-red-menu-install/installation-receipt.json`.

### Timeline-only Red trial failed native acceptance

Jordan's screenshot shows Green after Red. Runtime 0480ac1 logs show the Red
request #ff0000 reached one clip but found no eligible source fill and changed
zero fill commands. A read-only Resolve API query confirms native track colors
[empty, Green, empty, Green], with the selected clip Green. These are stored
native colors, not evidence that Red paint was converted to Green. Original
colors are not assumed and no project repair/API write was performed. Evidence:
`build/red-native-color-failure-20261102`.

Qt menu activation propagates custom actions to native QMenu::triggered handlers
(including the parent menu). A broad-handler fixture reproduces native color
mutation from the appended action. OpenGate's earlier no-project-writes claim
was incorrect in practice; absence of direct scripting writes did not prevent
that side effect. Source repair isolates only custom activation propagation,
leaves native connections intact, and tests ordinary native actions afterward.

Separate paint repair adds canonical rounded-fill support, primitive counts
without image/text content, and removal of a preview effect when no safe fill
is found. Raster/texture/gradient/native GPU paths are not assumed supported.
The native paint cause remains unverified until a fresh native trial; this source
repair is not live acceptance. Media Pool stays disabled.

### Native palette collision repair checkpoint d6104d8

Built/staged universal O2 d6104d8. Native palette collision/menu and Timeline
rectangle/rounded/raster-only safety fixtures pass with ASAN. Unsupported raster
painting removes only the preview's effect, retaining native model color and
pixels. Wrapper tests pass for all 37 generated workflow entries. Bootstrap,
strict deep signature and temporary install/exact rollback rehearsal pass.
Receipt: `build/red-action-isolation-install/build-receipt.json`.

The new focused IsolatedNativeAction owns temporary native-menu signal leases,
including overlapping activation state and restoration before subsequent input.
The command coordinator constructs its action before adding it to native menus;
ordinary native handler connections are retained. Existing paint-device and
Timeline lease responsibilities remain in their focused modules. Diff reviewed
for state writers, duplicate paths, dependencies and growth. Shared core code is
compiled for both Mac architectures; Windows native verification remains open.

0480ac1 remains installed at this checkpoint; no native project color repair
or new installation was performed. Actual Red painting and native stored-color
integrity require a fresh Resolve trial. The added rounded support is not proof
of the unidentified native paint path; primitive diagnostics distinguish it.

### Source-to-Timeline drag delivery investigation

Installation is on hold at Jordan's request. His recording and session logs do
not show Red-preview activity during the failed drag. A native Qt regression
reproduces zero native moves/drops after accepted entry: QApplication retargets
the mapped events back to the managed display through its global drag target.
Source repair delegates mapped drag delivery to a focused virtual-viewport
dispatcher and removes the old duplicated router path. Existing native damage
and command evidence handle refresh; no polling or command replay was added.

Optimized ASAN drag/source checks pass at 70/100/147/213/300%, including actual
native fixture insertion, preview/cancel/rejection, deferred Source Insert and
Place on Top, and displayed pixels. Broader commands/coordinates/pixels pass in
the latest run, but one stationary-pointer assertion fails while the computer
is in use; an idle-pointer gate remains pending. No complete new full-suite pass
or live Resolve acceptance is claimed. Private root viewport filtering, native
edit APIs and GPU painting still need live proof. Details, organization review
and evidence: `opengate-timeline-source-drop-repair-20261102.md`. Installed 0480ac1,
preserved rollback checkpoints and project state have not been changed.

Clean-source `b516400` universal O2 build, both architecture checks, strict deep
signature verification and native bootstrap tests pass. Final optimized ASAN
drag/source suite passes; broader fixture compiles at this source. Idle-pointer
execution is pending Jordan's availability; nothing was installed. Receipt:
`build/source-drop-repaint-review/build-receipt.json`.

After Jordan closed Resolve, the final-source broader Timeline fixture passes
with zero failures, including queued pointer/shortcut coordinates, command
delivery, Undo/Redo pixels and existing header/overflow checks. Final log:
`build/source-drop-repaint-review/viewport-regression-final.log`. The earlier
pointer-sensitive failures remain preserved. Installation is still on hold;
actual Resolve edit, private root-filter and GPU acceptance remain open.

Jordan then authorized installation. Runtime `b516400` is installed and loaded
in a fresh Resolve process. Temporary install/exact rollback rehearsal passes;
all 23 installed managed hashes and the strict deep signature verify, with 197
protected files unchanged before launch. Immediate rollback transaction:
`6DEE0B12-5577-4E7B-84E6-258F25BE28A9`; older accepted/fractured checkpoints remain
preserved. Timeline-only trial flags are retained, Media Pool disabled. Receipt:
`build/timeline-source-drop-install/installation-receipt.json`. Live native drag,
Insert/Place on Top, repaint and Red-paint acceptance remain pending. No merge,
push, publication or scripted project repair occurred.

### Live follow-up after b516400

Jordan confirmed Source dragging works. The Red/Clear entries are enabled in
runtime logs but clipped offscreen after native menu population. The focused
follow-up adds a real menu scrollbar and screen refitting, explicit Timeline
focus on header-scrollbar click, layout-before-paint ordering, strict raster
slice clipping, and Find Current Timeline in Media Pool through the existing
reveal door. Installed source branch was pushed to Jordan's GitHub at his request;
no package or main merge. Follow-up source remains separate until verified.

Independent timecode scaling is explicitly queued at Jordan's lower priority.
Pinned-left artifacts/full-extent scale bump and actual Red painting remain live
acceptance checks. Details and current test distinctions:
`opengate-timeline-menu-followup-20261102.md`.

### a494785 installation, native color failure and REA investigation

The menu follow-up was built, installed and loaded at Jordan's request. Managed
hashes/signature verify; the exact protected-path comparison and rollback receipt
are recorded in the follow-up note. The final idle-pointer Timeline run passes.
The source branch is pushed to Jordan's personal GitHub; no package/main merge.

Actual Red selection still fails: session 728700b4 records the correct request
but ten cached pixmaps and zero changed fill commands. Native fallback restores
painting. Installation is now on hold. Jordan authorized REA installation and
native color tracing. REA/Ghidra readiness and a real local MCP connection pass;
the native query remains blocked by import timeouts at 330 and 1,200 seconds,
including a reduced-analysis attempt with the identified call-fixup pass disabled.
All sessions close cleanly. This is not a native paint fix or performance proof.

An isolated cache candidate passes optimized ASAN paint/menu regressions, including
the newly reproduced opacity defect and stale-menu-origin repair. Responsibility
boundaries, evidence and remaining gates are documented in
`opengate-rea-color-investigation-20261102.md`. Clip colors remain first priority;
independent subtle track-lane tints are deferred and must never overwrite clips.

### Red cache candidate installed at Jordan's explicit request

Clean-source `7b191f8` is now built, installed, verified and loaded. Both Mac
architectures and bootstrap checks pass; exact rollback rehearsal passes.
All 23 managed hashes/signature and 197 unchanged protected paths verify before
launch. Rollback transaction: `4F798841-F6C0-46B0-ACBF-16603699017D`.
Fresh session `2e8a71ad-1841-4207-9872-dffdb7300405` confirms loaded build with
Timeline Red enabled, Media Pool disabled. Prior installation-hold statements
are superseded for this requested trial. Native painting/input/playback remain
live acceptance; persistent palette/picker are unfinished. Full evidence:
`opengate-rea-color-investigation-20261102.md`.

### Native clip-background renderer candidate installed — November 3

At Jordan's explicit request after the afternoon pause, normal runtime `660cdfd`
is built, installed, hash/signature verified and loaded. All 23 managed hashes
verify; 197 protected paths stayed unchanged before launch. Rollback transaction
`FB425AC4-6D8E-4719-82B2-0E2364CAF993` preserves 7b191f8. The development proxy
probe is absent from this normal installation. Timeline Red is enabled for the
trial; Media Pool colors remain disabled. Native Red in OpenGate, foreground
integrity, editing, Original UI comparison and playback await live acceptance.
Checkmarks, saved palette/picker and portability remain unfinished. Evidence and
the exact mode-switch discovery:
`opengate-native-clip-fill-20261103.md`. No main merge or package publication.

### November 4 continuation: palette candidate and current regressions

The Color Manager and separately gated gradient/texture rendering trial are on
`feat/color-manager-paint`; the live installation remains `660cdfd`. Source
checkpoints `a7c1228`, `ed92e49` and `827c965` distinguish editor/rendering work,
command/display wiring, and scratch-storage evidence. See
`opengate-color-manager-implementation-20261103.md` for the remaining gates.
Native swatches remain locked. Custom presets retain editable names, categories,
ordering, selected gradient stops and individual texture definitions.

Jordan's additional acceptance requirements and evidence:

| Requirement | Current evidence | Still required |
| --- | --- | --- |
| Renaming a bin/clip must retain text input; letters/Shift-letters must not open drawers or panels | Isolated repair `8ed4ab0`, integrated as `226f3ab`; workflow, panel-command and native-preset optimized ASAN fixtures pass, including delayed workflow delivery after editor exit and unrelated native editing shortcut delivery | Live native rename, AppKit and generated-workflow timing in docked/drawer/floating layouts |
| Every menu must work at every supported GUI/display scale; Media Pool is the reported failure | Isolated `5fb2c71`/`9ea066d`, integrated `9288f8e`/`c2e6811`; reproduced child menus becoming embedded graphics items instead of tracked native popups. Reversible canvas flag keeps popups native. Integrated optimized ASAN panel-scale matrix passes at 70–300%, including nested scenes, submenus, action execution and screen bounds | Actual Resolve bins, thumbnails/list, empty space and menus across docked/drawer/floating layouts and display configurations; component proof does not close the report |
| Active native timeline ID must match the highlighted/displayed timeline tab | Explicit November 4 requirement recorded; native identity investigation and cache-boundary review in progress | A verified native identity mapping and rapid-switch/reorder/rename/close/reopen/duplicate-name checks; matching names or indexes alone is insufficient |
| Custom colors save/reopen and survive DRP handoff | Disposable generated-media probe proves namespaced Timeline metadata survives save/reopen and DRP import, while Timeline/clip/source SDK IDs regenerate | Stable per-instance association, preserved native map data, closest stock fallback, returning handoff, project/version parity and native Undo/Redo |
| Builder edits are retained on transfer into the native editor | Transfer now preserves committed presets and separate pending edits; collision/reopen/schema/write-failure checks and optimized ASAN manager fixture pass | Entirely new builder drafts without any saved base require Update Preset before export; actual transfer of Jordan's chosen file remains pending |

The integrated workflow sanitizer, clip-color menu sanitizer and assembled native
Color Manager entry fixtures pass after the rename/menu repairs. These are hidden
Qt fixtures, not live acceptance. Windows shared callers were reviewed; no
Windows Qt runtime pass is claimed. No source merge to main, package publication,
new installation or mutation of Jordan's editing project occurred.

Offline native storage evidence now identifies `ImportExportMetadataBA` as a
per-instance Qt property containing an existing serialized map. Its inspected
setter is FromDb deserialization, not an established native Undo operation.
Resolve-owned entries must be preserved. Native graphics-to-SDK identity and
history attachment remain unresolved; a raw property write is not an accepted
substitute. The retained manifest and limitations are indexed in the color
implementation checkpoint.

### November 6 owned storage candidate; installed trial still temporary

Jordan's manually exported `color pallette.drp` is captured unchanged together
with his trial profile and diagnostics. It has 22 video and 2 audio instances;
no nonempty per-instance hidden metadata is present. It is reproduction input,
not evidence that temporary custom paints saved. His current working project
must not be switched or used for experimental writes.

Separate source repairs `359a752` (actual derived clip identity layouts) and
`12f18b4` (reachable native preset menus) are committed. The negative-skin cache
repair `95bc22b` is also in this lineage. Native-ID guards still reject unknown
layouts/lifetimes/proxies. Menu rows use one reversible, scoped scrolling lease
and the existing palette/command owner. No new persistent assignment owner or
history implementation is claimed. Bounded identity, optimized menu/paint and
final-source assembled optimized ASAN entry fixtures pass.

Universal O2 candidate `12f18b4`, strict signature, 25-file staged inventory and
exact temporary install/rollback pass. It is not installed; actual runtime is
still `4d743ff`. The new storage probe is limited to an owned disposable project
and namespace after SDK/native equality and a reversible property control.
Private native history is excluded. A prepared import/save/reopen/export/import
coordinator passes its offline guards/Qt-codec checks, but has not run in Resolve.

The numbered Native-entry contract was reread and mapped action-by-action to
actual controls, fixture evidence and native gaps in
`opengate-color-manager-update-flow-20261105.md`. Ordinary-launch key contexts
and Commands submenu remain in that acceptance set. Windows/native GPU, custom
Undo/Redo, saved assignment/paint restoration, audio-over-track precedence,
thumbnail modes and full OpenGate → stock Resolve → OpenGate return remain open.
Project switching remains lower priority at Jordan's request. No main merge,
push, publication or automatic project repair occurred.

### November 6 native test outcome: serialization shadow is insufficient

Runtime `1083901` is installed and hash/signature verified (25 managed files),
transaction `944C9BF2-FBE5-4EA6-B287-E9F364F66986`. All 203 protected files were
verified unchanged before reopening. Previous installations and Jordan's presets,
drafts and exported DRP are preserved. This local diagnostic candidate has no
automatic project assignment writer or compiled private-history calls.

Actual audio SDK/native UUID equality and reversible Qt metadata control pass.
Unknown seeded metadata also survives native DRP import/save/export. However, a
new live Qt metadata write reads back but is absent from the saved export, despite
SaveProject success. A separate public native stock-color control survives
save/reopen while the Qt color serialization field remains empty. The native
editable backing record differs from those Qt fields; the direct-property route
is rejected as a completed persistence implementation. Exact receipts and the
canonical backing investigation are indexed in the color update-flow checkpoint.

Native stock Undo/Redo was not run: the scope guard found an editing project and
refused all mutations/keys. Custom Undo/Redo, live custom-paint persistence and
returning non-OpenGate handoff remain open. Do not relabel import-time metadata
survival or reversible property access as those acceptance results. Offline work
may continue while Jordan edits; any further native writer test requires an
empty Project Manager state and a separately verified canonical backing path.

### November 6 evening: canonical storage foundation established

Controlled native audio test passes full payload insertion/save/reopen and DRP
export/import on the remapped clip instance, preserving the unrelated test entry
and native fallback. No markers or live archive patches. Separate actual native
menu stock Undo/Redo control passes. The exact receipts and experimental native
API/schema limits are in `macos-clip-color-metadata.md` and the update-flow ledger.

Installed local binary `0078430a...` (source `f1f802e`) is verified under transaction
`987A6579-239F-41D6-832C-32323491738A`; all 25 managed files/signature and 203
protected files unchanged before launch verify. No automatic assignment writer,
private history calls, main merge or publication. Custom metadata native Undo/
Redo, abort, normal command integration, timeline-tab restoration/paint, recipient
changes and platform/version parity are still acceptance gates. A storage fixture
pass is not a complete color-feature install.

## Speed Editor runtime observation candidate — November 12

The combined contextual-editor installation remains `fef0ea6` (helper SHA-256
`c8eefa7d14e8cf0d489ebff56236cbeb60efd30fb579e4b084901253f84ed5f0`).
Jordan reports the editing flow and persistence working. Physical reassignment
is still inactive. No workspace-contract live gaps are closed by this report.

The next isolated runtime branch adds an explicitly armed observation trace,
unchanged native input forwarding, owned data-pointer leases and inspection of
the native zoom commands. Pointer lease (75), event forwarding (23), and request
protocol (32) fixtures pass; native zoom and command-identity fixtures pass. The
universal helper compiles. See [runtime trace scope, boundaries and gates](opengate-speed-editor-runtime-trace-20261112.md).

Numbered entry acceptance was reread. Existing ordinary-launch hotkeys, command
submenu, native dragging, flat Panels, pinned bands, unsaved persistence and
Native return retain their existing entry points; this pass does not replace or
re-accept their assembled flow. Preserve the combined color/tear-off baseline
when preparing the diagnostic candidate. No installation, live hook or hardware
acceptance has occurred for this runtime pass.

## December 21 input customization candidate

The accepted installed Mac preview remains `925a3d5`. The isolated cumulative
branches add release custody, per-preset keyboard timing, page/panel mapping,
continuous native Audio Level, trackpad profile drafts, a lazy Gesture Monitor,
blue Double Tap artwork, a shared command browser, and aligned Trackpad panes.
The monitor is a global Panel caller and a checked doorway in the customization
header. Dock admission uses a native QMainWindow when present; the floating
fallback and actual Resolve docking still require live acceptance. Native Color
wheel and HDR trackball target discovery remains pending.

Component fixtures passed for release custody, keyboard profile isolation,
keyboard layer selection and save, measured ANSI key boundaries, Trackpad
profile/context/persistence and visible-only monitor subscription. The native
helper compiled before the final context/lifecycle corrections; the final build
and receipt are pending. An unprivileged integration attempt failed to access a
macOS display and was stopped; its incomplete receipt is not acceptance evidence.

The numbered workspace contract was reread. Clauses 1–8 and 10–12 retain their
existing implementations and require assembled live regression acceptance. The
new global Gesture Monitor entry uses the existing flat Panel caller (clause 9)
with a separate checked customization doorway. Its docking, close and recall
must be live-tested, including across page changes and Native return. Existing
ordinary-launch hotkeys and command submenu remain in the regression set. No
installation, public release, main merge or Windows rebuild occurred.

## December 23 chord and panel interaction follow-up

Accepted main remains `3e26c4dd`; installed live candidate was `12399b97` during
Jordan's 17:01 recording. Independent work is in `feature/keyboard-chords`,
`feature/panel-interaction-performance`, `fix/gesture-monitor-retained-artwork`
and `fix/gesture-monitor-native-command`, combined in
`integration/chords-panel-performance-candidate`.

Evidence from installed Resolve: 16 maximize operations had synchronous CPU p95
40.64 ms; restore p95 38.83 ms. The recording shows the Gesture Monitor sticky
artwork lost across a temporary hide. Timeline maximize requested its same
viewport repeatedly over 247 ms. These are not display presentation timestamps.
Premiere ARM64 binary SHA-256 `7dfa9b5079ba7bf82beccff2b31daafa2a92bbfa3b82a1b2bb1086bd7847952d`:
REA opened the image; the provider's broad procedure search did not return usable
results. Xcode symbol/disassembly inspection located `LayoutManager::SetMaximizedFrame`
at `0x103f51c5c`, storing the maximized frame, retaining other frame identities and
performing one virtual layout call. `WorkspaceFrame::UpdateLayout` at `0x103f8cc9c`
retrieves existing child views and positions them. This supports a retained-layout
approach, not a measured Premiere-equivalent frame rate.

The shared splitter now commits the first movement immediately, coalesces excessive
moves, and paints a visible divider. Its nested-layout fixture measured 120 to two
resize notifications, 1.683 to 0.291 ms CPU burst duration, and 120 to 16 paced
notifications with identical final position. Grouped Timeline expansion prepares
final viewport geometry before showing and restores in one transaction; other
panel animations remain. Toolbar sets presentation only when needed. Unchanged
native checkpoint restores still reconcile headers but bypass the full coordinator
refresh. The assembled retained-preset test measured scoped unchanged restore CPU
p95 0.147 to 0.069 ms and managed 0.238 to 0.176 ms. Gesture Monitor hides stop
observation and retain last artwork. Native workflow build now emits both monitor
visibility and maximize targets; dynamic custom-color native registration remains open.

The earlier combined c00ee135 matrix passed 56/57; paced divider assertion failed
under concurrent load and passed on an unchanged isolated rerun. The fixture now
measures settle time while allowing a bounded event delivery interval. Chord editor,
mixed native-context input, monitor hide/show, shared layout, and assembled native
entry/retained preset focused fixtures passed. The final integrated runtime and
hidden matrix will carry their own clean receipt. Windows build and live Resolve
GPU presentation/physical gestures remain unverified.

Numbered native entry contract reread: grouped Timeline maximize uses the existing
content viewport and restore transaction (4, 7, 10); divider retains opaque native
geometry and persistence (8); toolbar/monitor preserve existing flat callers,
pinned band ownership, panel identity and command routing (6, 9). First-open,
preset, page/restart, native-return and direct drag entry points remain exercised
by the assembled hidden flow; displayed/live physical and GPU acceptance (12)
remain required. No install, main merge or publication performed in this pass.

Final runtime `b6b77f52fa` compiled, passed IO bootstrap and the unchanged-source
hidden matrix `b6b77f52fa-hidden-20261223T234457Z` (57/57). Its shared-layout
fixture recorded 120 to 2 burst geometry updates, 1.696 to 0.308 ms CPU time,
and 120 to 17 paced updates, both with maximum 13 ms settled test intervals.
The retained-preset measured fixture and monitor lifecycle tests also passed
independently. Existing hidden native-entry QPainter warnings remain present.

REA/Ghidra subsequently decompiled exact mapped binary regions extracted from
Premiere's installed executable. Maximize at `0x103f51c5c` (764 bytes, SHA256
`1bc260bbc81211008f88e926e3c900c999bc635b2ef9f3aaf6c634b966dbdac3`, evidence
`ev_fce141b8694529c6e51ded291fa6b74634c2f1d5debef15ab04cff51b3c56436`)
and layout at `0x103f589d8` (5108 bytes, SHA256
`99f8e54f3484773777b53771990102e8f9340a984340b72a4fc7851fd122ae35`, evidence
`ev_fb94c9db7016422c9aff4bf3d72c478e064b87ed3e72cb9dc829342b72a6b877`).
Symbolized native call sites show LayoutEnabled, visible frame minimum sizes,
ConstructFrameZones, SetSizeAndPos, PreLayout and FitNodeToRect on the retained
root. The raw-region decompilation has no external bodies or original source.
No live-preview timing comparison with the new OpenGate runtime has occurred.
