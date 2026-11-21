# Unbound settings

Location: `%LOCALAPPDATA%\Unbound\Unbound.json`.

The file is readable JSON (format version 5). If you want to edit it directly
then do it while Resolve is closed, so Unbound's in-memory settings and
autosave do not overwrite your changes. Settings apply across Resolve projects
for the current Windows user.

The top-level `pages` object uses Resolve widget names: `WStackPage_Conform`, `WStackPage_Color`,
`WStackPage_Audio`, `WStackPage_Browse`, `WStackPage_Cut`,
`WStackPage_Fusion`, and `WStackPage_Deliver` as page names. Entries appear as they are used.
Each page can contain `mainWindow` and `panes`.

For example, `pages.WStackPage_Conform.panes.frameEditPageMediaPool` contains:

```json
{
    "floating": true,
    "toolbarButtonChecked": false,
    "window": {
        "clientRect": { "x": 20, "y": 51, "width": 434, "height": 600 },
        "normalClientRect": { "x": 20, "y": 51, "width": 434, "height": 600 },
        "frameRect": { "x": 19, "y": 20, "width": 436, "height": 632 },
        "maximized": false,
        "fullScreen": false,
        "screenIndex": 0,
        "screenWidth": 3440
    }
}
```

- `floating`: restore this pane as a floating window when its page is active.
- `toolbarButtonChecked`: desired state of its native Resolve toolbar button.
  False allows the native main-window area to collapse while the pane floats.
  Manual undocking turns this toggle off automatically; docking turns it on.
  Startup restoration honors the saved choice after initializing native content.
- `clientRect`: position and size of the window's content, excluding its resize
  borders. Floating panes have no Windows title bar. This is the rectangle used
  to restore a normal floating window; existing saved client sizes remain valid.
- `normalClientRect`: the unmaximized rectangle used for maximized/fullscreen
  restoration. When editing an ordinary window, update it alongside `clientRect`.
- `frameRect`: recorded outer Qt frame; retained for Qt's geometry record.
- `maximized` / `fullScreen`: window state. Minimized state is not persisted.
- `screenIndex` / `screenWidth`: Qt monitor-selection and scaling information.
  Coordinates above are Qt logical desktop coordinates; widths/heights must be
  positive integers. Negative x/y values are valid on multi-monitor desktops.

Supported Edit pane keys are `frameEditPageMediaPool`, `frameEditPageSoundLibrary`,
`frameEditPageKeyframeEditor`, `frameEditPageEffectsLibrary`, `frameEditPageEditIndex`,
`frameEditPageInspector`, `frameEditPageMetadata`, and `frameEditAudioMeter`.
Color pane keys are `m_pFrameNodeGraph`, `m_pWidgetGallery`, `m_pWidgetLutBrowser`,
and `m_pWidgetMediaPool`. Color's shared sidebar selectors are exclusive;
save at most one of Gallery/LUTs/Media Pool as checked. All can be unchecked.

Fairlight pane keys under `pages.WStackPage_Audio.panes` are
`frameAudioPanelMediaPoolContainer`, `frameAudioPanelEffectsLibraryContainer`,
`frameAudioPanelIndexContainer`, `frameAudioPanelGroupsContainer`,
`frameAudioPanelSoundLibraryContainer`, `frameAudioPanelAdrContainer`,
`frameTimelineMixerContainer`, `frameMetadataContainer`, and `frameInspectorContainer`.
Meters is excluded. Fairlight uses the same geometry, docking and native toggle
fields as Edit and Color, with restoration deferred until the page is active.
Floating Media Pool audition uses an automatic activation correction with no
additional setting or diagnostic switch. Saved toggle preferences and space
reclamation behave normally; docking removes the correction.

`mainWindow` contains:

- `normalRect`: native Windows position and size, with `x`, `y`, `width`, `height`.
- `coordinateSpace`: `windows-workspace`; these are Windows placement coordinates,
  which account for the work area and are distinct from Qt client coordinates.
- `maximized`: whether to restore the main window maximized on this page.
- `monitors`: readable objects with `name`, `workArea` (x/y/width/height), and
  `scaleFactor`. This captures the display arrangement used for the placement.
- `qtFallback`: the same readable Qt geometry fields as a pane's `window`, used
  when the monitor arrangement changes. In an unchanged display setup,
  `normalRect` is authoritative. Update the fallback too if changing both cases.

No field contains Base64 data. Qt's binary restoration record is reconstructed
in memory. This preserves the existing restoration behavior while allowing
direct edits. Content minimum sizes and off-screen recovery still apply.

The floating Edit Inspector excludes its native middle-eliding title label's
horizontal size hint from the window minimum. Other content minimums remain in
effect. Docking restores the label's original sizing policy; no setting or
filename modification is involved.

Pane discovery and deferred restoration run on widget/page lifecycle events;
there is no recurring discovery timer or settings change needed to enable this.
Normal releases have no diagnostic switches. The separate diagnostic build is
documented in tests/platforms/windows/diagnostic/README.md and uses the same settings format.

## Experimental macOS workspace settings

The macOS helper stores the current workspace in
`~/Library/Application Support/Unbound/Workspace.json` and named presets in
`Arrangements.json` beside it. `UNBOUND_WORKSPACE_FILE` and
`UNBOUND_ARRANGEMENTS_FILE` override those locations for tests. Preset IDs remain
stable when renamed or reordered; their array order is the displayed order in
both Unbound's controls and the candidate's separate Workspace UI menu. Presets
carry a Resolve page ID; older untagged presets default to Edit without being
rewritten on load. Names and reordering are scoped to their page. Updating from
another page is rejected. Writes are atomic. Native Edit UI is a permanent
command, not a deletable preset. The installed baseline still uses Workspace >
Custom Workspace Presets until the candidate is validated and installed.


## Experimental Speed Editor profiles

The opt-in keyboard/Speed Editor preview uses `SpeedEditorProfiles.json` in the
existing settings profile directory. `OPENGATE_SPEED_EDITOR_PROFILES_FILE`
overrides this path for fixtures. Versions 1–4 store custom `profiles`, an `active`
ID and separate `drafts`. The immutable Native Speed Editor profile is synthesized
first and is never written as a custom record. This store does not change native
keyboard presets or the selected workspace.

The device tab provides new/duplicate/rename/delete, Save, Import and Export Saved
Preset. Pending edits survive switching profiles, hide and restart without
replacing saved mappings. Imports create a new local ID and reject duplicate
names. Files use atomic replacement and retain `.previous`; explicit recovery
preserves the displaced file as `.rejected-<UUID>`. Invalid files or unsupported
versions block writes until recovered. The size limit is 4 MB with 128 custom
profiles. Unavailable command IDs are preserved without being executed.

In the source candidate, click a gesture’s command field (or choose Custom in
its right-hand selector), then click the desired native command in the browser.
The field fills immediately and its selector reads Custom. Escape cancels picking;
Native restores that gesture and Disabled explicitly suppresses it. There is no
separate Assign button. Modifier-layer fields additionally offer Inherit.
The command browser's Assignment column and Assigned/Unassigned filters describe
the current device profile. Only stable identities copied by the guarded native
adapter are assignable; unsupported builds and invalid/rebuilding models fail
closed. Unavailable imported identities remain preserved. Save commits the draft;
switching to Native and back preserves the custom mappings.

This is not a released hardware remapper. The command-selection flow still needs
live Resolve acceptance. Physical alternate-key testing remains gated on verified
exclusive native/custom event ownership and complete gesture lifecycles.

The Speed Editor diagram divider is a view preference: its proportions live in
the existing workspace panel record's `content_splitters` object, keyed by the
divider's stable object name. They are independent of keyboard/device profiles.
Dragging enlarges the device and its labels; the command/details region remains
reachable through scrolling. Keycaps preview assigned commands and full gesture
tooltips. Red mode indicators describe configuration, not live hardware LEDs.

Button actions show all five gesture rows; wheel modes show both directions.
Use as modifier adds named held-key layers to the other controls. An absent layer
assignment inherits its normal row; explicit Native and Disabled are distinct.
Disabling a modifier keeps its dependent layers saved but inactive after a warning;
re-enabling restores them. The modifier's previous own behavior is retained.

Version 2 is written only when extended assignments require it (modifier layers,
explicit Disabled or Native records). The first upgrade retains the exact prior
file as `.version-1-<UUID>` in addition to `.previous`. Version-1 exports remain
available for profiles that need no extended fields. An older build cannot read
version 2: restore the pre-upgrade checkpoint when rolling back to that build.
Version 3 adds native context assignments and explicit Unassigned rows. Version 4
adds `repeat_per_second` on custom Hold assignments, an integer from 1 to 60.
The Hold row offers Repeat while held and its rate. Replacing its command retains
that rate; Native, Disabled and removal clear it. The first version upgrade preserves
the exact prior file. Older builds reject newer schemas; use the saved checkpoint
for rollback rather than editing a version number.

The experimental ARM64 runtime now owns fully custom controls through native raw
input and gesture adapters. Hold repetition begins at native hold recognition,
does not catch up after GUI stalls, and stops on release, wheel use, modifier/context
change, profile switch or disconnect. Original Native and custom gestures mixed on
one control are not yet supported. Saving configuration alone is not hardware acceptance.

The Context selector can follow the active native panel or select a manual preview.
It retains workspace context while customization has focus. Two independent Panels
entries, Speed Editor Shortcuts and Speed Editor Input, show committed mappings and
physical input. They share the existing panel placement/persistence owner, are created
on first opening, stay available across page changes, and stop observation/render
timers while hidden or minimized.

Assignment rows have separated fields and no redundant Normally heading. Modifier
selection hides its empty assignment table while retaining layout size. Keycap top
faces preview single press; sloped front edges preview double press. Disabled is
shown on its corresponding face. Labels wrap to two lines and elide remaining
text; tooltips retain physical identity and complete gesture assignments. Filled
red indicators describe configured modes, not measured hardware state.
