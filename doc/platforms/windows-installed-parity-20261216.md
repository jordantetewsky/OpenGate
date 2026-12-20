# Windows parity for OpenGate 62f07a6

The comparison point is the Apple Silicon Resolve Studio 21.1.1 installation
at `62f07a6`. The Windows work stays on `feature/windows-installed-parity`.
The first changes are confined to Windows startup, CMake, and fixture execution.
Installer branding is maintained independently.

| Workflow in the Mac installation | Windows source status |
| --- | --- |
| Resolve Layout on first open, saved and unsaved workspaces, panel title drag, floating groups, temporary maximize, pinned bands and Original Resolve UI | Windows starts the shared `PanelControls` through `ManagedWorkspaceService`. Existing Windows fixtures exercise the shared path. Live behavior at the current revision remains unverified. |
| Independent native dock regions, viewer gap filling, empty panel space reclamation and restoration | The implementation is in shared core. The Windows runner now explicitly invokes the dock parity variant that checks independent regions, restoration, and an actual fixture-process restart. |
| Clips & Tracks Color Manager, shipped swatches, previews, texture controls, import and export | The palette editor and profile store already live in shared core. The Windows branch enables palette authoring through existing `PanelControls` and runs the shared Color Manager fixture. |
| Persistent custom clip paint with native Undo, stock fallback colors and the repaint fix | Windows Edit reads per-instance project paint from the same clip record as Mac and compares the native stock fallback before restoring it through the shared painter. Windows clip assignment with native Undo and Fairlight clip painting remain open. |
| Edit track tint controls and vertical selection, including horizontal pointer drift | Windows wires the shared selector and sweep to the Edit timeline, including the scaled presentation. The Edit context menu, document assignments, native history action and lane painting are wired for Windows Studio 21.1.1 x64. Index synchronization and live Resolve verification are outstanding. |
| Fairlight track and bus lane, header and Mixer tints, with consistent Edit/Fairlight repaint | The Fairlight menu uses the same timeline record as Edit. The Windows adapters draw lane backgrounds, headers and Mixer strips through the matching native paint passes, with distinct channel keys for audio tracks and buses. Live painting, page switching and native Undo are unverified. |
| DRP round trip, project-scoped swatches, and tint survival when another track is deleted | The Edit adapter reads and writes the same timeline record and calls the shared UUID and track-binding reconciliation. A native Windows export and reimport are still unverified. |
| Timeline tab scrolling without changing the selected timeline | The continuous Qt viewport is shared. The startup discovery of native timeline tab bars and fallback arrow handling currently runs through the Mac service. Windows now starts the same Qt-only adapter. Actual native tab discovery still needs a Windows Resolve check. |
| Native workflow shortcuts, Source/Media Pool navigation and panel visibility | The Windows workflow bridge and shared command layer are already present. Verify Focus, Find in Media Pool, Match Frame, and grouped/detached targets through their real Windows entry points. Windows has no native command-identity snapshot provider for the contextual customization preview. |
| Keyboard & Speed Editor customization | The installed color build has the customization preview disabled. The Windows embedded native keyboard-editor factory is a stub, and the installed Mac's HID adapter is platform-specific. These belong to the later customization release. Ordinary Resolve keyboard shortcuts remain a workspace regression check. |
| Diagnostics and support export | The Windows runtime has its own startup and support export routes. Mac also starts the responsiveness sampler and several opt-in probes. These assist verification and are not requirements for matching the user-facing color workflow. |

The public Resolve scripting API exposes third-party metadata on the timeline's
Media Pool item. A read-only call on the installed Mac build retrieved the existing lane record
for the open timeline through that API. It does not by itself establish track and bus paint routing, stable
track identity, per-instance clip metadata, or native Undo behavior.

Static inspection of the Windows Studio 21.1.1 x64 executable confirmed the
Edit layer's weak reference to `Sm2TiTrack`, the database UUID field, and the
`UniqueTrackId` Qt property. The Windows UUID reader checks the PE build and
the two native class identities before reading. The timeline reader follows
the track to its sequence and Media Pool item and confirms the reverse link.
The Edit selector uses that owner to clear selection if Resolve reuses the
same view for a different timeline. The separate Windows record reader uses
the existing third-party map, and the writer uses the action that Resolve
itself submits to its Undo stack for third-party metadata changes. The Edit
adapter supplies the location of native background fills to the shared painter.
Live identity, painting, Undo/Redo, and round-trip behavior require verification.

## Native color adapter coverage

- **Clip:** Resolve selection and graphics-to-document identity in Edit and Fairlight,
  the existing per-instance `com.cinewaltz.opengate.clip-paint.v1` record,
  native stock fallback and Undo/Redo, drawing and cache invalidation.
- **Track:** Edit row and Index identity, vertical range selection and context
  menu routing, the existing timeline-level `com.cinewaltz.opengate.lane-color.v1`
  record, native Undo/Redo, and immediate Edit/Fairlight refresh.
- **Fairlight:** Clip paint, track and bus lane paint, headers and Mixer tint
  are distinct surfaces. Confirm one assignment follows the same underlying
  track or bus across the surfaces that represent it.
- **Compatibility:** Use the live project schema and resolution rules from the
  installed build. Verify stock Resolve round trips, reordered and deleted
  tracks, unrecognized versions, and ordinary page or timeline changes.

## Acceptance before release

1. On Windows, run the native build and the existing shared fixtures. Verify the
   Color Manager from ordinary Resolve startup, then apply, undo, redo and reopen
   the same clip, track and bus colors as on Mac.
2. Compare Edit and Fairlight immediately, exercise vertical selection while
   crossing native controls, and verify the V1 clip repaint case. Keep ordinary
   Native/OpenGate docking, independent bands and workspace restore in the pass.
3. Use a project with distinctly tinted tracks and buses. Round-trip it through
   stock Resolve, then delete or reorder one track. Keep surviving assignments
   on their tracks and surface ambiguous assignments through explicit recovery.
4. Confirm the Mac source and existing build configuration match the accepted
   checkpoint. If a Mac smoke install is needed, use a rollback copy and verify
   ordinary startup and the same live workflow before merging.

A Windows CI fixture result cannot substitute for a Windows Resolve session.
The Mac installation is the current reference until parity is verified. The Windows Edit selection fixture sends a sideways-drifting drag in both directions, then verifies that the controls reattach to the scaled timeline presentation. It passed against Qt 5.15.2 on macOS; that establishes adapter behavior against the fixture only.

## Windows render and fixture evidence

- `69f0e58` matches the normal Fairlight background and selection fill, caches
  the shared lane material, and marks the native background framebuffer dirty
  when an assignment or its geometry changes.
- `1c9bcd3` projects the assignments into track headers and Mixer strips. A single
  painter dispatch serves those two surfaces. Existing Resolve paints still run
  and draw the controls and foreground. Both commits compiled on Windows.
- Windows CI runs [49970767843](https://github.com/jordantetewsky/OpenGate/actions/runs/49970767843)
  and [49971211313](https://github.com/jordantetewsky/OpenGate/actions/runs/49971211313)
  each reported 15 fixture failures after compilation. This includes workspace
  assertions as well as the narrow Color Manager, lane menu and tab scrolling.
  The latter three run with native Qt Windows in
  [50047186306](https://github.com/jordantetewsky/OpenGate/actions/runs/50047186306).
  The local Qt 5.15.2 Color Manager and tab fixtures passed with the Windows
  widget style. Those runs used the Mac window system.
