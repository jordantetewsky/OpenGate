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
| Persistent custom clip paint with native Undo, stock fallback colors and the repaint fix | Paint and cache policy are shared. `platformClipColorAssignmentBackend()` supplies a verified Apple Silicon implementation and returns no native backend on Windows. The Windows port needs per-instance identity, project metadata, a native Undo transaction and a live Edit and Fairlight draw route. |
| Edit track tint controls and vertical selection, including horizontal pointer drift | Selection, menu, paint replay and geometry are shared. The installed Mac adapter owns native track identity, hit routing and per-page refresh. Windows has no production caller for that adapter boundary. |
| Fairlight track and bus lane, header and Mixer tints, with consistent Edit/Fairlight repaint | The installed Mac build uses dedicated Fairlight native adapters. Windows needs verified track/bus identity and rendering on its Resolve build. Paint changes must preserve native controls, selection and input. |
| DRP round trip, project-scoped swatches, and tint survival when another track is deleted | The schema, reconciliation and manual recovery are shared. Windows must read and write the same timeline record and prove original UUIDs or safe rebinding. Shared fixtures exercise the rules only. |
| Timeline tab scrolling without changing the selected timeline | The continuous Qt viewport is shared. The startup discovery of native timeline tab bars and fallback arrow handling currently runs through the Mac service. Windows now starts the same Qt-only adapter. Actual native tab discovery still needs a Windows Resolve check. |
| Speed Editor personalization | The installed color build has the customization preview disabled. New Speed Editor controls belong to the later release. |

The public Resolve scripting API exposes third-party metadata on the timeline's
Media Pool item. A read-only call on the installed Mac build retrieved the existing lane record
for the open timeline through that API. It does not by itself establish track and bus paint routing, stable
track identity, per-instance clip metadata, or native Undo behavior.

## Acceptance before merge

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
The Mac installation is the current reference until parity is verified.
