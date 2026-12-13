# OpenGate color workflow — agreed task list, November 3, 2026

This is the consolidated color task list from Jordan's discussion. Checked items
describe observed results, not completion of the whole feature. Existing Timeline,
input, scaling, repaint and workspace requirements remain in the
[repair checklist](opengate-repair-checklist-20261024.md) and
[Timeline plan](opengate-timeline-content-plan-20261030.md).

## December 11 shared paint and page acceptance

Use one Color Manager for Timeline clip, track, and Media Pool color entry
points. All three use the same named solids, gradients, textures, picker, and
committed swatch definitions. Each target keeps its own assignment and valid
Resolve fallback at its own scope. Stock recipients see the target's native
fallback, and returning to OpenGate restores the exact paint.

- [ ] Edit a named swatch in Color Manager. Existing assignments update in
  OpenGate layouts and Use Original Resolve UI, including the active Timeline
  and previously unopened Timelines. Verify paint, fallback and repaint through
  save/reopen and handoff. Preserve native labels, waveform, thumbnails,
  playhead and selection.
- [ ] Apply the same swatch to ordinary video, audio, compound and multicam
  instances, separately and in mixed selections. Test initial application to
  a clip with no explicit color, update, trim, Undo/Redo, save/reopen and DRP
  handoff. Compound and multicam paint follows the Timeline instance. The
  source, angles and underlying clips retain their own separate assignments.
- [ ] Exercise Edit → Fairlight → Color → Edit and then project reopen.
  Fairlight renders the assigned paint on its audio Timeline. The Color page
  displays the corresponding clip colors on its clip surfaces. Both consume
  the same project assignments. Confirm the presentation for other pages and
  surfaces with Jordan before adding page-specific styling.
- [ ] Every saved swatch exposes an assignable keyboard command. The command
  catalog observes committed Color Manager changes. Rename updates the shown
  label and dispatch still points to the same swatch and key after restart.
  Paint edits change what that key applies. Reorder preserves the binding;
  deletion retires it. Use a stable swatch ID for assignment and binding
  identity. If a migration intentionally changes an ID, carry its references
  and binding to the replacement ID together. Verify actual Resolve Keyboard
  Customization registration separately from the OpenGate command registry.
- [ ] Workspace and panel hotkeys yield whenever a text editor owns the
  current input, including titles, subtitles, clip and Timeline names, bins,
  markers, and other editors. Cover native shortcuts, OpenGate bindings and
  delayed workflow requests. Typed input and native editor operations continue
  normally; workspace shortcuts resume when the editor is dismissed.
- [ ] Track Color and Media Pool Clip Color menus link to the same manager and
  expose its paints and focused shortcuts. Verify shared updates, fallback,
  persistence and stock handoff for each. Test source/track inheritance and
  Clear at each scope, and verify explicit Timeline overrides survive an
  underlying source or track-color edit.

The additive build propagates saved edits through registered loaded Timeline
views. Project-wide propagation remains open. The managed painter and Original
Resolve Edit viewport have fixture coverage. Fairlight and Color rendering,
native dynamic shortcut registration, and saved custom track and Media Pool
assignments still need implementation or live verification. Media Pool has a
temporary solid preview path. The December 11 DRPs prove a stock Resolve trim
handoff for two ordinary video instances. See the
[handoff evidence](opengate-color-followup-20261211.md).

The macOS assignment fixture recreates the OpenGate shortcut registry after a
swatch rename and verifies the new name appears with the existing key under the
same swatch ID. The workflow fixture verifies that a key delivered to an actual
text editor during a focus transition still reaches the editor, and that a
delayed workspace request issued in that interval stays suppressed. The
shortcut guard update is source-only. Named Resolve editors and Windows remain
live verification gaps. The retained Color page inventory identifies the
mini-timeline and thumbnail strip as separate native surfaces; the Edit
viewport adapter should not be reused there without verifying clip identity
and paint primitives.

## Current evidence and priority

- [x] Jordan demonstrated Red painting a Timeline clip in OpenGate with its
  thumbnails and text intact. See the
  [native fill investigation and installation evidence](opengate-native-clip-fill-20261103.md).
- [ ] Save/reopen must retain the custom color. Jordan reports that Red currently
  disappears after reopening the project.
- [ ] Switching Timeline tabs A → B → A must retain each clip's assignment and
  repaint the correct active timeline. Jordan reports that the current visual
  trial loses paint on tab hopping. Recreated graphics objects must rejoin the
  persistent project/timeline/clip identity; same names, positions or UI addresses
  cannot substitute for it. Cover repeated hops and duplicate timeline names.
- [ ] Original UI and OpenGate must display the same assignment without a mode
  switch, maximization or other repaint workaround.
- [ ] The selected color must receive the correct menu checkmark. Current native
  Blue/Teal checkmarks do not represent the Red assignment.
- [ ] Native keyboard color commands must replace a custom color immediately,
  just as choosing a native color in the context menu should. Jordan reports
  that the keyboard route currently leaves Red behind.
- [ ] An explicitly selected OpenGate clip paint takes precedence over its
  track color, as a native explicit clip color does. Later track-color changes
  must preserve that clip assignment. Clear removes the clip override and lets
  Resolve resolve the current inherited appearance; do not copy the track RGB
  into a new explicit clip color. This is Jordan's November 5 clarification.
- [ ] Finish ordinary clip colors, persistence and commands before track lane
  painting. A successful paint probe is not a finished saved-color feature.

The standalone HTML palette builder is a design tool. Its gradients, texture
controls and organization editor are not evidence of runtime implementation,
native Undo, portable project storage or playback performance. No build or
installation is authorized by this planning update.

November 4 source update: native Qt editor/entry fixtures, scoped preset-menu
rendering, stock-definition protection, native QAction replacement, local texture
controls and immutable paint caches are implemented in the isolated candidate.
See the [implementation/verification ledger](opengate-color-manager-implementation-20261103.md).
The feature is **not installed or ready for full live acceptance**: saved project
assignments, actual native Undo/Redo, native keymap persistence, fallback and mode
parity remain open. Jordan's export takes priority; disposable-project checks
wait until Project Manager is available. No task below is considered complete
solely because its component fixture passes.

## Palette, picker and menu workflow

Clarification, November 4: **native Resolve swatches are immutable**. Their
definitions, names and presence cannot be edited, removed or replaced by the
custom palette editor or import. Custom/OpenGate swatches remain editable.
Assigning a custom swatch to a clip does not redefine a native swatch. Preserve
native thumbnail, waveform and clip-display settings throughout.

- [ ] Preserve the stock Resolve colors for reference and selection, alongside
  an expanded set of included OpenGate colors. Jordan is using the preview to
  choose the shipped presets; proposed names/values are not a final palette.
- [ ] Use one shared color definition and picker for supported Timeline clip,
  Media Pool, track and future marker uses. Filter unsupported paint types by
  surface rather than creating separate palettes or pickers.
- [ ] Provide a central Color Manager dialog/editor, reachable through a pinned
  **Color Manager…** entry at the top of color submenus. Context menus remain
  quick selectors and display a swatch pill, name and accurate selection state.
- [ ] Put clip color choices in the Timeline and Media Pool submenus and command
  catalog. Keep expanded lists scrollable and reachable near screen edges.
- [ ] Support named categories, editable swatch names, drag handles for categories
  and individual swatches, moving colors between categories, and saved ordering.
  Removing a category must preserve/move its colors unless deletion is explicit.
- [ ] Provide Add, Edit, Duplicate and Remove with an easy correction/Undo flow;
  editing must not require deleting and recreating a swatch. Protect native stock
  definitions and allow duplication into an editable color.
- [x] Standalone preview: color/texture edits preview the selected preset only;
  **Update Preset** commits that preset and **Revert** restores its saved
  appearance. Local backup retains pending edits separately from saved presets;
  JSON export retains pending work separately as draftPresets. Existing drafts
  migrate without losing prior edits. Production editor integration remains open.
- [ ] Give colors stable IDs independent of labels or menu positions. Renaming or
  reordering must not change assignments or key mappings. Define whether editing
  a shared swatch updates all references before exposing that operation.
- [ ] Support hue, saturation, lightness, RGB/hex and relevant alpha controls with
  a live clip preview alongside native comparison swatches. Keep text, waveform,
  thumbnail and editing-state visibility intact.
- [ ] Support gradients with 2–5 stops, add/remove and position controls, a clearly
  selected stop, and color/lightness/alpha controls that identify the stop being
  edited. Prefer left-to-right; Jordan dislikes vertical gradients visually
  because the visible clip footer does not communicate them well.
- [ ] Preserve current HTML draft edits, local autosave, import/export and preset
  names/values while extending the builder. Keep the same index.html location;
  do not replace Jordan's live draft with defaults or automatically refresh it.
- [x] Standalone preview: selected/imported records refresh editor fields, and
  selected-stop fields follow the active stop. Checks pass at 736/360 px for
  draft migration, categories, ordering, stop editing, duplication and JSON
  round-trip. The narrow-layout test explicitly edits an interior stop.

## Texture design and display controls

- [x] Standalone preview offers Fine, Medium and Coarse variants of Grain,
  Stipple, Crosshatch and Brushed with texture strength. Each produces a distinct cached
  static tile; Flat removes texture. Glass, Inner Glow and Soft Sheen are removed
  from offered choices; existing draft parameters remain recoverable. User
  acceptance and production implementation of these options remain open.
- [ ] Keep texture separate from base color/gradient. Opacity dims paint and is
  not a substitute for a convincing texture or glass effect.
- [ ] Add a **Textures** on/off setting in Color Manager and an accessible quick
  toggle in the Timeline toolbar, with a visible state and assignable command.
  Both controls must use the same state owner.
- [ ] Turning textures off preserves every preset's texture parameters and every
  assignment, displaying its base solid/gradient. Turning them back on restores
  the appearance. This is a local display preference, not a project color edit,
  and must not dirty the project or add color Undo entries.
- [ ] Keep this distinct from **Preview Resolve-Compatible Colors** (working
  label): that view shows the native fallback colors a non-OpenGate user receives
  without destroying or rewriting the custom definitions. Decide its precise
  surface scope and naming before implementation.
- [ ] Keep the toolbar compact and the toggle reachable at narrow widths and
  different scales; preserve toolbar overflow, focus and existing commands.

## Commands, events and Undo/Redo

- [ ] Every included or user-created swatch becomes an assignable command as the
  palette expands. Refresh command labels after renaming while preserving IDs;
  deleting a color must not silently retarget its shortcut to a different color.
- [ ] Route context menus, mapped commands, picker commits, Clear and native
  color actions through the same assignment operation. Cover native→custom,
  custom→native and custom→custom transitions, including OpenGate-to-OpenGate.
- [ ] Respect focused Timeline/Media Pool/track context and text entry. Typing in
  a bin name or another editor must not trigger unrelated panel commands.
- [ ] One committed color operation must participate in the actual editing Undo
  history. Undo/Redo restores exact paint, assignment provenance, native fallback,
  checkmark and repaint together; it must not consume or break adjacent edits.
- [ ] Picker previews are reversible; Cancel restores the prior state and one
  accepted edit produces one operation rather than one per slider movement.
- [ ] Verify mixed sequences of native edits, color commands, moving/trimming,
  Undo and Redo. A private color-only Undo stack or a delivered key event alone
  does not meet this requirement.
- [ ] Use existing event/damage mechanisms for immediate repaint after insert,
  source drag, place-on-top, edit, command and Undo/Redo. Retain correct mouse
  positions, trim/roll cursors and native editing behavior below and above 100%.
- [ ] Guard native playhead rendering from custom clip paint and stale capture
  pixels. Jordan's November 3, 10:37:39 screenshot shows a red ruler head with a
  dark/doubled-looking line through the Timeline; the cause is not established.
  Preserve the native head/line color, geometry, stacking and temporal alignment;
  erase old positions without trails or duplicate lines during playback, scrub,
  seek, zoom, scroll, scaling and repaint. Check clips, gaps, transitions and lane
  boundaries with custom paint enabled/disabled and against native UI. Do not
  recolor the scene globally or conceal a stale frame by painting another line.
- [ ] Changing native thumbnail display modes must repaint the whole assigned
  clip background, including empty thumbnail wells, without exposing an old
  native fill or recoloring the thumbnail pixels. Jordan's November 5 9:14
  screenshots show a gold well while the custom footer remains teal/mint.
  Determine the missed native primitive/cache path before broadening matching.

## Saved project state and non-OpenGate interchange

- [ ] Persist exact swatch definitions, stable IDs, names, gradient stops,
  texture parameters and assignments with the project, not only local browser
  state, user preferences or an unshared sidecar.
- [ ] Investigate a namespaced, versioned metadata record that survives DRP
  export/import and a stock Resolve round trip. Hidden marker fields and Media
  Pool third-party metadata are candidates, not proof of reliable per-Timeline
  clip identity or storage. Do not invent a hidden track as a storage requirement.
- [ ] Store the nearest valid native Resolve swatch on the actual native object
  when assigning a custom color, so a non-OpenGate recipient gets a usable color
  immediately. Keep the exact OpenGate definition independently recoverable.
  Follow the [compatibility contract](macos-custom-color-compatibility.md),
  including verified stock values and perceptual nearest-color mapping.
- [ ] Decide and document how gradients/textures map to a single native fallback;
  their fallback rule has not yet been agreed.
- [ ] Track assignment provenance: explicit Timeline instance color, inherited
  Media Pool/source color, track contribution and native fallback materialization
  must not be confused with one another.
- [ ] **Clear Color** removes an assignment at its own scope and restores the
  appropriate inheritance; it must not freeze a copy of the inherited RGB or
  erase unrelated source/instance overrides. Verify Resolve's actual inheritance
  precedence and Clear behavior in disposable projects before finalizing it.
- [ ] Verify OpenGate A→stock Resolve→save/export→OpenGate B preserves exact
  custom definitions and assignments. Define conflict behavior if a stock user
  changes the fallback rather than silently restoring a stale custom override.
- [ ] Receiving OpenGate users must see the project swatches with their names and
  menu entries without overwriting unrelated personal palettes or keymaps.
  Define project-versus-personal palette ownership and update scope explicitly.
- [ ] Verify stable identity through project reopen, Save As, project/timeline
  duplication, clip copy/paste, trim, relink and Undo/Redo. Do not use only file
  names, visible row order or screen coordinates as identity.
- [ ] Test project sharing, schema migration and supported Resolve version
  upgrades; preserve metadata safely when a capability is unavailable. No blanket
  future-version compatibility claim follows from the current paint proof.

The Resolve 21.1 reference manual describes Timeline-instance clip colors and
explicit clip colors overriding track colors (printed pp. 1026–1028); it does not
establish every proposed inheritance/metadata rule above. See the
[official manual](https://documents.blackmagicdesign.com/UserManuals/DaVinci_Resolve_21_Reference_Manual.pdf)
and [metadata investigation](macos-clip-color-metadata.md).

## Track colors and lane backgrounds

December 12 macOS persistence probe used a disposable timeline in Resolve
Studio 21.1.1. An explicit stock `Color` field in the audio
`Sm2TiTrack.FieldsBlob` survived native DRP import, save, close/reopen and
export. Resolve discarded an extra named QByteArray in the same map and
remapped the track database ID. The timeline's Media Pool item retained a
namespaced value written by `SetThirdPartyMetadata` across save, close/reopen
and a second DRP import. This establishes a portable timeline-level carrier.
Track identity reconciliation through reorder and import, the native track
write transaction, and live Fairlight rendering remain open.

On December 13, stock Resolve preserved a seeded audio track's
`UniqueTrackId` in `Sm2TiTrack.FieldsBlob` through import, save/reopen, export
and reimport while remapping the track database ID. Renaming the audio track
preserved the value. Native Duplicate Timeline copied the value onto the
corresponding track in the new timeline. Any lookup therefore must use the
timeline identity as well as the track identity. A standalone XML tag for the
same property was dropped. The macOS Edit diagnostic can read the native Qt
property on an exact-image-verified track. The live diagnostic matched the
seeded audio ID on A1 after another timeline duplication. The video track
returned its database ID with an empty portable field. Track reordering
and native ID initialization remain to be verified.

On the disposable Edit and Fairlight Paint Test timeline, the SDK read the
same saved lane assignment keyed to the live A1 identity after Edit →
Fairlight → Edit. It also returned the same audio clip, duration and stock
fallback color on both pages. The live diagnostic observed custom clip
paint in Original Edit after the return. The Fairlight renderer and the
project-backed write path from Lane Color controls remain open.

The full lane assignment schema survived a disposable native save, close,
reopen and DRP import. Native Duplicate Timeline dropped the timeline
metadata. The explicit duplicate copy function then restored the exact
gradient, texture and opacity using a supplied track remap. Reopening both
timelines preserved a subsequent opacity edit only on the duplicate. The test
supplied synthetic track keys. Production still needs native track identity,
native duplicate action integration and cross-page rendering.

- [ ] Resolve Track Color keeps its existing inheritance behavior. An explicit
  clip color takes precedence over track color.
- [ ] Add **Lane Color** below **Change Track Color** in the track context menu.
  Pin **Color Manager…** first in its submenu and **None** immediately below it.
  Show the swatch pill, opacity, texture pill and texture scale in the expanded
  track header when there is room. Keep them synchronized with the menu.
  Start new lane colors at 15% opacity. **None** restores the default lane
  background. Preview slider changes as the pointer moves and save on release.
  A swatch or texture choice saves immediately. One gesture is one native
  Undo/Redo step even across multiple selected video, audio or subtitle tracks.
- [ ] Follow standard track-header selection. Click selects one, Command-click
  on macOS (Ctrl-click on Windows) toggles an individual track, Shift-click
  selects the contiguous range, and Command-Shift-click adds that range.
  Clearing selection leaves no batch target. Preserve native clip selection.
- [ ] Save each lane's background and opacity with the timeline. Restore both on
  timeline close/reopen, project close/reopen and Resolve restart. Show the same
  background on Edit, Fairlight and Cut in both OpenGate layouts and Original
  Resolve UI. Verify which Cut timeline rows expose
  individual tracks before choosing their presentation.
- [ ] Export a disposable DRP from OpenGate and open it in a stock Resolve
  installation without OpenGate. Confirm that the timeline opens with its
  ordinary lane backgrounds, then trim a clip, save and export from stock
  Resolve. Import that new DRP into OpenGate with a fresh palette. Verify that
  the exact saved swatch, lane texture override and opacity return to the
  intended tracks, including when Resolve remaps IDs. Repeat with an OpenGate
  recipient and after a track rename and reorder. If track matching is
  ambiguous, retain the saved assignment without painting a different track.
  Include an unpainted control track, verify the user's trim survives, and
  verify that lane paint changes introduce no clip edits.
- [ ] Duplicate a timeline with Resolve's native Duplicate Timeline action.
  Copy each assigned lane's swatch, texture and opacity to its corresponding
  track in the duplicate, even if the duplicate has new track IDs. Preserve
  untouched gray lanes. Change a background in the duplicate, reopen both
  timelines and confirm that the source keeps its prior appearance.
- [ ] Draw solid, gradient or textured paint over the native lane gray, behind
  clips and waveforms and across empty lane space.
  Preserve grid and track boundaries, clip readability, explicit clip paint and
  Resolve Track Color. Verify the tint stays below playheads, selection outlines,
  drag handles and tooltips. It must not intercept pointer events.

The Lane Color menu owns the swatch and texture pills and the opacity and
texture scale sliders. A slider drag previews each position and commits the
batch once on release. The assignment codec preserves the swatch and its
lane-specific overrides. Existing assignments default to 100% texture scale.
The native Undo adapter and expanded header controls remain open.
The menu fixture exercises placement, standard multiselect and one metadata
write per batch, including a fresh reader and clearing selected lanes. The
background compositor shares swatch rendering with the menu pills and blends
opacity after combining the color and texture. Its fixture checks partial
repaint, the 0% background and pixel preservation for clips and grid lines.
The managed Edit viewport and Original Resolve UI overlay read the same
scene-scoped lane presentation from the native timeline view. The fixture
reparents that view into OpenGate and back, observes an immediate clear and
reapply in OpenGate, preserves foreground pixels in both layouts and drops
paint when the view changes scenes. The assembled Edit fixture routes the
original track-header context event through the clip-color menu coordinator,
previews and saves paint for the clicked lane, and rejects writes from a menu
left open after the timeline changes. A separate batch exercise verifies one
metadata replacement per drag. The public scripting API exposes track names,
types and indices but no track
IDs. Two consecutive native DRT exports of the same unchanged timeline
produced different IDs for each track. The Resolve 21.1.1 arm64 Qt metadata
declares a `QString UniqueTrackId` property on `Sm2TiTrack`, and the Edit
track layer reports a `Sm2TiTrackHandle` in its context-menu signal. These
are separate static observations. A read-only scan of the disposable
exports and a project database copy found no populated `UniqueTrackId`
field on the scanned tracks. Production still needs a reliable track
identifier and a way to reconcile it after a handoff.

A new Resolve process reopened the previously imported disposable DRP.
The same timeline returned the saved 45% lane assignment on Edit,
Fairlight and Cut. This was an SDK metadata read using the synthetic key.
The live widget inventory shows a native paint-on-screen adapter for
Fairlight's track controls and a native graphics viewport inside
`UiFCTimelineWidget` on Cut. Neither observation verifies a background
primitive or its position relative to clips on those pages.

Fairlight needs the Lane Color controls as well as the same saved lane and
clip paint used in OpenGate Edit and Original Edit. The shared lane commands
now accept a page's paint callback. The Edit adapter maps track assignments
to graphics scene fills, while both Edit layouts continue to consume the
same presentation. The macOS menu fixture exercises a batch command
without a graphics view and verifies Edit replay separately.

Static inspection of Resolve 21.1.1 arm64 locates Fairlight's track and clip
color menu descriptors and the grouped-track and playlist-clip drawing
routines in `libFairlightPage.dylib`. A live Fairlight adapter still needs to
tie native track and clip identities to the current project and timeline
and prove both paint layers preserve native foregrounds. The disposable
Edit lane writer uses process memory. The successful project export and
import fixture does not yet establish persistence for changes made through
the lane controls.

The live Edit inventory showed separate pairs of native track header and
body views by track type, including two video sections with different
origins. The Edit geometry adapter uses those paired frames to resolve a
visible lane strip for each header and rejects overlapping candidate
sections. A viewport fixture verifies that header scaling preserves the
pairing. The strip identifies geometry and still needs an observed native
background fill before it can supply an underlay. A diagnostic launch with
`OPENGATE_LANE_BACKGROUND_PROBE=1` records opaque rectangle commands covering
each exposed strip from the existing Edit capture. It samples at most 32 rows
per scene and reports up to eight candidate fills per row. The trace never
publishes a candidate as Lane Color paint.

The probe ran from a separate OpenFX directory on Resolve 21.1.1 with the
installed OpenGate bundle excluded from that process. On the disposable
project it observed a `#212126` rectangle spanning the timeline surface and a
`#28282e` rectangle beginning at the body edge for both the Video and Audio
sections. The latter covers the section rather than a single row. The
compositor fixture verifies that one matching fill can receive separate
tints for nonoverlapping rows while preserving the foreground, and suppresses
ambiguous overlapping strips. There is no live mapping from persistent track
keys to these strips yet.

The disposable Edit visual trial connected the live Qt header context to its
row and the background fill observed for that row. After the timeline
finished changing layout, the diagnostic logged successful native menu
resolutions with two visible rows, the Lane Color submenu opening, and
multiple changes from its controls. The trial kept its assignments in
process memory and did not call the project metadata writer. A subsequent
layout change also exposed a stale fill sample. The diagnostic now refreshes
samples when the strip or exposed area changes. The refreshed trial build
compiled, while the running trial still uses the earlier capture behavior.
The running scratch session also showed Resolve replacing both native header
objects while keeping the same graphics scene. The session-only header
pointers cannot carry lane assignments through that rebuild. The updated
trial routes the context through the existing Color Manager palette owner
and retains a selected track group on right-click. Native clip readback
confirmed the synthetic Video 1 clip still spans frames 0–96.

The exact-image macOS inspector reads the local database track ID through
the document track referenced by each native Edit header. An isolated run
returned separate IDs for Video 1 and Audio 1. Adding Audio 2 returned a third
ID and retained the two existing IDs and the Video 1 trim. This establishes
same-project identity through track insertion. The inspector has not yet
validated the relation across a header rebuild, a DRP remap or another page.

The revised control uses direct native swatch actions and gives a multi-track
menu a selection count. Its clickable pill opens the same choices. The
managed Edit viewport calculates an inline area below Resolve's track
controls when the selected header has room. Rendering evidence refresh is
independent of the diagnostic log limit, so resizing one row can refresh the
other rows' paint geometry without reassigning their colors.

A same-Mac stock round trip passed for the timeline metadata carrier. The test
imported a disposable DRP into a Resolve 21.1.1 process whose sandbox blocked
only the OpenGate plugin bundle. Using the native Edit menu, Resize → End to
Playhead moved the synthetic clip's end from frame 190 to 96. After saving and
exporting in that process, an import under the installed OpenGate build retained
frame 96 and the exact metadata SHA-256
`c7ad0f9ef9df43524a724dfe0c7aff75e2e92401a45c46411c45682ed43d1a95`.
The payload held two gradient stops with different opacity, crosshatch texture,
and 45% lane opacity. This verifies transport through a stock edit and export.
The fixture used a synthetic track key. Automatic reassociation, visual
restoration, and a second-computer acceptance run remain open.

## Future marker levels

- [ ] Let video and audio tracks own optional thin marker rows. For example,
  a row attached to V1 sits immediately above V1 between V1 and V2. Support
  adding and removing levels independently of the parent track's height. Use
  independent lane color and opacity for each marker row.

## Module boundaries, performance and acceptance

- [ ] Keep palette definitions/ordering, assignment and inheritance, project
  persistence, command/history integration, paint generation/cache and editor UI
  as focused responsibilities with explicit interfaces. Reuse existing owners
  and remove replaced paths; coordinators only wire these components.
- [ ] Keep portable behavior in shared core and native storage/history/input in
  platform adapters. Check all existing callers, including Media Pool, and report
  macOS/Windows verification gaps rather than assuming parity.
- [ ] Cache static texture tiles and gradient resources after definition changes;
  reuse them during drawing. No animated grain, per-frame noise generation,
  repeated full-image recoloring, new polling loop or full-Timeline color pass.
  Texture-off must bypass texture work early. Persist on commits, never in paint.
- [ ] Compare against a matched baseline for playback, scrolling, dragging,
  trimming and command/Undo latency at scales below/above 100% through 300%, with
  varied frame rates, track density and clip/media types. HTML responsiveness is
  not proof of native Timeline performance or zero cost.
- [ ] Require assembled live acceptance: assign via menu and shortcut; see paint
  and checkmark; replace with native/custom colors; Undo/Redo around real edits;
  save/reopen; switch UI arrangements; round-trip a DRP; restore exact colors in
  another OpenGate installation; toggle textures without losing settings.
- [ ] Before proposing installation, review the actual diff for state ownership,
  duplicate logic and module growth, reread the numbered native-entry contract,
  and separate fixture, compilation, installation and live acceptance evidence.
  Preserve isolated feature branches and the best known installation.
