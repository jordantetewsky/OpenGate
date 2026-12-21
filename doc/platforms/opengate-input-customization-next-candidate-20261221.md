# Keyboard & Panels next candidate — December 21, 2026

The installed macOS candidate is `784aa99` (package `784aa99-pkg307ecfc`). Jordan confirmed tactile flick behavior and timeline pinch zoom work in the live candidate. The recordings at 5:27, 5:33, 5:35, 5:37 and 5:41 AM show remaining assignment, gesture and monitor problems. Keep the installed candidate available as a rollback. Development remains on `fix/input-customization-assignment-flow`.

## Main integration order

- [x] Shared entry naming and literal ampersands in the toolbar, overflow and Panels inventory. Preserve existing panel ID, native menu, layout, shortcut, visibility and persistence routes. Shared Qt implementation, macOS native-entry fixture passed with the customization flag enabled (`native entry flow failures=0`). Windows build and live entry are pending. The Windows adapter remains unavailable.
- [ ] Windows native keyboard editor hosting and corresponding native command identity, panel entry and lifecycle adapter. The current Windows adapter returns unavailable. Keep experimental entry activation gated until native end-to-end acceptance on Windows.
- [ ] Verify Speed Editor command assignment, native held operations and command categories on both platforms before enabling the shared editor as a supported feature.
- [ ] Implement Windows touch/gesture source and native jog, trim and pinch delivery through platform adapters. Reuse portable motion recognition, preference and routing code. Validate hardware and OS gesture interaction separately. macOS flick/pinch live success is macOS evidence.
- [ ] Merge accepted isolated slices after platform build/fixture review. Enable user-visible input features when their actual platform entry and execution work. Preserve the feature branch and best known live installation.

## Candidate acceptance tasks

The current feature worktree passed the isolated visible assignment fixture for Split, Drag and Roll searches, trackpad Save/Cancel, Double Tap and independent presets. The portable physics fixtures passed straight and circular samples with custom axis locking. These results do not satisfy the live sequence below.

- [ ] Native keyboard click, search, select and keystroke assignment remain functional with stable view and correct filters; verify modifiers toggle and combine. Double Tap uses the same familiar assignment workflow with its own profile-scoped mappings, Save/Cancel, reset and neutral gray rows with blue highlight around the applicable layer. Different named presets retain separate mappings.
- [ ] Keyboard layout remains centered with fixed header and surrounding gray space during resize; consistent full red tab selection outline. Restore blue pin on Keyboard & Panels and Gesture Monitor through existing panel lifecycle.
- [ ] Shared command catalog exposes OpenGate commands under OpenGate with concise labels (e.g. Stabilize Clip), Hardware Panels > Speed Editor above Help, and consistent assignable results on Keyboard, Speed Editor, Double Tap and Trackpad. Normal native keyboard shortcuts remain assignable. Verify actual command delivery and profile reopening.
- [ ] Trackpad page selects three/four fingers, directional/circular gesture, modifier combination and scope independently. Gray-area deselection, stable selected state, search, assign, Save/Cancel and reset must work without menu detours. Make physics settings understandable, lazy-load preview and monitor.
- [ ] Distinguish four directional swipes from both circular directions quickly; left/right can independently drag selected clips while clockwise/counterclockwise jog. Audio up/down follows assigned context and selected audio. Verify each assignment against actual native timeline behavior; monitor displays executed action and correct direction. Ordinary clip selection or selection-follows-playhead does not implicitly move clips.
- [ ] Selected native Roll/Trim In/Trim Out edit points respond to horizontal/circular jog using the native selection, including manually selected edges and held commands. Detect actual edit-point state before editing. Native target selection remains unresolved; held Speed Editor commands alone do not satisfy this test.
- [ ] Scrub forward or backward during playback and restore prior play/pause state after lift/flick completion. Preserve the accepted rapid jog response, tactile flick (default on, 0.28 s), full-lift debounce and two-finger scroll isolation. Preserve successful timeline pinch zoom and default enablement in timeline context.
- [ ] Gesture Monitor follows managed panel docking/pinning and uses lazy-loaded original ShuttleGlide single-canvas illustrations, including jogwheel, split, clip navigation and pinch timeline zoom. Preview and real gestures agree on clockwise/counterclockwise and left/right. Show actual two pinch contacts and scale timeline illustration. Commands without individual illustrations use a generic gesture preview and meaningful command label.
- [ ] Assemble the real native entry -> search -> assignment -> save/cancel -> reopen -> execute sequence for each input page. Verify native panel positioning, hide/recall, docking, pin and native return against `opengate-native-entry-flow-acceptance.md`. Record platform-specific compile, fixture, installation and live evidence separately; do not install another candidate on fixture evidence alone.

## Later pass

Provide platform-specific guidance to trackpad/system or device settings where necessary, including Windows and device drivers. Evaluate optional haptic feedback with supported hardware. This is outside the current candidate.
