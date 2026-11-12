# OpenGate keyboard and Speed Editor customization plan

Preserve Resolve’s existing Keyboard Customization editor as native panel content.
Add a Speed Editor tab with the same visual organization, an accurate device
diagram, the full Resolve command catalog, and independent device profiles.
Reuse OpenGate’s panel and persistence mechanisms. This document records the
agreed experience and the implementation gates; it does not establish runtime
support for native device remapping.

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

## November 12 contextual assignment UX implementation checklist

Jordan authorized implementation after investigation, clarified that acceptance is
complete assignment/setup UX before physical remapping, and explicitly rejected
another partial installation. Preserve installed combined `8bd5203` and colors.

Agreed UI: one native-style expandable Panel / Gesture → Command table, with all
five action gestures inside every native context (two directions for a mode).
Context dropdown pinned above the diagram and context rows select the same state.
Selection drives top/front keycap labels and complete tooltips; editor focus never
changes the selected context. Command text reveals the exact command in the browser;
× sits immediately beside that text, clears while preserving key/gesture/context,
and permits immediate replacement. The right behavior selector remains synchronized.
Modifier and mode-selector roles apply across the profile; their actions/directional
pairs and modifier alternatives may differ by context. Native functions have actual
verified names where recovered; uncertain native gesture semantics remain explicit.

Source and fixture status (live catalog and native recorder acceptance remain separate):

- [x] Actual context-qualified catalog adapter, including alias and native scope metadata.
- [x] Context/gesture table and dropdown synchronization, context-specific preview.
- [x] Reveal, replace, clear/reassign, Native, Disabled, inheritance and modifier layers.
- [x] Both mode directions and native-operation compatibility.
- [x] Save, Native/custom switching, import/export, restart and upgrade checkpoints.
- [x] Native keyboard recorder isolation and remove/reassign regression evidence.
- [x] Rendered layout/selection stability and focused regression fixtures.
- [x] Responsibility/diff review and integration into color + tear-off candidate.
- [x] Universal compilation and acceptance ledger with explicit live gaps; installation separate.

Optional monitoring is recorded separately: Shortcut Reference and Input Monitor are
independent panels, never extra tabs inside customization. Create lazily, render only
while visible, and share real dispatch/context state. Reference may follow active
page/panel or show an explicitly selected context. Input animation must distinguish
observed physical events from confirmed execution; hardware-event ingestion is a
later gate, so no simulated live monitor acceptance is claimed in this UX pass.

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

## November 12 follow-up — direct assignment fields and front-edge legends

Jordan rejected the original dropdown/remote Assign-button flow. The agreed
replacement has a command field with a separate Native / Disabled / Custom
selector pinned to its right. Clicking the field or choosing Custom starts
picking from the existing command browser; clicking a command fills the field and
sets Custom immediately. Escape or changing target rows cancels the pending pick
without mutating the profile. Native restores that gesture; Disabled is explicit.
Modifier layers additionally support Inherit. No remote Assign button remains.

Rows have vertical gaps. No Normally heading appears without modifiers; groups
use Without CUT held / While CUT is held when needed. Selecting Use as modifier
hides the empty assignment table/header/divider and keeps the explanation beneath
Button behavior. The surrounding editor keeps its geometry. Red configured-mode
indicators now use a filled illuminated appearance without claiming live LED state.

Keycap geometry has a deeper sloped front face. Single press is on top; double
press replaces the secondary legend on the front edge. Both can show Disabled.
Neither hold-only bindings nor physical names replace those gesture labels. Native
restores physical legends. Text wraps to two lines and elides overflow; hover
retains physical identity and all full gesture assignments. A rendered long-name
fixture was inspected, including its two-line front-edge ellipsis.

Installed `66c5474` live logs establish a real assignment blocker, not user error:
`keyboard.device.command-identities` reports `native-command-identity-ambiguous`,
zero commands, with the QStandardItemModel successfully bound (38 root rows),
PID 87836/session `12fc1454-c6cc-4fd4-9fa1-734227d1ed57`. The source repair permits
multiple model rows only when they reference the same validated owned ActionEntry.
Two distinct records sharing an ID remain rejected. Shared catalog preserves all
alias indices with one label. Focused tests exercise both cases. This is a bounded
repair candidate, not proof the actual live duplicate uses that alias pattern;
repeat catalog validation after loading the candidate before claiming assignment
works. Unresolved competing identities include the ID in diagnostic status.

Organization: SpeedEditorAssignmentField owns the command field and selector;
SpeedEditorAssignmentRows owns grouping/selection. NativeCommandBrowser owns the
pick interaction and cancellation, with no source writes. SpeedEditorCustomization
only wires selection to the existing profile owner. The old single dropdown and
separate Assign-button path were removed, including its unused selection callback.
SpeedEditorAssignmentPreview formats separate primary/secondary labels; the existing
keycap renderer owns faces, wrapping and indicator paint. Native identity checking
stays in the platform adapter and copied-ID catalog. No new profile writer, input
interpreter, firmware call or keyboard preset mutation was added. Shared code is
covered on macOS; Windows runtime remains unverified.

Profile/field fixtures pass including pick/cancel, automatic Custom state, Native
protection, modifier rows, double/single Disabled previews, import/export and restart.
The native identity fixture passes alias acceptance and competing-record rejection.
Final hosted layout checks pass with modifier geometry coverage; combined build
and stage evidence are recorded above. Installed
`66c5474`, its color work and accepted native menu remain unchanged during source work.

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

## November 12 reviewed combined candidate — built and staged, not installed

Main-derived feature commits: `fd7fd31` (assignment rows/modifier configuration)
and `f2ee5df` (fixture snapshot lifetime repair), following `2787d49` (diagram UX).
Combined color-preserving compiled source: clean `66c5474`, including installed
repair `9d08ed0`. Runtime SHA-256:
`97d0eb134330f8d2168b195cd5cc9516b443d97019146ade9dccdab4ea9a4e8a`.
Universal x86_64/arm64 compilation and strict staged bundle signature pass.

Stage: `keyboard-speed-editor-colors-20261112/build/speed-editor-assignments-native-repair-20261112/`.
The reused installer/rollback rehearsal verifies all 25 staged files and exact
restoration in a temporary root, with a settings sentinel unchanged. No actual
install or closed-session protected-state comparison was performed by this work.
The older `speed-editor-assignments-20261112` stage is superseded and must not be
installed. Existing installed repair and all rollback transactions remain intact.

Combined evidence: `rows-layout.log` and `rows-profile-fixed.log` report zero
failures; `rows-quit.log` reports native/floating zero failures;
`rows-preserved-caller.log` reports zero failures with real managed-mount assertions,
Native fallback ownership, independent editor state, divider persistence and
expansion/recall. The earlier concurrent failures remain recorded above. Actual
diff review confirms no changes to color/texture production files or to the
installed repair's two production modules. Panel-session conflict resolution keeps
its combined content-scale and timeline-presentation owners; only divider state
attachment/snapshot/restore/release was added. No new settings writer was added.

Before any install, contract reread: items 4/9 now have Jordan's native menu
acceptance on the installed repair; the candidate retains its exact source.
Items 1–3/5–8/10–12 retain the assembled fixture evidence and earlier live gaps,
particularly workspace vacancy reclaim, native GPU drawing and physical input.
The new row layout, actual native catalog availability/identities and profile
migration need runtime acceptance on the candidate; hardware dispatch remains
inactive. The next runtime gate requires loading this candidate in a fresh Resolve
session. Preserve settings and the current repair during any controlled install.

## November 12 live menu acceptance and preserved installed repair

Jordan now confirms that the DaVinci Resolve menu opens the desired keyboard
shortcuts editor. This closes the previously reported visible menu-entry failure
for the current installation; it is user acceptance, not an inferred log result.
The broader native-entry contract and the unreclaimed workspace-region report
remain separate.

Read-only installed identity supersedes the earlier clean-07c349f baseline:
`07c349f-dirty-native-entry-repair`, runtime SHA-256
`73e1f6e19d5bed0df110c1eeec1e4c3a04421587a0640ee0c53c115dcd319a13`.
Its source was subsequently committed as `9d08ed0` on
`fix/native-inspector-key-toggle-20261112`. The independent repair's receipt is
`build/native-entry-regression-20261112/` in that checkout; rollback transaction
`54C9DECD-B7AB-402A-9F9F-BCA541CF20F8` restores its predecessor. This Speed Editor
work did not perform that installation. The combined candidate includes the exact
repair as `66c5474`, preserving color ancestry and current workspace/panel ownership.
The main-derived Speed Editor branch does not import that unrelated repair.

The first combined runtime (`a3b1bef`) compiled universally but was superseded
before installation because it omitted the newly installed repair. Its stage
receipt explicitly says not to install. The corrected modifier profile fixture
passes after replacing two dangling temporary JSON references in the fixture with
owned copies. One concurrent caller run had two expansion timing failures; its
isolated rerun passed. Do not erase that failed evidence or call it a production
repair. Combined layout and native/floating quit fixtures pass. The preserved-repair
candidate receives a new build/stage and assembled caller run below.

## November 12 assignment rows and modifier configuration — source candidate

Supersedes the earlier gesture-dropdown UI description. Button actions show all
five rows together: Single press, Double press, Hold, Hold + dial left/right.
Jogwheel mode shows both directions together. Active key and Button behavior stay
above the scrollable assignment table; each row shows its current assignment.
Selecting a row makes it the destination for Assign Selected Command or command
double-click. No hidden gesture selector remains. The diagram divider continues
to use existing panel-session persistence. Background outside the physical device
body does not deselect; clearing within its body does not resize the surrounding UI.

Button behavior explicitly includes **Use as modifier**, with a Shift/Control
analogy naming the actual held key and explaining Speed Editor-only scope.
Normally and While CUT is held groups appear together for both actions and wheel
modes. Missing alternate assignments inherit the normal row; explicit Native and
Disabled are separate choices. Disabling a modifier lists affected keys and
individual gestures, allows cancellation, and keeps alternate assignments saved
but inactive. Re-enabling restores them. The modifier key's own earlier behavior
and assignments are retained while it acts as a modifier.

Schema version 2 supports modifier layers and explicit Native/Disabled records.
Ordinary version-1 profiles still load and export as version 1; extended data
upgrades through the existing SpeedEditorProfiles owner. An exact independent
`.version-1-<uuid>` backup preserves the original before upgrade, in addition to
`.previous`. Older installed builds cannot read version 2; rolling back the helper
therefore requires recovering its pre-upgrade profile checkpoint, not asking the
old helper to interpret new fields. No live user profile was upgraded by fixtures.

Module review: SpeedEditorCustomization now only wires the components. Its old
inline gesture/assignment editor and behavior dialogs were removed. Assignment
rows own row presentation and selection; behavior controls own explanation and
confirmation; SpeedEditorProfileEdits owns pure binding transitions. The existing
profile owner remains the sole writer, schema owns validation, and existing
command projection/keycap formatter present layer state. No parallel keyboard or
workspace model, settings writer, hardware reader or dispatcher was introduced.
The shared code is exercised on macOS; Windows runtime remains unverified.

Verification: profile and hosted-layout fixtures pass. Coverage includes modifier
conversion, dependent-binding warnings and cancellation, retained inactive layers,
explicit Disabled double press, Native/custom switching, version migration and
exact backup, export/import and restart, command-model invalidation, preserved
keyboard bindings, selection geometry at two scales and gray-body hit testing.
A rendered modifier/wheel table was inspected. An unexpected fixture dialog exposed
a null optional `modifiers` field inserted during ordinary edits; that source bug
is repaired and unexpected fixture dialogs now fail the test without appearing
over Resolve. This was fixture behavior, not proof of a live profile failure.

First physical acceptance remains Jordan's actual flow: SMART INSRT executes the
Edit command mapped to keyboard 1 (`viewZoomSubZoomOut`); APPND executes keyboard 2
(`viewZoomSubZoomIn`); RIPL O/WR selects a persistent zoom wheel pair; SCRL returns
to native navigation. The IDs were read from the current keyboard preset; Color
and Fusion have separate context entries. SMART/APPND double press must be Disabled.
RIPL in mode behavior has no independent double/hold action. Native/custom switching
must change physical behavior without reboot or duplicate native insert actions.

This candidate does **not** activate hardware remapping, modifier interpretation,
repeat, focused input inspection or the monitor. The [ownership investigation](opengate-speed-editor-ownership-20261112.md)
records exact-image static boundaries and unresolved native held-state, queued
report, release and mode-transition hazards. Real catalog identity/completeness
and native event traces remain required; synthetic fixtures cannot prove them.
Installed color-preserving build remains `07c349f`. New source is not installed.

Separately reported: the November 12 07:11 workspace screenshot has a large unused
upper region with Timeline/Program Monitor below. Treat vacancy reclaim and pinned
right-panel space reservation as live failures, not fixed by this Speed Editor UI.
Jordan directed continued Speed Editor work; no workspace reset/refactor is included.
Numbered native-entry contract item 8 remains open for this report; items 4/9 still
need visible native Keyboard Customization menu acceptance. Other historical
contract evidence and gaps below remain unchanged.

## November 12 active follow-up — assignment editing and stable selection

UX additions requested during this pass: a horizontal divider resizes the device
preview independently of the command/details region. Its proportions persist in
the existing workspace panel record as `content_splitters`, through the focused
PanelSplitterState binding; ManagedPanelSession only wires attachment/snapshots.
The lower region has reachable scrolling when compressed. Native keyboard-tab
widgets and splitters do not opt into this behavior and remain unchanged.

Mapped keycaps show the assigned function, retain the physical key name, and
provide full per-gesture commands/targets/increments on hover. Labels elide when
needed; the tooltip retains the full text. Returning to Native restores original
legends. The device rendering has subtle sloped keycap sides following Jordan's
IMG_9776.JPG photo, with text scaling as the divider enlarges the diagram. A red
indicator marks mode assignments, including custom mode keys; it is not a claimed
live LED state. Native SNAP's indicator slot is drawn inactive. Preview formatting
lives in SpeedEditorAssignmentPreview; the diagram consumes presentation values
and does not read profiles/hardware. Gesture names have one shared definition.

Host-side profile switching is intended to update routing without a device reboot
or device reprogramming. This remains an acceptance requirement, not proven runtime
behavior: transitions must end/cancel active operations, preserve paired releases,
clear queued repeats/residual wheel motion and cleanly restore Native ownership.
No firmware write or device restart mechanism has been introduced.

UX verification: hosted selection/actual divider drag, serialized session
recreation, invalid divider weights and hidden recall pass. The assembled caller
fixture confirms divider data reaches the existing workspace file and survives
coordinator recreation. Profile/keycap/tooltip checks and native/floating quit
fixtures pass. A mapped-keycap screenshot was inspected. Splitter restoration
waits for visible layout and computes pane sizes from available pixels, avoiding
minimum-size clamping of artificial proportion values. No duplicate settings
writer was added; native splitters remain unmodified. Windows runtime and live
Resolve visual acceptance remain pending.

Jordan's live screenshots establish a regression in the installed profile build:
selecting controls/behaviors changes the diagram and lower-view sizing. Clicking
gray areas outside the hardware diagram must not deselect a control. Clicking the
device's gray body or the selected key again may clear selection. Changing Button
actions/Jogwheel mode must preserve the editor and selected key.

Source repair reserves hidden details slots, uses a single-line selected legend,
and gives combo boxes stable sizing independent of contents. Mode help stays below
the assignment rows. The surrounding page's deselection override is removed;
the diagram alone owns blank-body hit testing. Hosted regression checks cover
empty/button/mode/dial selection, behavior/gesture changes, overflow and geometry
at 1.0 and 1.5 interface scales. These are fixtures, not installed/live acceptance.

The next usable milestone is the complete **assign → Save → Native → custom**
flow, with export/import and restart preserving command IDs. Source now wires an
Assign Selected Command button and command double-click to the existing profile
owner, with per-gesture Native reset. The borrowed command model remains read-only;
its device projection supplies device assignments and Assigned/Unassigned filters.
NativeCommandCatalog owns copied stable identities and invalidates them on native
model changes. MacNativeCommandRecords/NativeCommandIdentity own the guarded
ARM64 ABI reads; unsupported platforms/builds fail closed. Actual native catalog
availability/completeness and displayed IDs remain live checks. No hardware
remapping is enabled, and no source-only fixture closes the live menu failure.

The installed color-preserving build remains `07c349f` described below. These
follow-up changes are not yet installed. Do not ask Jordan to test an alternate
physical key on a persistence-only build.

Verification checkpoint: `test-input-customization.sh`,
`test-speed-editor-profiles.sh`, `test-native-command-identity.sh` and
`test-panel-caller-flow.sh` pass on macOS. The profile fixture covers the complete
editing UI, directional mode pairs with native JOG preserved, device filters,
command removal/reset/ambiguity, import/export and a separate-process saved-profile
restart. A proxy-invalidation warning found during testing was fixed by clearing
eligibility immediately but deferring proxy refresh until after native model
transactions. The initial empty-catalog header crash was reproduced and repaired;
the retained-panel fixture now passes that path. A rendered device-page fixture
was inspected. No Resolve hardware event was generated by these fixtures.

Organization review: DeviceCommandProjection moved out of NativeCommandBrowser
and its former inline definition was removed. The browser owns view wiring;
NativeCommandCatalog owns copied-ID lifetime/invalidation; the platform adapter
and bounded reader own native ABI access. SpeedEditorCustomization only edits
through SpeedEditorProfiles. No second settings writer, keyboard mutation or
input dispatcher was introduced. Both platform adapter callers are provided;
Windows runtime remains unverified. Contract items 4/9 still use the existing
native-menu/shortcut/toolbar/flat-Panels routes, with visible application-menu
acceptance outstanding; items 1–3/5–8/10–12 keep their existing session owners and
the earlier evidence gaps. Candidate compilation/installation are recorded
separately when performed.

### Agreed upcoming modifier, repeat and wheel behavior

- Button behavior may become **Modifier**, named for its actual key (for example
  **While CUT is held**). It is an internal Speed Editor modifier, not synthetic
  operating-system Shift/Control. Normal and modified gesture assignments remain
  separate; unassigned modified gestures inherit the ordinary assignment.
- Disabling CUT as a modifier lists only dependent bindings before confirmation.
  Keep those bindings saved but inactive, keep ordinary assignments unchanged, and
  restore CUT's prior behavior. Re-enabling restores the dependent assignments.
  Offer Cancel, Disable Modifier and a way to review affected assignments. Do not
  tell users all keys need reassignment when the normal bindings still work.
- A requested example is CAM 1 single press nudges one frame left, double press
  nudges five frames left, and hold repeats the one-frame command at a configurable
  rate. Repeat must stop on release/cancel; this is not implemented or activated.
- Native timing comes first. Recovered UiKeyDoublePressDetector policies differ
  between keys; the default timeout is 250 ms, but not all single presses wait.
  See the native trace for static evidence and runtime gaps. Do not replace those
  policies with an assumed generic double-tap delay or claim repeat is recovered.
- Jordan's wheel example keeps **JOG** native, assigns **SHTL** to persistent
  previous/next marker navigation and **SCRL** to persistent previous/next edit
  navigation. Left/right assignment pairs fit the current profile schema. The
  selected mode persists after release until another mode is chosen. Hardware
  ownership, wheel thresholds/response, cancellation and native return still gate
  activation; saving such a profile is not evidence the wheel executes it.

## November 12 installation — profile persistence only

Jordan authorized installation. Installed compiled source `07c349f`, runtime
SHA-256 `c4b24b8559f656515553c4117dc39a22817953a0e5721ef233620506914ee92f`.
All 25 installed file hashes and strict bundle signature verified. The closed-session
comparison verified all 204 protected files unchanged before reopening Resolve,
including custom colors. Exact rollback to `cee2ef8` is preserved at
`/Library/Application Support/CineWaltz/OpenGate/Transactions/DF258045-B164-4735-9593-B48ED3CBFE20`.
Receipt: combined worktree `build/speed-editor-profiles-20261112/installation-receipt.json`;
protected verification: `closed-install-20261112-000921/protected-verification.json`.

This supersedes earlier staged-only status. Live profile/restart acceptance and
native application-menu acceptance remain pending. Clarification to Jordan:
this build does NOT yet let the user pick a custom command in the Speed Editor
browser. It saves profiles, imported mapping records and button-behavior choices;
those choices do not change hardware behavior. Next implement native command
selection with stable IDs, then test one physical alternate key after proving
exclusive native/custom event ownership. Do not describe the current UI as
assigning a command that merely does not execute yet.

## November 12 persistence priority — candidate, not installed

Jordan clarified that persistent Speed Editor save/import/export comes before
trying an alternate assignment on a physical Speed Editor key. The bounded
native-menu repair is retained as a candidate; visible menu acceptance remains
open. Do not let that test delay the independent profile work or enable hardware
remapping to demonstrate persistence.

Source branch: `feature/keyboard-speed-editor-profiles-20261112`, based on
main `7c43cc8`. The verified installed helper remains `cee2ef8`, SHA-256
`553154b5e374bddeeec72c4969cdd3dc756470917d93394bdc3d7ffb0b0223d1`;
PID 77111 was rechecked. No installation or user profile edits occurred in these
fixtures. A future candidate must be combined with the color-preserving ancestry.

Implemented profile boundary:

- `SpeedEditorProfiles` is the one injected owner for saved profiles, active
  selection and per-profile recovery drafts. The device tab uses it in production;
  it does not use the keyboard preset or workspace selection as its state owner.
- `SpeedEditorProfile` validates version-1 control/gesture/mode data. Native
  inheritance is represented by absence of an override. Command ID, target,
  units and positive increment survive round trips. Unknown command identities
  are retained and shown as unverified, without execution or label substitution.
- `SpeedEditorProfileControls` owns the familiar selector/menu operations: new,
  duplicate/save-as-new, rename, delete, import/export, discard and explicit
  previous-file recovery. Save commits the current draft. Export explicitly
  exports the saved version; selecting another preset retains each pending draft.
- Native Speed Editor is first and immutable below the UI. Imports are additive
  with new local IDs; duplicate names and protected identities are rejected.
- `AtomicJsonFile` extracts the existing QSaveFile replacement mechanism from
  `ArrangementStore`; the workspace caller now uses it with unchanged format and
  errors. The device owner uses the same mechanism, a lock, stale-writer checks,
  and an exact `.previous` file before replacement. Failed reads/versions/writes
  preserve existing data. Recovery archives the displaced file separately.
- Physical IDs/layout metadata moved from the diagram into `SpeedEditorControls`;
  both diagram construction and profile validation now use that one inventory.
  No duplicate key list, device reader, interpreter or hardware writer was added.

Verification: `test-speed-editor-profiles.sh` passes create/duplicate/rename/delete,
per-gesture/key reset, mixed native/custom data, exclusive mode data, saved/draft
separation, import/export, a separate-process restart, unavailable-command
preservation, duplicate/invalid/version rejection, stale writers, failed backup
rollback and explicit corrupt-file recovery. The actual tab's reset and Save
controls use the injected owner. `test-input-customization.sh`,
`test-panel-caller-flow.sh`, `test-native-entry-flow.sh`, and both native/floating
`test-workspace-quit.sh` pass. A rendered device-tab fixture was inspected. These
are isolated fixtures, not real Resolve profile/restart acceptance.

Remaining assignment gate: the native model's role 357 contains an integer
record pointer, not a persistent command ID; role 358 identifies categories.
Focused static review finds the originating QAction objectName copied into a
QString at record+0x18, but live role types, lifetime and model-rebuild invalidation
are unverified. Do not persist pointers or derive IDs from display labels. The
complete borrowed command tree remains visible; assignment from it stays disabled.
This candidate can persist/import/export assignment data and edit/reset existing
records, but does not yet create a new command assignment through that browser.
See the native trace addendum. This limitation remains explicit in the device UI.

Native-menu fixture evidence: actual Resolve Qt Cocoa menu items reproduce both
Qt target/action synchronization erasing the lease and hidden merged-menu orphans
blocking discovery. AppKit item-change notifications did not fire and were not
adopted. The repair ignores hidden rows, reuses the existing coalesced Qt observer
for the native keyboard QAction, and defers opening through MenuTrackingCommand.
Fallback, validation, native associations, reentrant refresh and quit cancellation
remain covered. The log now says `request_handled`, not `panel_opened`. A passing
real-Qt fixture still does not establish visible live entry parity.

Numbered native-entry contract reviewed for this candidate:

| Items | Actual entry/state path and evidence | Still unverified |
| --- | --- | --- |
| 1–3 | Existing PanelControls/ManagedPanelSession/WorkspacePersistence; caller and Native-return fixtures pass | Real Resolve restart and unchanged colors with a new candidate |
| 4, 9 | NativeKeyboardEntryRoute, flat Panels and toolbar still share the retained owner; real Cocoa route fixture passes | Visible DaVinci Resolve application-menu flow |
| 5, 8 | Existing title/group and retained hide/recall paths; hosting/caller fixtures pass | Actual pointer gestures after installation; existing independent-editor Native exception retained |
| 6–7, 10 | Existing band, scale, overflow and expansion owners; native-entry/hosting fixtures pass | Native GPU painting and second-display acceptance |
| 11 | Shared schema/store and UI compile in Mac fixtures; Windows factory remains unavailable | Windows runtime and non-Edit customization |
| 12 | Profile UI/store and panel fixtures pass separately and in the retained host | Assembled live save/export/restart/import/Native flow; hardware lifecycle explicitly deferred |

Organization review: placement/state coordinators gained only injected-owner
wiring. Atomic replacement and physical inventory moved out of their old inline
locations and those implementations were removed. Profile schema, persistence
and Qt preset dialogs have focused owners. No parallel workspace/keyboard writer,
new native command dispatcher, color change, firmware write or main merge.

### Color-preserving candidate prepared — November 12

Main-derived source commits: `c46a815` (shared atomic replacement), `f8d597f`
(menu repair), `5ab728c` (profile persistence/UI). No main merge or push.
The separate combined worktree `keyboard-speed-editor-colors-20261112`, branch
`trial/keyboard-speed-editor-colors-20261112`, starts at installed `cee2ef8` and
cherry-picks only those changes. Compiled source: clean `07c349f`. Conflicts were
limited to historical planning/audit prose; the combined color ancestry and all
color production files remain intact.

Universal arm64/x86_64 runtime build passed with the input preview enabled.
Candidate runtime SHA-256:
`c4b24b8559f656515553c4117dc39a22817953a0e5721ef233620506914ee92f`.
The combined profile and assembled panel-caller fixtures pass. The prepared
25-file payload passes strict bundle signature verification. Existing installer,
rollback and protected-state scripts were reused; a temporary-root installation
and exact rollback rehearsal passes without changing its settings sentinel.
Stage: `build/speed-editor-profiles-20261112/` in the combined worktree; receipts
are `build-receipt.json` and `transaction-test.json` there. This is preparation,
not installation or live acceptance. The installed runtime hash still matches
`cee2ef8`. Resolve subsequently closed without agent termination. A closed-session
checkpoint captured 204 protected files and copied the profile at
`closed-install-20261112-000921` within the stage. Installation is still pending
Jordan's response to the candidate prompt; no system payload was replaced.

## Authoritative keyboard-only main integration checkpoint

Jordan explicitly authorized merging the keyboard/Speed Editor work and requested
handoff. This integration ports that work onto `personal/main` (`eeb884a`), without
clip-color code or the unrelated Timeline rendering/input implementation. It keeps
main's existing metric-scale owner; keyboard minimum, selected-tab and expansion
state use the existing workspace writer. Shared non-restoring quit handling is a
required dependency for retaining the expanded panel across quit. The shared text
editing predicate was extracted unchanged from main's diagnostics into one helper;
the old inline definition was removed. No duplicate settings or scale owner was
introduced. See [the handoff](opengate-keyboard-speed-editor-handoff-20261111.md).

The installed runtime remains `cee2ef8`, not this main port. Jordan confirms all
other entry points/UI fixes work but the DaVinci Resolve application-menu entry
still fails. One logged native-menu callback returned true; that is not acceptance.
Profile Save/Export/Import and hardware remapping are not implemented. Main's
preview remains opt-in with `OPENGATE_INPUT_CUSTOMIZATION_PREVIEW=1`; Windows
native editor is explicitly unavailable. No release or installer switch is implied.

Verification on the isolated main integration: input customization, native keyboard
entry routing, assembled panel caller flow, native entry flow, and workspace quit
(native and floating) all pass. No main-derived live installation or Windows
runtime verification has occurred. Organization review found only keyboard modules,
shared panel lifecycle/persistence dependencies, and existing caller wiring; no
clip-color files changed.

Future requirement recorded from Jordan: append/reuse ShuttleGlide's established
input work. Once Speed Editor jogwheel events, native dispatch and response are
verified, investigate routing three-finger circular touchpad gestures through the
same timeline input path and improving their response using that evidence. This
is later work, after persistence and exclusive device-event ownership, not a claim
that the curve or dispatch is already understood.

## UI repair checkpoint after planning consolidation

### Live follow-up and keyboard-only merge scope

Jordan reports the other UI fixes working, but the native application-menu entry
still opens the original dialog on `6cfb407`. This explicitly fails entry parity;
the prior fixture pass is not live acceptance of that route. Source inspection
found the Mac adapter rejected nil targets, whereas the local Qt Cocoa source
(`QCocoaMenuItem::resolveTargetAction`) deliberately uses nil for responder-chain
dispatch. The adapter now accepts that case and resolves native validation using
the original selector. A focused fixture covers nil-target routing, native target
refresh, enablement, fallback and restoration; it passes. Small route diagnostics
record whether a native-menu invocation opened the panel. Live causal confirmation
and acceptance of this correction are still pending; no runtime attach was made
because no Resolve process was present during the check.

Jordan's merge scope is keyboard/Speed Editor UI only. The relevant branches are
`feature/keyboard-customization-panel-20261111` (initial panel and cross-mode
persistence) and `fix/input-customization-panel-20261111` (UI/entry corrections).
Their ancestry includes earlier non-keyboard work, so branch names alone do not
define a safe main merge. Prepare keyboard-only commits against current main with
the necessary shared panel dependencies explicitly reviewed. Do not merge the
combined `integration/keyboard-color-preview-20261111` trial or clip-color changes
under this approval. The remaining native-entry check gates the keyboard UI merge;
profile persistence and hardware remapping stay subsequent feature work.

Clean source `6cfb407` is now installed and loaded in Resolve PID 76286 after
Jordan quit for installation. Live UI acceptance remains pending. All 25 managed
file hashes and the strict bundle signature verify. The closed-session comparison
confirmed all 203 protected files unchanged before reopening, including custom
colors. Transaction `37150516-6721-40CB-84B6-AAF82B37314F` retains the exact
previous `954a467` installation; the installation/rollback rehearsal passed.
The feature branch is pushed; nothing is merged to main or published as a release.

Direct inspection of previously installed `954a467` reproduced the native macOS
application-menu entry opening a separate modal keyboard dialog. The Qt menu
lease did not cover that AppKit-owned route. A focused Mac target/action lease
now forwards that menu item to the same retained panel, retaining native
validation, shortcut display and original fallback. Normal teardown restores the
item; application quit disarms callbacks without rewriting the native menu.

Jordan requested **Command–Shift–K** as an entry. The inspected saved preset
currently assigns Command–Option–K to `resolveCustomizedActions`, while
Command–Shift–K belongs to a Fairlight timeline operation. The additional shortcut
is Edit-scoped and checks active-page conflicts/text/modal contexts; it does not
rewrite the keyboard preset or take over Fairlight's assignment. The existing
native assigned shortcut route remains in place.

The toolbar now registers Keyboard & Speed Editor immediately after the existing
Source Monitor / Program Monitor toggles, reusing their visibility callbacks,
checked-state synchronization and narrow-toolbar overflow. The existing expansion
controller retains the independent editor's expansion preference and normal frame
through the existing workspace record. Hiding releases the temporary expansion
slot; recalling reacquires it, so a hidden editor cannot intercept timeline tilde
or block another panel's expansion. WorkspaceSnapshot preserves that preference
when rebuilding the geometry record, and toolbar checks update on visibility
changes rather than waiting for a settings write. Ordinary native/group expansion policy is
preserved. Startup from a hidden expanded checkpoint is tested; actual Resolve
relaunch and second-display behavior remain live checks.

The device preview now exposes Button actions / Jogwheel mode, all five action
gestures, left/right mode directions, conditional mode help, and the Native
assignment preview per action gesture. Save/reset remain disabled; preview choices
are transient and do not edit the protected profile or send device input.

Verification: input customization, panel caller flow, native keyboard entry route
and native entry flow fixtures all report zero failures. Coverage includes the
actual AppKit target/action route in an isolated test process, native fallback and
validation, Command–Shift–K's page conflict policy, expand/X-hide/toolbar recall/
command recall/restore, Timeline expansion while the editor is hidden,
saved-expanded startup, and the agreed dropdown visibility.
These results do not establish the new route works in live Resolve yet.

Organization review: NativeKeyboardMenuRoute is the platform contract;
MacKeyboardMenuRoute owns only the AppKit menu lease. NativeKeyboardEntryRoute
coordinates native/menu/shortcut entry; PanelExpansionController owns expansion
state; ToolbarDoors supplies the existing visibility UI; SpeedEditorCustomization
owns the transient preview. PanelControls wires callbacks and startup restoration.
No new settings/profile writer, hardware interpreter or color implementation was
introduced. The replaced unconditional expanded-close/door-restore paths now use
the expansion owner's policy. Shared changes have Mac fixture coverage; Windows
runtime remains unverified, with the OS-menu adapter explicitly a no-op there.

## Agreed interface

| Area | Keyboard Customization | Speed Editor Customization |
| --- | --- | --- |
| Top preset selector and adjacent menu | Existing native controls and behavior | Same placement and styling; independent device profile selection |
| Device diagram | Existing native keyboard, unchanged | Accurate Speed Editor physical layout, labels, key groups, dial and selected-button indication |
| Selected control | Existing Active Key area | Selected device key, its behavior type and applicable gesture or mode assignments |
| Commands area | Existing native category tree, search, filters and command list | Same organization and complete command catalog, with device assignment state |
| Save and close controls | Preserve native behavior | Save device profile changes; no keyboard-preset writes |

Jordan’s November 11 screenshots are the visual reference. This is an extension
of that interface, not a redesigned settings application. Preserve the keyboard
editor’s current appearance, proportions, controls and minimum content scale.
Larger hosts can provide more space using its native layout behavior. A smaller
outer host must keep all content reachable at that scale through OpenGate’s
existing overflow mechanism; it must not shrink or rearrange native controls.

The whole customization surface is a normal OpenGate panel: flat Panels access,
floating, resizing, tab/group placement, retained hide/reopen, saved geometry and
unsaved workspace restoration. Its Keyboard and Speed Editor tabs share a host;
their selected presets and editing state remain independent. Existing panel and
group ownership must remain authoritative. Follow the numbered
[native entry contract](opengate-native-entry-flow-acceptance.md).

## Speed Editor behavior model

### Native device commands in both editors

Expose a **Speed Editor Commands** category in the existing command browser,
including the Keyboard Customization tab. This is an additive category in the
native interface, not a replacement keyboard editor. Device-native operations
remain distinct from similarly named menu commands: ROLL must not be represented
as Go to Nearest Edit or an approximating navigation macro.

Each exposed operation needs its verified invocation contract: discrete action,
paired press/release, held operation with dial updates, or persistent mode. A
keyboard assignment to a held operation must preserve its complete lifecycle;
one-shot native shortcut activation alone does not establish that support.
Shared command identity and native category registration must be established
before adding displayed rows. Registering only an OpenGate PanelCommands entry
does not make an operation appear in Resolve's native keyboard database.

### Button actions, Jogwheel mode, and Native per gesture

The current user-facing terms are **Button actions** and **Jogwheel mode**.
These supersede the earlier Gesture button / Action button / Mode selector /
Dial mode button wording in dated checkpoints. Jogwheel mode describes a
persistent change in what turning the wheel controls, not only Shuttle behavior.

- **Button actions:** separate assignments for Single press, Double press, Hold,
  Hold + dial left, and Hold + dial right. Single/double press mean the physical
  button interactions Jordan also calls single click/double tap.
- **Jogwheel mode:** pressing this button selects what the wheel controls;
  releasing the button leaves that mode active until another mode is selected.
  Only one persistent jogwheel mode is active. A button configured this way does
  not also carry independent single/double/hold action assignments.

**Native is an assignment choice for each applicable gesture**, not merely a
whole-button behavior option. It means preserve Resolve's actual Speed Editor
interaction for that gesture, including its held/release behavior and context.
For example, overriding Hold + dial left must not silently replace the key's
native single press, double press, hold, or rightward behavior. If a gesture has
no native action, Native preserves that absence; do not invent an action. The
ability to combine native and overridden gestures on the same physical key is
still a dispatch acceptance gate, not a verified runtime capability.

The editor must offer inspectable dropdowns for the behavior and applicable
gesture options. Show the Jogwheel mode explanation only when that behavior is
selected; hide it when no control is selected or when editing Button actions.
Keep the existing native visual style. Any UI-only preview must explicitly say
its selections do not save assignments or change hardware behavior.

Suggested explanation for Jogwheel mode:

> Jog, Shuttle, and Scroll change how the wheel navigates the timeline. A custom
> Jogwheel mode can instead control zoom, move between edits or markers, or adjust
> another directional value. Press the button to activate it; the mode stays
> active after release until you select another mode.

Represent the behavior types distinctly. Resolve native mode selection,
momentary hold-plus-dial behavior, and ordinary command execution need explicit
semantics. Press/release, mode LEDs, dial deltas and page context are part of the
device contract where applicable. Do not add synthetic double-press waiting to
keys that have no double-press assignment. Define precedence for hold versus
double press and ensure one physical gesture produces one intended action.

Profile changes and resets during a held key or active dial gesture need an
atomic transition with no stuck key, delayed command replay or leaked mode.
Test this behavior before enabling hardware dispatch.

### Separate the function from its activation

Timeline Zoom is a function, not inherently a persistent mode. The same function
can be used by separate button actions, by a temporary held interaction, or by a
persistent Jogwheel mode:

| Example assignment | Behavior |
| --- | --- |
| Single press -> Zoom In | One zoom-in action |
| Double press -> Zoom Out | One zoom-out action |
| Hold + dial left/right -> Zoom Out/In | Adjust zoom while held; release returns wheel control to the previously active mode |
| Jogwheel mode -> Timeline Zoom | Turn to zoom after releasing the button, until another mode is selected |

Do not create separate implementations of a function for held and persistent
activation. One verified operation adapter supplies the target and directional
adjustment; the shared interpreter owns activation and begin/update/end lifetime.
Profile data must distinguish behavior, gesture, command/function identity,
target, and any supported increment/sensitivity. Native inheritance is explicit
and distinct from an unavailable command. Round-trip these through save, export,
import and restart before enabling hardware overrides.

### Directional pairs and adjustable values

Jogwheel modes may drive either a decrease/increase command pair or a continuous
parameter adjustment. The following are requested examples, subject to verifying
Resolve's actual command/parameter access; listing them is not a support claim.

| Function | Left/right turning | Target and units to establish |
| --- | --- | --- |
| Timeline or viewer zoom | Zoom out/in | Identify timeline versus viewer; use its supported zoom steps or value |
| Edit navigation | Previous/next edit | Relevant timeline/context; movement threshold per edit |
| Marker navigation | Previous/next marker | Relevant timeline or clip markers; threshold per marker |
| Position X | Decrease/increase horizontal position | Selected image/clip transform; verify native position units and sign |
| Position Y | Decrease/increase vertical position | Selected image/clip transform; verify which sign moves up/down |
| Nudge selected clips | Earlier/later by frame increments | Selected timeline clips, frame rate, selection and track constraints |
| Audio level | Volume down/up | Explicitly distinguish selected clip level from track level; supported dB increments |

The target must be visible and unambiguous in the assignment. Do not silently
substitute track volume for clip volume, image position for timeline placement,
or playhead movement for nudging selected clips. Verify no-selection, multiple
selection, locked/invalid targets, supported page/context and parameter bounds.
Continuous adjustment is preferred where a verified native interface supports
it; repeated discrete commands are a distinct supported path, not proof of a
continuous parameter API. Both require sensible undo behavior and correct gesture
completion/cancellation. These same functions may be used with hold + turn.

### Preserve Jog's natural response

Jordan specifically wants the direct, natural feel of **Jog**, not a custom
Shuttle-style playback-speed control. Start by investigating reuse of native Jog
movement and its processing; do not require an invented acceleration curve or a
curve editor to enable each function.

The [native trace](opengate-speed-editor-native-trace-20261111.md) identified
signed dial movement and fractional-remainder accumulation into integral deltas
in the held-Jog path. This is evidence of a useful mechanism, not proof that the
full ordinary Jog response, acceleration, snapping or downstream processing can
already be redirected. Establish where that response is produced and measure
native behavior before claiming equivalent feel for custom modes.

Each function still needs an appropriate sensitivity or increment. One frame's
worth of movement must not automatically become one marker, edit, zoom step or
decibel. Movement per action/value unit is a sensitivity choice; it does not by
itself require a nonlinear acceleration curve. For discrete operations, preserve
fractional motion between reports and issue steps at an appropriate threshold.
Avoid reporting a successful continuous adjustment when only discrete commands
are available. More elaborate response tuning is conditional on measured need.

Acceptance covers small precise turns, fast turns, immediate direction reversal,
stop response, latency, repeat rate, target bounds and undo. Prevent an unbounded
command queue from continuing after the wheel stops. Reset residual motion at
defined mode/focus/target/connection boundaries so it cannot leak into the next
operation. Verify USB and Bluetooth and test native Jog alongside each custom
function. Do not claim identical feel from source inspection alone.

## Profiles and native reset

The first profile is always **Native Speed Editor**, pinned above custom profiles.
It is protected from editing, renaming, deletion and replacement by import.
Creating a custom profile from it creates overrides; it does not alter the native
baseline. Provide the familiar preset selector and Save as New, Import, Export
and Delete operations, plus the agreed create/duplicate/rename controls within
that established menu pattern.

**Reset this key to native** removes the key’s complete override, including its
behavior type and gesture/mode assignments. Other custom keys remain unchanged.
**Reset this gesture to native** removes only that gesture's override, preserving
the other assignments on the same button. Prove mixed native/custom gestures do
not both dispatch, swallow required lifecycle events or alter native timing.
Selecting Native Speed Editor restores the full native device behavior. Native
defaults can be page- and state-dependent; do not flatten them into a list of
keyboard shortcuts or silently emulate them with approximate macros.

Persist device profiles and their active selection independently of the native
keyboard preset and OpenGate workspace preset. Changing any of these selectors
must not change the other two. Hiding the panel or switching tabs must not discard
pending edits. Match the native editor’s Save and unsaved-change behavior once
observed; draft recovery must not implicitly overwrite saved profiles.

## Reuse and ownership

Source review found these existing boundaries:

| Existing component | Responsibility and planned reuse |
| --- | --- |
| `ManagedPanelSession`, `PanelGroup`, overflow and workspace persistence | Own placement, grouping, geometry, retained visibility and restoration; use their existing production paths |
| `NativeKeyboardNavigation` and `keyboardlauncher.h` | Discover/navigate the real editor and invoke the native menu command; extend this path rather than add another editor launcher |
| Native command views and their Qt models | Investigate a guarded reference to command identity/category data, preserving native ownership and notifications |
| `ArrangementStore` | Own saved workspace entries, IDs, validation and atomic writes; reuse applicable persistence mechanisms after separating workspace-specific policy |
| `ArrangementControls` | Own workspace preset UI operations; reuse operation conventions while keeping device selection independent |
| `WorkspacePresetPolicy` | Protect built-in workspace presets; apply the same protection principle to Native Speed Editor below the UI |
| `NativePresetBindings` | Read native keyboard bindings; it is neither the complete command catalog nor a device-profile writer |
| `ColorPalette` and `ColorPaletteDrafts` | Own color definitions and color draft recovery; reference established mechanisms, without storing device mappings in color state |

The reviewed code has workspace- and color-specific stores, not an established
generic device-profile model. The active color agent confirmed there is no newer
generic multi-profile interface. PanelCommands owns a single Shortcuts.json
binding object, not profile selection; settingsProfilePath selects a legacy
directory, not an independent profile model. Reuse does not mean passing a device
tab the workspace’s active selection object or bending color persistence to own
device state. Coordinate any bounded shared extraction before changing callers.

Inject a reference to one Speed Editor profile owner into its tab and input
dispatcher. Use the existing persistence mechanism through a separate domain
instance. If a shared preset repository boundary must be extracted, migrate the
existing workspace caller to it in a bounded, behavior-preserving change and
remove the superseded implementation. Preserve existing file formats and errors.
Do not leave a duplicate save engine or a model used only by tests.

The native command catalog should be borrowed through a lifetime-safe interface.
The Speed Editor view needs its own selection and device-assignment projection;
assigning a device key must never call native keyboard-binding mutation methods.
Keep labels, categories and command identities authoritative. The Assigned and
Unassigned filters on the device tab must describe device assignments. Investigate
stable IDs and dispatch for commands with no keyboard shortcut; listing a command
does not prove it can be invoked. Do not silently restrict the catalog to the
commands currently assigned in a keyboard preset or to OpenGate’s own commands.

## Native discovery and evidence

The communication protocol exists, but this does not establish a public API.
Resolve’s installed binary contains `SyBMDKeyboardManager`,
`SyBMDKeyboardDeviceMac`, `SyBMDKeyboardDeviceBase`, `EditorKeyboardController`,
and an `OnDeviceInReportRecieved` handler name. It imports macOS HID report and
device APIs. These observations identify a private device/controller path;
they initially identified the search boundary. Subsequent offline arm64 analysis
recovered the HID callback, raw-to-logical key translation tree, native paired
dispatch and separate mode/dial handling. See the
[native trace ledger](opengate-speed-editor-native-trace-20261111.md) for exact
binary identity, addresses, evidence and remaining unknowns. These static results
do not establish a working runtime hook or a native catalog registration API.

A November 11 search of the connected main Resolve scripting API for Speed Editor,
keyboard, shuttle, jog, HID and key mapping returned keyboard-preset operations,
including listing/loading/importing/exporting presets, but no Speed Editor
mapping interface. That is a scoped search result, not proof that no extension
or private interface exists.

Blackmagic’s [keyboard product documentation](https://www.blackmagicdesign.com/uk/products/davinciresolve/keyboard)
describes keys that modify dial behavior while held, and Shuttle/Jog/Scroll keys
that select dial behavior. It documents user behavior rather than a remapping API.

Investigate the boundaries in this order:

1. **Device communication:** reports, key up/down, dial values, connection,
   authentication and output/LED state for USB and Bluetooth.
2. **Interpretation:** button identities, gesture recognition, mode transitions,
   page/context dependencies and the location of native defaults.
3. **Command dispatch:** stable command identities, native invocation, availability
   and undo behavior, including commands without keyboard shortcuts.
4. **Selective override:** establish whether custom keys can be intercepted while
   unchanged keys and dial modes still reach the real native handler exactly once.
5. **Restoration:** prove a per-key reset and the pinned native profile restore the
   same native behavior, including stateful modes and held-button interactions.

Prefer an exposed interface if discovered. Otherwise inspect the private path
with explicit version/ABI checks and a reversible adapter. A pointer or symbol
name alone is insufficient evidence of safe invocation. If exclusive device
ownership prevents mixed native/custom handling, that is a design blocker to
resolve before claiming per-key native reset. Recreating similar macros is not
an acceptable substitute for that requirement.

## Focused customization and the optional device monitor

### Entry points and retained visibility

Jordan proposes a third entry beside the program/timeline viewer: a compact
on/off button for the same Keyboard & Speed Editor Customization panel. Its exact
placement needs inspection of the existing viewer controls before implementation;
do not cover native controls or invent a second panel instance. This is the
customization toggle, distinct from the optional activity monitor's visibility.
The native Keyboard Customization menu/assigned shortcut and flat Panels entry
remain the other two entry routes; their reported live parity issue stays open.

The viewer button's checked state reflects actual panel visibility, including
changes made through X, the editor's Close control and other entry points. Off
hides the retained panel; on recalls it and its selected tab, geometry, scale,
editing state and expanded/normal presentation. Route all entry points through
the existing session/visibility owner and persistence path, not a button-owned
boolean or another settings writer. Preserve native Save/unsaved-change handling.

**Closing while expanded must hide immediately.** It must not require a second
close after shrinking to the prior frame. Reopening should retain expansion;
tilde restores the exact pre-expansion normal frame, subject to available-screen
constraints. Preserve both the normal frame and expanded state rather than save
the screen-sized rectangle as the normal frame. Include restart restoration in
the acceptance checks; it is not established by same-session hide/reopen.

Source diagnosis of Jordan's November 11 report: ManagedPanelSession's Close
filter handles an expanded host before ordinary retained hide and invokes
expandedClosed; PanelControls currently wires that callback to restoreExpanded.
This explains the observed restore-instead-of-close path. Scope the correction
to the independent customization editor while preserving existing native/group
temporary-expansion contracts. No correction is implemented by this document.

Acceptance sequence: open through each entry -> resize/select tab/change scale
-> expand -> X-hide -> viewer toggle recall -> confirm expansion/tab/scale ->
tilde restore exact normal frame -> toggle off/on -> restart and recall. Also
exercise the native editor's Close/Save flow and both Native/OpenGate UI modes.

### Input focus and shared observations

November 11 clarification: pressing a physical control while customizing must
identify that control without performing its timeline action. Merely having the
customization window visible must not capture input after focus returns to the
timeline. Preserve the real keyboard editor's key recognition and assignment
behavior, including normal typing in its search and preset fields. Verify that
hosting the editor preserves native shortcut isolation; do not install a broad
keyboard handler that consumes text entry or duplicates native recognition.

With the Speed Editor tab active and the customization window focused, device
press/release and dial input belong to an inspection context. A press selects the
corresponding control and displays its physical state; release clears its held
indication. Hold-plus-dial can identify the combination to edit without running
the mapped command. Inspection must suppress both native and custom timeline
actions, including delayed gesture callbacks. This requires a verified event
ownership boundary; an observer alone cannot provide suppression. Do not claim
this mode works until native input can be isolated and safely resumed.

With the timeline focused, normal native or enabled custom actions execute once.
The optional Speed Editor monitor observes those same events and their dispatch
results, animating the pressed control and showing the active dial mode and the
command being performed. Opening the monitor must not enable inspection capture.
It is a learning aid modeled on ShuttleGlide's gesture monitor; inspect and reuse
applicable existing behavior before implementing its Qt view. Unsupported native
command identification must be shown as unknown, never inferred as executed from
a button press alone. Distinguish an attempted dispatch from confirmed execution
where the native adapter cannot report completion.

Both views subscribe to one authoritative device-state owner through a
lifetime-safe interface. Do not use a borrowed raw pointer as a lifetime policy
or let either view read the device independently. Keep these concepts separate:

- Editor selection: which control/gesture is being edited; clicking it again or
  the background clears selection without synthesizing a hardware release.
- Physical state: pressed/released controls, held combinations and dial motion.
- Operational state: the exclusive active dial mode and command activity. A mode
  can remain active after its selector is released, including on unlit buttons.

The monitor is an optional Qt panel with lazy construction and visible-only
animation/subscriptions. Hiding it stops presentation work without changing input
processing or losing the active mode. Reopening reads the current shared state.
Focus changes, closing/hiding the editor, tab changes, disconnect and teardown
must cancel pending inspection gestures without replaying them into the timeline.
Define and test handover while a key is held: native/custom handlers must receive
balanced lifecycles, never an orphan release, stuck hold or late press.

## Implementation sequence and module boundaries

This is the current forward order; the dated checkpoints below remain historical
evidence. Read-only native-path investigation may proceed alongside persistence,
but live remapping stays disabled until its prerequisites pass.

1. **Finish installed UI acceptance and entry repair.** Jordan reports the two
   entry points are not delivered. Keep this open despite routing fixture passes.
   Demonstrate the actual native Keyboard Customization menu/assigned shortcut
   and flat Panels entry opening the same retained editor, with native fallback
   only where explicitly unsupported. Verify labels, bounds, focus, scaling,
   selection clearing and persistence in both UI modes. Correct expanded Close
   to retained hide and add the proposed viewer toggle using that same owner;
   prove all three entry routes and synchronized visibility. Preserve native styling.
2. **Complete independent device-profile persistence.** Reuse the existing atomic
   persistence mechanisms through one device-profile owner; extract shared policy
   only if needed. Prove save/load, create/duplicate/rename/delete, import/export,
   restart, draft handling, version/error recovery and immutable Native Speed
   Editor before activating any live mapping. Profiles remain independent of
   keyboard and workspace presets.
3. **Establish device state and exclusive event ownership.** A platform adapter
   receives verified native device events; one shared state/interpreter owns
   physical state, gestures and exclusive dial modes. A focused routing policy
   chooses inspection versus normal native/custom handling. Verify native
   pass-through, focus transitions, balanced releases, disconnect/reconnect and
   no duplicate dispatch. No firmware writes or device reprogramming.
4. **Add physical-input selection in the focused editor.** The device tab projects
   shared state into selection/held feedback; it owns neither a second device
   reader nor command execution. Verify physical presses and hold-plus-dial select
   assignments without timeline actions. Separately verify the native keyboard
   editor still recognizes typing/key assignments without leaking timeline
   shortcuts. Returning focus to the timeline resumes normal input.
5. **Add the optional observation monitor.** A separate Qt presentation module
   subscribes to shared state and dispatch observations, with visible-only
   animations and mode/command feedback. Start with verified native behavior;
   use the same interface for later custom dispatch. It must not consume input,
   execute commands, or change profile selection.
6. **Enable selective remapping and verified native commands.** The interpreter
   resolves saved mappings; a separate Resolve adapter invokes native commands
   and preserves fallback. Verify action gestures, temporary hold/dial and
   persistent exclusive modes, commands without shortcuts, per-gesture and per-key
   native reset, and full native-profile return. Validate directional functions,
   explicit targets/units, Jog response and undo with the same operation adapters
   for held and persistent activation. Add native device commands to both catalogs
   only after their identities and invocation lifecycles are established.
7. **Accept the assembled flow before integration.** Exercise all three entry points,
   focused inspection, timeline use with monitor, save/export/restart/import,
   native return and rollback together. Retain separate source, fixture, install
   and live-acceptance evidence. Main merge remains conditional on Jordan's UI
   acceptance; do not treat this plan as acceptance or hardware support.

Panel coordinators wire these boundaries; persistence, event routing, device
interpretation, native invocation and monitor rendering retain their own jobs.

## Acceptance checks

- Native keyboard tab retains the actual editor, preset behavior and minimum
  content scale. All controls remain reachable in smaller hosts and larger hosts
  use available space correctly. No replacement shortcut database or redesign.
- First open, resize, tab switch, grouping, X-hide, Panels recall, restart,
  unsaved workspace restoration and Native return follow the numbered contract.
- Accurate Speed Editor diagram selects the correct physical key and shows its
  complete gesture or mode assignment. Both tabs expose the same command catalog.
- Speed Editor Commands appears in the existing native command browser on both
  tabs. Keyboard bindings to native held operations preserve begin/update/end
  behavior. Native ROLL and nearest-edit navigation remain separate operations;
  test edit-target selection and playhead position independently.
- Create, save, duplicate, rename, import, export and delete device profiles;
  restore selection and pending edits. Native Speed Editor remains protected and
  first. Keyboard preset and workspace selections are unchanged by these actions.
- Change one key, reset it to native, and verify other custom mappings persist.
  Compare reset behavior against actual native input on the same Resolve page.
- Override and reset one gesture while keeping the same key's other gestures
  Native; verify both native/custom ownership and profile round trips. Inspect
  each dropdown and confirm mode help is conditional on Jogwheel mode selection.
- Use the same directional function through hold + turn and persistent Jogwheel
  mode; verify release restoration, exclusive mode state, explicit target/units,
  parameter bounds, undo, reversal and no queued action tail after stopping.
- Verify single/double/hold/hold-plus-dial, mode transitions, release handling,
  reconnects, profile switching during input, unavailable commands, and commands
  without shortcuts. Check USB and Bluetooth, duplicate events and latency.
- Verify with a live Resolve project as explicitly authorized. Opening, resizing,
  tabbing and inspecting the panel must preserve timeline and shortcut assignments.
  Any dispatch test that edits media needs a bounded reversible test scope.
- Preserve the known live installation, other agent’s color work and quit repair.
  Record source, compilation, fixtures, installation and live acceptance separately;
  report Windows verification gaps rather than infer parity from shared code.

## Current checkpoint

Branch: `feature/keyboard-customization-panel-20261111`, based on `809c747`.
The native editor was opened and closed normally in project `WK 30 111126` without
editing assignments. Its panel-hosting lifetime has not been verified. No helper
was installed, no device takeover occurred and no input dispatch was changed.

The initial standalone profile-store draft was moved out of `src/` into ignored
`build/design-drafts/` pending the reuse decision. It is not integrated, tested or
the approved persistence architecture. The first UI candidate now exists in source and compiles. Full device-profile and
input-dispatch implementation remains outstanding; see the checkpoint below.


## First visible candidate — November 11, 17:30 checkpoint

Jordan prioritized a live-testable native keyboard panel with existing panel
scaling and a rough, accurately styled Speed Editor tab before finishing hardware
remapping. The device diagram now matches the physical key layout and white,
space-gray, dark-gray, red FULL VIEW and black-dial color groups.

Implemented boundaries:

- `NativeKeyboardEditor` platform adapter constructs the actual native editor for
  the exact inspected arm64 image. Native opener is stack-owned/modal, so it is
  not reused as a retained pointer. An owned object runs native initialization
  with a temporary instance-local exec override; the original vtable is restored
  before hosting. Native Save/reject methods remain authoritative.
- `InputCustomizationPanel` owns one editor and sibling device tab parked in the
  existing workspace. `PanelControls` only wires registration/entry/close.
- `SpeedEditorDiagram` owns physical drawing and selection.
  `SpeedEditorCustomization` owns the device-tab preview; mapping/profile writes
  are visibly disabled. Native Speed Editor is the sole current device profile.
- `NativeCommandBrowser` borrows native source models through independent
  read-only projections. Native runtime catalog discovery/completeness is not yet
  verified. The new Speed Editor Commands category is not registered yet.
- `ManagedPanelSession` continues to own placement/grouping/scaling/persistence.
  The new surface opts into existing overflow and a 100% minimum content scale.
- Exact-image verification moved out of the clip inspector into
  `MacNativeImageVerification`; the old duplicate implementation was removed and
  both real callers use the same verifier. No color state or swatch wiring changed.

Evidence: universal Mac runtime build passes; hidden input-customization fixture
passes native-like lifetime/Save callback retention, tab switching, hide/recall,
group attach/detach, explicit session parking, metric scale/reset, restored minimum
and narrow-host overflow. Diagram fixture and rendered layout checks pass.
These use a fixture dialog; they do not validate actual native construction,
painted keyboard scaling, model coverage, Save/Cancel or app teardown in Resolve.
A review found and repaired callbacks surviving the plain owner's abandonment
and restored scales bypassing the native minimum.

Actual entry points in the candidate: flat Panels entry and OpenGate's Keyboard
Shortcuts command route to the same panel owner. Resolve's original menu action
still opens its ordinary native dialog; intercepting that entry is not complete.
Current inner tab is retained in the live object but not yet restored across
restart. Pending native edits survive hide/tab changes in the retained editor;
restart recovery for those edits is not implemented. Complete device profile
persistence and remapping are deferred to the next milestone, not claimed done.

No candidate installation, live native factory invocation, project edit, merge,
push or publication has occurred. Windows is explicitly unavailable for native
editor construction; Mac x86 compiles but the factory rejects an unsupported
image. The color thread owns the current live test window. Preserve its runtime
and incorporate its current source before any combined installation.


### Numbered native-entry contract mapping for this preview

| Contract | Actual path / present evidence | Remaining live or integration gap |
| --- | --- | --- |
| 1. First/restored launch | Existing PanelControls inventory; new panel gated by experiment flag | Actual first open and restored native editor not tested |
| 2. Workspace presets | Existing WorkspacePresetPolicy untouched | New panel placement saved/reloaded in real preset not tested |
| 3. Original Resolve UI | Input panel is retained independently during Native return; same session/store | Actual native editor return/lifetime not tested |
| 4. Native hotkeys/temporary maximize | Existing command routing retained; own shortcut editor route targets panel | Ordinary Resolve menu still opens its modal editor; live key contexts untested |
| 5. Native-origin dragging | Existing session/group callbacks retained | Direct dragging from original native editor not implemented |
| 6–7. Pinned bands | Existing workspace owners untouched | New panel with every band combination not exercised live |
| 8. Title drag / retained X | Existing host and retained hide/recall; fixture passes | Actual title/pointer interactions and native Close prompt untested |
| 9. Flat Panels / grouping | New panel registered in existing flat inventory; group fixture passes | Live menu appearance, nested selection and original-menu parity untested |
| 10. Scaling / maximize / overflow | Existing metric scale and overflow; reset/minimum/overflow fixture passes | Native painted keyboard geometry/input and maximize require live check |
| 11. Page state / platform | Existing Edit session; universal Mac compilation | Other pages unverified; Windows native factory explicitly unavailable |
| 12. Assembled experience | Hidden native-like tab/session sequence passes | Real first-open through Save/restart/Native flow remains open |

This is the first visible prototype milestone. It is not full acceptance of the
numbered contract or of Speed Editor remapping/profile persistence.

### Size persistence in either mode — November 11 follow-up

Jordan explicitly requires the keyboard panel's size and scale to persist in
both OpenGate and Native modes. For this owned customization window, opening
and moving it must leave Native mode selected. Explicit docking/grouping with a
workspace surface still enters OpenGate. This is a deliberate scoped exception
to contract item 5, which continues to apply to native workspace panels.

`PanelControls` coordinates the existing retained session across mode changes;
`LayoutIndependentPanelState` transforms an incoming workspace preset around
the panel's existing saved record and removes conflicting preset group/native
membership. It owns no state and writes no settings. Existing workspace settings
remain the only persistence path. Native return detaches an explicitly grouped
customization panel back to its saved floating frame instead of parking it.

The caller fixture exercises actual PanelControls entry, Native return, close /
recall, workspace selection and coordinator recreation with a fixture editor.
These checks do not replace actual Resolve restart and native-editor acceptance.
The preview remains Edit-page scoped; both modes does not yet mean every page.

Expanded caller result: `panel caller flow failures=0`. It covers conflicting
preset size/scale, floating and native preset membership, Native close/recall,
explicit docking and Native extraction, and actual coordinator teardown /
recreation. The internal title-drag path uses a synthetic header wired by the
existing decoration lifecycle; real native decoration remains a live check.
Universal arm64/x86_64 build and strict signature verify, with preview enabled.
Runtime SHA-256: `2a893bbff7be300acf1eebecbae51a04b15165d9debcc85828c4d2f0935bdebe`.
The existing input-customization regression and assembled native-entry regression
also pass: `input customization failures=0`, `native entry flow failures=0`.

Organization review: incoming-preset projection lives in the stateless policy
module; PanelControls retains coordination only. The former direct overwrite of
every panel record is replaced by the policy-transformed workspace. No settings
writer, profile store or native command dispatcher was added. Shared behavior is
exercised on Mac; Windows runtime remains unverified and its native factory is
unavailable.

The explicit local build option `OPENGATE_INPUT_CUSTOMIZATION_PREVIEW=1` enables
the existing experiment at process startup and is recorded in the build
manifest. This makes an installed preview reachable on ordinary relaunch without
modifying global launch settings. Default builds retain the opt-in gate.

### Live preview corrections — November 11, 18:30 follow-up

Jordan's screenshots established that the native editor and device tab open in
Resolve. They also exposed cropped tab text, an embedded dialog that can move
inside its tab, and selection highlights that cannot be cleared. Those are bugs,
not accepted preview behavior.

The agreed correction keeps two entry points (Resolve's native Keyboard
Customization action/assigned shortcut and Panels) for the same retained editor.
Dockability is not being redesigned in this pass. Floating tilde expansion uses
the current screen's usable area and restores the original frame. The owned
editor gets a screen-bounded baseline host minimum; enlarged content continues
using bounded overflow. Position, size, scale and selected tab use the existing
session/settings path in either UI mode.

The owned tab bar measures complete labels and retains native tab chrome. A
focused embedded-dialog guard prevents native header movement from displacing
content within the page while leaving native preset/command/Save input intact.
The device diagram allows empty selection: a second click or empty-background
click clears the selection. This is editor selection, not active hardware mode.

The button-behavior terminology is Action button and Dial mode button. The
latter persistently chooses what the jogwheel controls, permits only one active
mode, and excludes other button gesture assignments. Current Native profile
remains read-only in this UI preview; input dispatch/profile writing is still
outstanding. A lazy, optionally visible device activity/mode monitor is a later
part of this feature and is not included in these UI corrections.

Correction verification before build/install: `input customization failures=0`,
`panel caller flow failures=0`, `native keyboard entry route failures=0`.
The tests exercise a deliberately narrow tab style at multiple font scales,
embedded native-dialog displacement, empty selection on repeated/background
clicks, current-screen expansion through the real coordinator, exact restore,
minimum sizing, selected-tab persistence through coordinator recreation, native
menu/assigned-shortcut routing, fallback, and queued requests after quit.
These are fixture results; the replacement is not yet installed at this entry.

Organization review: InputCustomizationTabBar owns label measurement/painting;
EmbeddedDialogAnchor owns only embedded positioning. PanelTabSelection binds to
existing session snapshots; applyPanelFloatingMinimum supplies only screen-bounded
host constraints. NativeKeyboardEntryRoute leases the existing native menu row
and handles its assigned shortcut, restoring original connections on normal
teardown and abandoning UI restoration on quit. PanelControls wires these
components. No new profile/settings writer, color reader, assignment/history
implementation or hardware input dispatcher was added. Shared callers compile
on Mac; Windows runtime and actual second-display behavior remain unverified.

The broader native-entry regression caught three old-panel expansion assertions:
applying screen bounds to every standalone floating panel changed their existing
workspace behavior. Screen expansion is now an explicit Target policy enabled
only for the layout-independent input panel. Ordinary native/workspace/group
panels retain their existing content-viewport expansion behavior.

### Profile persistence before live remapping

Jordan explicitly set the next milestone order after the UI test: establish
independent device-profile saving, loading and import/export before activating
hardware remapping. Profile round trips must preserve stable control/command IDs,
gesture assignments, dial-mode definitions and native-reset semantics. Validate
versions and unavailable commands without silently replacing valid profiles;
use atomic writes and a tested recoverable prior version. Keep the pinned Native
Speed Editor profile immutable and keyboard presets independent.

Live remapping remains disabled until the native event ownership boundary is
verified: one physical gesture must produce one intended action, without both
OpenGate and Resolve executing it. Establish native pass-through, temporary
hold/dial versus persistent exclusive mode behavior, release/cancel handling,
disconnect/reconnect, and return to native operation before enabling overrides.
This is host-side input/command adaptation; firmware updates, firmware writes,
and persistent device reprogramming are outside this feature. The current UI
build performs no device remapping or firmware writes.

Corrections installed at clean source `954a467`, with all four fixture suites,
universal build, signature and install/rollback rehearsal passing. Resolve loaded
that build after installation. Real UI acceptance is still pending; main merge
is conditional on that acceptance, not on compilation or fixtures alone.
