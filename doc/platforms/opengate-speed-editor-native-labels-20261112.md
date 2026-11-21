# Native display-label coverage — 2026-11-12

Read-only offline audit of the existing thin ARM64 image, SHA-256
`801848888e276e40cefcc89011155702ddf67bb6ecfccff4de60ff505685e2a9`.
No repository source changes, installation, live attach, hardware or settings writes.

## Scope and recommendation

Thirty-three direct calls to UiKeyDoublePressDetector constructor `0x1058a9cdc`
were enumerated, their 33 enclosing functions disassembled, and 57 callback
functions read. Of these, native detector names cover 30 of the 43 original
Speed Editor buttons (CAM %1 covers nine). Previously recovered native mode
selectors cover three more. **This is 33/43 original-button operation-family
name coverage, not 33 proven independent single-tap actions.** A detector name
labels its original operation family; it does not establish a name for every
gesture, and native result 3 can also be emitted by a released lone-tap timeout.

Recommended interface remains `nativeLabel(key,gesture)`, with an explicit
original-key/gesture label table before the existing truthful fallback. Do not
add assignment descriptors, change gesture schema or label unknown gestures
`No native action`. For press rows lacking a proven discrete action, a
qualified label such as `Trim In — native single press` is honest about the
operation family; plain `Trim In` on a single-press row risks claiming that the
held trim transaction is a one-shot action.

All paths below are relative to `/private/tmp/opengate-speed-editor-trace/`.
`label-detector-<address>.asm` contains the constructor, objectName assignment
and signal-to-callback connection. Summaries retain addresses in
`label-detector-summary.json` and `label-callback-summary.json`.

## Recovered original-button names

These are native operation-family names; use the exact per-gesture table below
when that supplies stronger evidence. Display case/abbreviation expansion is
editorial only, not keyboard-command substitution.

| Key | Display operation family | Detector handler / literal |
| --- | --- | --- |
| smart_insrt | Smart Insert | `0x1046aefd0` / SMART INSERT at `0x11ce6d601` |
| appnd | Append | `0x1046af678` / APPND at `0x11ce6d60e` |
| ripl_owr | Ripple Overwrite | `0x1046afcbc` / RIPPLE OVERWRITE at `0x11ce6d614` |
| close_up | Close Up | `0x1046a90f0` / CLOSE UP at `0x11ce6d625` |
| place_on_top | Place on Top | `0x1046a92e8` / PLACE ON TOP at `0x11ce6d62e` |
| src_owr | Source Overwrite | `0x1046a9494` / SOURCE OVERWRITE at `0x11ce6d63b` |
| in | Mark In | `0x10469ba38` / IN; callback action enum 4 resolves markIn |
| out | Mark Out | `0x10469bc04` / OUT; callback action enum 5 resolves markOut |
| trim_in | Trim In | `0x10469dcf8` / TRIM IN at `0x11ce6d52c` |
| trim_out | Trim Out | `0x10469dec4` / TRIM OUT at `0x11ce6d534` |
| roll | Roll | `0x10469e63c` / ROLL at `0x11ce6d53d` |
| trans_dur | Transition Duration | `0x10469ea8c` / TRANS DUR at `0x11ce6d550`; callback transaction Keyboard Transition Duration |
| esc | Escape | `0x1046ac1e8` / ESC at `0x11ce6d5f7`; callback `0x1046c2928` has context cancellation and Qt key dispatch |
| audio_level | Audio Level | `0x1046a9640` / AUDIO LEVEL at `0x11ce6d6c6` |
| full_view | Full View | `0x1046b02c0` / FULL VIEW at `0x11ce6d662` |
| trans | Transition | `0x1046a981c` / TRANS at `0x11ce6d64c`; context-dependent key/action dispatch |
| split | Split | `0x1046a9f80` / SPLIT at `0x11ce6d5fb` |
| snap | Snap | `0x1046a9d74` / SNAP at `0x11ce6d652` |
| audio_only | Audio Only | `0x1046aa248` / AUDIO ONLY at `0x11ce6d657` |
| source | Source | `0x1046ab800` / SOURCE at `0x11cde907f` |
| live_owr | Live Overwrite | `0x1046b0efc` / LIVE O/WR at `0x11ce6d68e` |
| cam_1 … cam_9 | Camera 1 … Camera 9 | `0x1046b2174` / CAM %1 at `0x11ce6d698` |
| shtl | Shuttle | Existing key 28→mode 2 / setter `0x1009b2240` |
| jog | Jog | Existing key 29→mode 1 / setter `0x1009b2240` |
| scrl | Scroll | Existing key 30→mode 3; Replay/debug path selector 380 remains distinct |

## Exact additional per-gesture labels

| Key / gesture | Safe display label | Exact evidence and limits |
| --- | --- | --- |
| in / press | Mark In | `label-callback-1046c1cd4.asm`: action enum 4→`markIn` through `label-action-dispatch.asm` (`0x10469c964`). An existing IN/OUT timer state can instead select enum 8→`markResetInOut`; this is contextual paired-key behavior. |
| out / press | Mark Out | `label-callback-1046c1d8c.asm`: action enum 5→`markOut`; same paired-key reset caveat. |
| in / double_press | Clear In | `0x1046c1d68`, dispatch enum 6→`markResetIn`. |
| out / double_press | Clear Out | `0x1046c1e20`, dispatch enum 7→`markResetOut`. |
| esc / double_press | Undo | `0x1046c2ba0`, dispatch enum 0→`editUndo`. |
| full_view / press | Cinema Viewer | `0x1046c44ec`, dispatch enum 14→`workspaceViewerModeCinemaViewer`. |
| audio_level / double_press | Add Marker | `0x1046c6064`: only native result 2 selects enum 15→`markAddMarkerCurrentSelected`; result 4 enters a different held mode. |
| trim_in / hold | Trim In | `0x1046c1f54`: result 3→`0x1046b7b50` arg 0; transaction `Keyboard Trim In` at `0x11ce6d56e`. |
| trim_out / hold | Trim Out | `0x1046c1fec`: result 3→`0x1046b7b50` arg 1; transaction `Keyboard Trim Out` at `0x11ce6d57f`. |
| roll / hold | Roll | Existing result 3 callback `0x1046c2084`→transaction `Keyboard Roll`. |
| trans_dur / hold | Transition Duration | `0x1046c2148` checks result 3 and creates `Keyboard Transition Duration` (`0x11ce6d839`). |
| audio_level / hold | Audio Level | `0x1046c5ef8` checks result 3 and starts `Audio Level` transaction (`0x11ce6d896`). |
| split / hold | Move | `0x1046c2bc4` checks result 3 and starts `Move` transaction (`0x11cce9cb1`), with selected-target/context gates. |

Hold labels describe the recovered operation start, not repeat or complete
dial ownership. The same native result code can occur after a delayed release;
this table does not invent a new independently firing native tap or hold action.

The enum→command proof is in `label-action-dispatch.asm`: jump tables
`0x11780b188` (ordinary context) and `0x11780b198` (context 17), and rebased
constant slots at `0x11d7d3cc8` (editUndo), `0x11d7d49e8` (markIn),
`0x11d7d49f0` (markOut), `0x11d7d4a28` (markResetIn), `0x11d7d4a30`
(markResetOut), `0x11d7d4908` (CinemaViewer), `0x11d7d4ae0` (AddMarker).
These are recovered actual command identities used by native dispatch, not
assumed keyboard equivalents. Other contexts can have dedicated branches.

## Keep these out of ordinary Hold / Double press labels

- ROLL double-press-and-hold (result 4) calls `0x10469e250` with kind 14:
  `Keyboard Slide` (`0x11ce6d70f`). Plain double tap (result 2) instead goes
  through context-17 path `0x103c0b350(1)`, not proven to have the same name.
- TRANS double-press-and-hold (result 4) begins `Change Title Font`
  (`0x11ce6d884`) in callback `0x1046c4138`. No ordinary-hold label substitution.
- AUDIO LEVEL and SNAP result 4 enter distinct modes via editor+0x54 (2 / 3).
  Their operation names are not established by this bounded pass.
- CLOSE UP result 3 can become `Change Y Position` or `Live Zoom` depending on
  device predicates; PLACE ON TOP can become `Change X Position`; SOURCE
  OVERWRITE can become `Change Y Position` for another device. Do not make these
  universal Speed Editor hold labels without the device/context condition.
- SMART INSERT / APPND doubles use the same underlying operation with
  editor+0x333 temporarily set. The flag is proven, but naming it "whole clip"
  solely from the printed CLIP legend would overstate this pass.
- FULL VIEW double, SOURCE double and CAM doubles branch by page/context. No
  single universal action name was established here.

## Remaining label gaps

Ten original buttons are not covered by this constructor scan or existing mode
names: `slip_src`, `slip_dest`, `cut`, `dis`, `smth_cut`, `sync_bin`, `ripl_del`,
`video_only`, `stop_play`, `timeline`. The existing slip transaction helper
`0x10469e250` has names Keyboard Slip Source / Keyboard Slip Destination,
but this bounded pass has not completed each physical-key/gesture path to its
specific kind, so they are not claimed as new per-gesture assignments.

No native-action absence was proven for any cell. Missing detector callbacks,
flags or strings do not prove no action: direct handlers and page-specific
paths exist. Keep truthful physical-key fallback for those cells. Complete
43-button × all-gesture naming remains unfulfilled; the table identifies safe
incremental display improvements without changing the compiled candidate.


## Evidence-backed catalog extension — 2026-11-21

The shared catalog now has 16 whole-operation descriptors (previously nine).
Source Overwrite is the sixth press/release family, selector 313, through
consumer `0x102d0d2b4` to detector `0x1046a9494`. Six additional descriptors
retain a complete Begin/Dial/End lifecycle and accept only the Hold assignment
row: Trim In, Trim Out, Slip Source, Slip Destination, Transition Duration,
and Audio Level. Directional rows can reveal the corresponding whole operation
but cannot assign an incomplete update as a standalone native command.
These are semantic descriptors; platform execution must still independently
establish support. No private native calls or runtime routing changed here.

The added Slip identities now have the previously missing physical path:

| Physical key | Native kind / begin | Consumer / entry | Named transaction |
| --- | --- | --- | --- |
| SLIP SRC / raw 12 | Press case `0x1009b3680`, kind 4, begin 299 | `0x102d0b914` → `0x10469e248`, transaction kind 2 | `Keyboard Slip Source`, `0x11ce6d6d2` |
| SLIP DEST / raw 13 | Press case `0x1009b3678`, kind 5, begin 300 | `0x102d08858` → `0x10469e61c`, transaction kind 3 | `Keyboard Slip Destination`, `0x11ce6d6e7` |

Both share native held update 307 and release end 306. The native press table
at `0x1085c317a`, held table at `0x1085c3240`, and consumer table at
`0x1089975aa` establish those links independently of the key legends. See the
retained `press.asm`, `consumer.asm`, `slip-*-entry.asm`, and `slip-body.asm`
in `build/speed-editor-mapping-audit-20261114`, and `held.asm`, `dial.asm`,
`release.asm` in `build/speed-editor-hold-wheel-evidence-20261114`.

The previous exact hold names retain these lifecycle values: Trim In kind 1 /
begin 296; Trim Out kind 2 / begin 297; Transition Duration kind 8 / begin 303;
Audio Level kind 13 / begin 362. Their named transaction callbacks are listed
above. Naming a held transaction does not make it a transferable one-shot action.

### Individual clears and the IN + OUT chord

Fresh bounded reads reconfirm that IN's native DoublePressed connection calls
`0x1046c1d68`, selecting enum 6 (`markResetIn`), while OUT's calls
`0x1046c1e20`, selecting enum 7 (`markResetOut`). Their single callbacks also
check the other key's timer state; when active, both timers stop and enum 8
selects the separate `markResetInOut` operation. This preserves Jordan's chord
observation without replacing or conflating the individual double-clear labels.
The `[7,8]` chord was recorded in capture `9598d306`; that capture alone does
not prove the resulting edit. Dedicated page branches remain native behavior.

The recovered constant slots are `0x11d7d4a28` → `markResetIn`,
`0x11d7d4a30` → `markResetOut`, and `0x11d7d4a38` → `markResetInOut`.
`build/speed-editor-native-names-20261121` retains bounded callback/dispatch
assembly, byte hashes, resolved constants, all-43 coverage, and `findings.json`.

### Display coverage and remaining gaps

Operation-family display names now cover 35 of the 43 physical controls.
Where only the detector family is known, the existing fallback remains
qualified—for example, `Native double press — Camera 9`—and returns no guessed
command identity. The exact original-key gesture table grew from 12 to 14
with the two Slip holds. None of this claims complete gesture naming.

Eight families still use physical-key fallback: CUT, DIS, SMTH CUT, SYNC BIN,
RIPL DEL, VIDEO ONLY, STOP/PLAY, and TIMELINE. Their direct/context handlers
were retained, but this pass has not proven a universal semantic name and
complete lifecycle. Unknown secondary gestures on otherwise named families
also remain unknown. No cell is labeled as having no native action.

The focused naming/browser fixture passes 299 checks. It uses the production
command browser to reveal all 16 descriptors under **Speed Editor**, verifies
separate individual/combined clear identities, rejects incomplete held
assignments, and checks that borrowed native command rows remain unchanged.
Module review: only the existing shared semantic catalog gained production
behavior; no second state owner or alternate dispatcher was introduced. The
catalog's old physical-label fallback is refined in place. Tests reuse existing
catalog checks and the standard Qt fixture runner. macOS compilation and fixture
behavior are verified; Windows runtime, installation, and live hardware execution
are not part of this pass.

### Bounded direct-handler follow-up — 2026-11-21

The follow-up raises operation-family display coverage to **36/43** by naming
SYNC BIN. Raw 31 reaches `0x1046afea4`, which dispatches action enum 1 on press.
The Cut-page branch either operates on its active viewer or falls through
`0x10469cdf0` to constant slot `0x11d7d4898`, whose exact-image value resolves
to `workspaceShowPanelSyncBin` at `0x11ce88ea9`. The Edit branch instead changes
viewer state through `0x102d809d0` and `0x1042a706c`. The catalog therefore adds
only the qualified family label `Native single press — Sync Bin`; it does not
return that QAction ID as a universal native gesture or transferable descriptor.

The other seven retain physical-control fallback. Their boundaries are now
more specific; none is proven to be missing a native action:

| Key | Exact-image observation | Remaining boundary |
| --- | --- | --- |
| CUT | Unmodified Edit path `0x104943ca4` calls `0x104b22f78`, whose transaction is literally `Delete Transitions` (`0x11ce77a3f`). | Cut page uses `0x103b037ec`; a native modifier path uses `0x1046aff4c`. A universal Delete Transitions identity would overstate the checked path. |
| DIS | Edit helper `0x1049459b8` passes type 1 to `0x104943dc8`; Cut helper `0x103b06e04` also handles type 1 or a context-selected default. | Type-to-display-name metadata and both native modifier/default paths are not resolved. Do not infer Dissolve solely from the key legend. |
| SMTH CUT | Edit helper `0x1049459e0` passes type 23 to the same transition helper; Cut page uses `0x103b40ac4`. | Type 23's actual named operation and the Cut widget action need independent proof. |
| RIPL DEL | `0x1046b0290` brackets action enum 13 with owner state `+0x334`; Edit path reaches `0x104917168` and `0x10497d18c`. Other-page fallback loads `editDelete` from `0x11d7d3d60` → `0x11ce35ac3`. | The flag and page-specific operations distinguish this family from blindly invoking a generic Delete or guessed Ripple Delete ID. |
| VIDEO ONLY | `0x1046b0120` selects numeric state 1 or 3 from native modifier state, then `0x1058d1944` routes to Edit `0x102d9c120` or Cut `0x103b44e10`. | The ultimate state-enum name/semantics remain unresolved (`0x1058d2920` / `0x1058d28d8`). |
| STOP/PLAY | `0x1046b9588` chooses among native transport paths. One reaches `0x104693540`, loading exact command `controlStop` from `0x11d7d4e30` → `0x11ce88556`; another emits `UiFirstCutPanelCustomEvent` enum 2 through `0x103b35524`. | The event consumer and current-transport predicates must be established before naming the full toggle as a single transferable operation. |
| TIMELINE | The detector's literal is `NEW TIMELINE`, but primary result 1 at `0x1046c2600` calls `0x1046ab9ec`, which selects context-specific viewer state. Result 3 enters Cut-page popup/key-event work. | Neither the detector string alone nor the printed legend establishes a universal primary command. Viewer state enum 2 and the distinct held path need semantic naming. |

These are static observations of the same ARM64 image, SHA-256
`801848888e276e40cefcc89011155702ddf67bb6ecfccff4de60ff505685e2a9`.
The retained bounded assembly and gap ledger are under
`build/speed-editor-native-names-20261121/direct/`; no live execution, native
mutation, timer inference, or new command IDs were introduced. The seven gaps
may be closed with additional targeted static metadata/consumer evidence; this
pass does not assert that a hardware capture is required for each one.

The updated naming/browser fixture passes **300 checks, zero failures**. The new
check verifies the Sync Bin name without inventing a callable ID or descriptor.
Diff review confirms the production change is one family entry and its evidence
comment in the existing catalog; no new state writer, controller, dependency,
or runtime path was added. `git diff --check` is clean. Installation and hardware
acceptance remain outside this focused naming change.

### Transition-menu metadata follow-up — 2026-11-21

Named-family coverage is now **38/43**. Native UI construction provides the
missing transition type names independently of Speed Editor legends:

- At `0x103b99380..0x103b993bc`, the native Cut transition menu translates
  literal `Dissolve` (`0x11ccd7832`), creates QVariant integer **1**, and passes
  the label/value pair to `0x103b99b98`; the action is stored at owner `+0x50`.
- At `0x103b993fc..0x103b99438`, it translates literal `Smooth Cut`
  (`0x11ccc8d52`), creates QVariant integer **23**, calls the same helper, and
  stores the action at owner `+0x58`.
- These values match DIS's Edit helper `0x1049459b8` and SMTH CUT's Edit helper
  `0x1049459e0`. The Cut SMTH helper also compares the selected action with
  owner `+0x50`, substitutes `+0x58` when equal, then calls `QAction::activate`
  at `0x103b40b18`. Selection/default variants remain native context behavior.

The catalog adds only `Native single press — Dissolve` / `Native single press
— Smooth Cut` family display (and equivalently qualified other gestures).
It adds no OriginalGesture entry, callable QAction identity, transferable
operation, or runtime support. Unknown native gesture behavior stays unknown.

The additional viewer lookup proves TIMELINE's value **2** reaches native
`PlayerSourceModeChanged(PlayerSourceMode)` in both Edit/Cut paths through
`0x10421bdb8`. Qt metadata at `0x108ad60f0`, string table `0x11d7b6798`, and
metaobject `0x11d44fce0` identify signal 67, method-name index 145 and parameter
name index 146. The semantic name of enum value 2 is still unresolved, so this
does not produce a guessed primary label. VIDEO ONLY reaches native state/menu
selection; a nearby named action is explicitly multicam-target-specific and
was not conflated with the insert-target menu without precise wiring evidence.

Five family gaps remain: CUT, RIPL DEL, VIDEO ONLY, STOP/PLAY and TIMELINE.
The retained `direct/enum-followup-findings.json`, bounded assembly and prior
context table document the exact remaining boundaries. Executable held aliases and exact per-context gesture
coverage remain open work; the following lookup continues those boundaries. Production changes stay within the existing
shared semantic catalog, with no runtime writer, state owner or dependency added.

The focused native-name/browser fixture now passes **301 checks, zero failures**;
the added regression requires qualified labels and empty callable IDs for both
transition families. Final diff review covers only these catalog rows, the
focused existing fixture checks, and this evidence record. `git diff --check`
is clean. No installation or live acceptance is claimed.


### Context-qualified consumer evidence — 2026-11-21

This follow-up changes evidence only. Production coverage remains **38/43**:
`nativeLabel` currently has no page or panel argument, so context-specific
meanings below must not become unconditional labels or callable identities.
The existing catalog still owns semantic metadata only; no runtime, ownership,
profile, or native dispatch code changed in this follow-up.

| Physical control | Verified contextual meaning | Exact limitation |
| --- | --- | --- |
| TIMELINE | Primary Edit and Cut branches select viewer source-mode **2**, matching the native **Timeline** viewer button. | The same enum is **Photo Album** in Photo UI; physical TIMELINE's helper handles Edit/Cut only. Held result 3 has a separate Cut popup/key-event path. |
| STOP/PLAY | The ordinary queued event **2** dispatches **controlPlayToggle**. A distinct Cut branch dispatches **controlStop**. | An earlier active-Cut-widget branch enters a range-state helper with a **Convert to marker on clear** transaction. Its complete UI-state meaning is unresolved, so even a universal Playback family would overstate the evidence. |
| VIDEO ONLY | Insert-media state **1** is **Insert Video Only**; state **3** is **Insert Video & Audio**. Native modifier state chooses between these values. | The handler supports Edit/Cut. Nearby multicam-target names describe a different setting. Exact selection/default interaction remains native, and neither state is a new transferable QAction identity. |
| CUT | The unmodified primary Edit and Cut routes both reach the named **Delete Transitions** transaction. | Native modifier/debug-context branches take other paths. This is not proof that every CUT gesture means Delete Transitions. |
| RIPL DEL | The general fallback uses **editDelete**. The Cut route explicitly reads the Speed Editor's temporary **+0x334** flag and enables a separate no-selection operation. | Naming every branch Delete would lose native behavior. The no-selection helper's UI command identity and the selected-target variants remain unresolved. |

TIMELINE's native button is constructed from UI field `+0x48` with action
index **2** and icon `:/Player/Controls/mode_timeline` at
`0x10432653c..0x104326570`. The same field receives translated tooltip
**Timeline**, string `0x11ccbc0bf`, at `0x10433b8bc..0x10433b8e8`.
`UiCollapsibleButtonsWidget::ActionTriggered` is connected at
`0x1043311f0..0x104331244` to closure `0x10433bf58`, whose index-2 branch emits
`PlayerSourceModeChanged(2)` at `0x10433c004`. Photo's button at owner `+0x280`
receives tooltip **Photo Album**, string `0x11ccc9cb4`, at `0x104201950..97c`;
its callback `0x104201ec4` also emits source mode 2. Thus the enum alone does
not provide a globally valid command name.

STOP/PLAY producer `0x103b35524` posts **UiFirstCutPanelCustomEvent** with
QVariant integer 2. Consumer `0x103b45338` compares that event name and, for
payload 2 at `0x103b453c4..3f0`, loads action slot `0x11d7d4e40` pointing to
**controlPlayToggle** (`0x11ce88544`) before calling `0x104d57504`.
The separate stop helper `0x104693540` uses **controlStop** via slot
`0x11d7d4e30`. The earlier Cut predicate `0x103b34e64` compares the current
widget with native UI field `+0x118`; its true branch calls `0x103ba6a00(0)`.
That helper reaches `0x103ba6a78`, containing the **Convert to marker on clear**
transaction (`0x11ce38c2d`) and a state update through `0x101276b64`. This is
recorded as an unresolved special branch, not relabeled from the key legend.

VIDEO ONLY's insert-button construction at `0x1058d1c44..0x1058d1cb4`
pairs **Insert Video Only** (`0x11ce5246a`) with value **1**.
The preceding entry at `0x1058d1bbc..0x1058d1c30` pairs **Insert Video & Audio**
(`0x11ce52455`) with value **3**. The native menu constructor repeats these
label/data pairs at `0x1058d2368..239c` and `0x1058d23e0..2414`, matching the
state values selected by `0x1046b0120` and the menu/button activation helpers
`0x1058d2920` / `0x1058d28d8`.

CUT's Cut-page call at `0x103b03860` reaches `0x104b22f78` with the same
argument values (1, 0) as the Edit path through `0x104943ca4`; that transaction
uses literal **Delete Transitions** at `0x11ce77a3f`. RIPL DEL's distinct Cut
no-selection branch reads native owner `+0x334` at `0x103d22f44` and only then
enters `0x103cd31a0`. That helper gathers candidate targets or computes a
negative range adjustment before `0x1047e1828`; no user-facing identity was
established for those alternatives in this lookup.

Retained evidence is under
`build/speed-editor-native-names-20261121/direct/`: `context-ranges.json`,
`context-qualified-findings.json`, `timeline-ui-*.asm`, `photo-album-*.asm`,
`stopplay-event-*.asm`, `stopplay-special-cut.asm`, `insert-media-*-names.asm`,
`ripple-cut-flag.asm`, and `ripple-cut-no-selection.asm`. These are bounded
reads of the previously identified exact ARM64 image, not live captures.
No installation or physical acceptance is implied. The prior **301-check**
fixture result applies to the two transition-family catalog additions; this
follow-up adds no production changes requiring that fixture to run again.

The final bounded STOP/PLAY predicate check resolves `0x103b34e64` to a
comparison of the current widget (owner `+0x50/+0x58`, with validity check)
against UI object `+0x40` field `+0x118`. It does not identify that widget's
user-facing mode name. Eight direct callers of `0x103ba6a00` were retained in
`stopplay-special-callers.json`; two ordinary viewer paths and two keyboard
callback wrappers share this helper, so it is not exclusive to the Speed Editor.
The exact residual boundary is the UI identity of field `+0x118` and the
meaning of the range state updated by `0x101276b64`. No universal STOP/PLAY
label, callable native alias, or inference from a physical legend was added.
The bounded naming audit stops here with those gaps recorded.
