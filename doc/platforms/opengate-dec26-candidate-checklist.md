# OpenGate · December 26 recording review

**Comparison build** `a97fa313` on macOS. **Candidate branch** `integration/dec26-candidate`.

Check a box after trying the action in Resolve. Keep the build ID, page, timeline,
zoom, input device and result with each failure. A fixture can verify part of a
check. The live boxes start empty. The implementation and evidence log is at
the end. Times below are elapsed from the start of each recording.

## 1. Timeline options and entry points

7:28:27 PM · 00:01–00:56, 02:27–02:49, 04:11–04:55 and 7:46:48 PM · 00:00–01:10

- [ ] **1a** Open Timeline View Options. Hide **Panel Interface Size (Experimental)** here. Check other panel options and nested menus for stray copies, including inside Style.
- [ ] **1b** Use the percentage in the panel header to change scale, return to 100% and reopen the menu. Keep this control, its location and its existing options. Check docked, floating and expanded panels.
- [ ] **1c** In Timeline View Options, find **Marker Lines**, **Marker Wheel** and **Clip Color Wheel** side by side. Neither wheel is buried in Marker Lines. Check the native Edit and OpenGate timelines.
- [ ] **1c.1** Find **Include Ruler Markers in All-Track Selection** directly below **Marker Lines** and above **Marker Wheel**. Toggle it and check the matching Timeline entry. Reopen both menus and restart. Check the preference independently of **Ripple Timeline Markers**.
- [ ] **1d** Open Color Manager → Wheel Placement. Both wheels expose the same settings as Timeline View Options. Change one here and verify the other entry point reflects it.
- [ ] **1e** Open Marker Lines. **Show Marker Lines** is a separate switch. **Thickness** is one inline slider from 1–6 px, default 1, with a visible value. Toggle lines off and back on to verify the thickness survives.
- [ ] **1f** Check **Style → Solid / Dashed / Dotted** and **Layer → Behind Clips / Above Clips / Above Playhead**. Each submenu contains only its own choices.
- [ ] **1g** Check **Duration Tint** and **Tint Opacity**. Default opacity is 15% on fresh settings. Existing settings survive updates. Changing opacity visibly affects the timeline.
- [ ] **1h** Check **Marker Lines → Duration Preview → Name /// Notes / Notes /// Name**. Switch the order in project A and open another timeline in A. Choose the opposite order in project B. Return to A, rename it and restart Resolve. Verify both projects retain their choices and that the wheel settings stay shared.

## 2. Marker Wheel and Clip Color Wheel

7:46:48 PM · 00:01–00:40 cursor, 00:45–00:57 playhead, 00:57–01:10 center and expanded timeline

- [ ] **2a** Each wheel has **Appear at → Cursor / Playhead / Timeline Center**. Keep the existing **Automatic** option for Clip Color Wheel. Change one wheel and verify the other retains its setting.
- [ ] **2b** Cursor places the wheel just below the pointer with the name readable. Open over a selected clip, above it, below it, to the left, to the right and over the playhead. Check that clip avoidance causes no sideways jump. Allow edges to constrain placement.
- [ ] **2c** Playhead centers the wheel on the actual red line. Move the playhead off center, scroll, zoom and repeat. Check both clip selection paths. Test the fallback with the playhead offscreen.
- [ ] **2d** Timeline Center uses the visible track area, excluding headers, toolbar and scrollbars. Compare normal, floating and backtick-expanded timelines. Restore and repeat at another panel scale.
- [ ] **2e** Each wheel has **Mouse Scroll Direction → Normal / Reversed**. Test a physical mouse in both directions. Reversing the mouse leaves trackpad direction and the other wheel alone.
- [ ] **2f** Each wheel has a **Flick** switch. Fresh preferences default to on. Test mouse and trackpad with it on and off. Check that a quick flick advances the palette and that turning it off stops extra travel. Verify one confirmation on release.
- [ ] **2g** **Marker Wheel → Open marker dialog after selection** is a checkbox. Proposed default is off. With it on, release after picking a color. Confirm the color first, then open the editor for that exact marker. Test adding and editing, including a duration marker. Escape or cancel opens no editor. Clip Color Wheel has no such option.
- [ ] **2h** Both wheels appear in Gesture Monitor with matching swatch, category, name and direction. Check keyboard and trackpad activation, cancel, release and Keep last mapped tool visible.
- [ ] **2i** Reopen Resolve and verify both sets of preferences. Check the wheel using a keyboard shortcut, a mapped gesture and any supported hardware entry point.

## 3. Marker commands, colors and editing

7:28:27 PM · 02:13–04:11 and the marker editor screenshots

- [ ] **3a** Find and assign **Add / Edit Marker Color** in Keyboard Customization. Verify assignment, Apply, reopening the preset and execution. Test M and a remapped key, plus native Add Marker and individual marker-color bindings.
- [ ] **3b** Tap M to add one marker. Tap again at the same position to edit it. Rapid double M opens the editor and leaves the name intact. Holding M opens the wheel reliably. Check the hold threshold is under 250 ms and a quick tap still works.
- [ ] **3c** Hold a mapped color shortcut to open the wheel. Test on empty timeline space, an existing marker, a duration marker and a selected clip. Confirm the intended target, including on OpenGate. Cancel restores the original color.
- [ ] **3d** Right-click the ruler → **Add Marker**. Right-click an existing marker → **Marker Color**. Check the native 16 colors, every custom solid and gradient, and **Use Resolve Color** where applicable. Test palette changes and duplicate names.
- [ ] **3e** Double-click a marker. Native and custom swatches share a left edge and consistent spacing. The first custom swatch lines up with the first native swatch. Select a color and verify the selected outline and live preview.
- [ ] **3f** Add enough colors for several rows. Resize the floating editor larger and smaller. Rows reflow from the left. All colors are reachable. Name, Notes, Keyword, time, duration, Remove Marker and Done remain usable. Reopen to check remembered size and readable wrapping.
- [ ] **3g** Change a color, edit the notes, press Done, reopen and undo. Verify the chosen color and marker metadata. Check cancel, removal and one marker per intended position.
- [ ] **3h** In the Media Pool, rename a clip or timeline containing 3. Type 3, M, J and other mapped keys while editing. Test marker text fields too. After editing, verify the shortcuts work again. The 7:28 recording showed 3 working at 01:39.

## 4. Marker rendering, previews and persistence

7:28:27 PM · 03:00–05:15 and the earlier point, duration and hover examples

- [ ] **4a** Existing and new markers obey the global line setting at every zoom. Right-click → **Marker Line** allows individual visibility, thickness, style and layer overrides. Restore each to **Use Global Setting**. Check duration tint and opacity overrides.
- [ ] **4b** Move a solid or gradient marker, stretch it to a duration, drag either endpoint, move the whole range and shrink it back. Check color, line and override persistence during the drag, on release and after reopening. Check nearby markers and identical names.
- [ ] **4c** Point markers show the chosen solid or gradient. Duration gradients span the full range and stretch with it. Keep ruler ticks visible. The two endpoint strokes match the corresponding colors and move live.
- [ ] **4d** A blue duration marker tints blue. Check other native and custom colors. The tint runs from ruler to bottom of the track area, above lane tints and behind clips. Verify the playhead, both ends and tint update while dragging. Check for stray pixels at the old position.
- [ ] **4e** A duration marker shows **Name /// Notes** or **Notes /// Name** in its band before hover. Use a darker background and readable bold name. Omit the divider when a field is empty. Show an ellipsis when text is clipped, including when the second field disappears.
- [ ] **4f** Hover the duration body and each end. One box expands vertically below the range, wraps long notes and stays near the marker. Check a short range, a wide range, a partially visible range and a long unbroken string.
- [ ] **4g** Hover a single point. Its own compact box wraps below the point, stays on screen and disappears when leaving. Check overlapping markers, the screen edges, a long name and multiline notes. No second full-width Resolve tooltip.

## 5. Clip colors and responsiveness

6:42:15 PM · 00:14–01:22 and 7:28:27 PM · 00:56–02:13

- [ ] **5a** Select many clips at a wide zoom. Apply the custom brown, a native color and a gradient. Count selected clips against visibly painted clips. Zoom in and out, scroll, deselect and reopen. Check for missing paint, hue shifts and stray marks.
- [ ] **5b** Compare Original Edit and OpenGate with the same timeline, zoom and selection. Check the red playhead during playback, clicks, scrubbing, panel resizing, expansion and restoration, including over colored clips.
- [ ] **5c** Measure input-to-paint and event-loop latency on the same large timeline with no tint, a single lane tint, a gradient across many lanes, duration tints and cleared tints. Check playback and repeated clicks. Compare median, p95 and worst delay to the installed build.
- [ ] **5d** Open the wheels, paint clips, move markers, toggle tints and expand/restore the timeline. Check for stalls and repeated document scans. Earlier lane-tint measurements were 28 / 105 / 31 ms p95 before, during and after. The 7:46 expansion window peaked at 301 ms. Recheck both.
- [ ] **5e** Check Fairlight playback, pause, scrubbing and return from Edit/OpenGate. The reported playback glitch recovered. Record any recurrence and the active input mode.

## 6. Trackpad mapping and execution

First test an existing profile with Drag Selected Clips and both Shift
directions assigned. Confirm physical movement without editing the profile.
The recording ends with both Shift directions cleared in Default. For that
profile, restore the two directions or use the shortcut once and save.

1:03:45 AM recording · 03:26–05:23. With the Default profile, select
Four fingers, Combined and Edit. Check the Timeline diagram when Shift is
selected. Use **Assign Drag Clips + Shift** once to set both motion axes.
Confirm the two Timeline layers in the draft and after saving. Keep the
separate Up and Down Audio Level bindings. Try the selected A1 clip in the
recording, with the cursor on the waveform, over the playhead and elsewhere
in the Timeline. Confirm real movement and a single release.

December 27 · Select Four fingers, Combined, Edit and Timeline. Compare
**Runs here** with **Assigned in** for the Application and Timeline rows.
The Timeline preview shows both key states for selected clips. Check the
**No modifier** button, Shift, a different hold key and inherited settings.
Double-click an inherited source to edit it. Verify the saved Default profile
with left/right and both turns. Check the same press survives releasing Shift
when the drag started with Shift down. Gesture Monitor should name the selected
assignment and show any failure without a movement count.

7:41:30 PM · 00:34–00:48 and 7:43:37 PM · 00:04–00:24

- [ ] **6a** In Trackpad customization select four fingers, Shift, combined swipe and rotation, selected clips. Compare Application and Timeline. The active panel and selection context are obvious in the heading, diagram, command list and preview.
- [ ] **6b** Every inherited action shows its actual source panel, modifiers and selection layer. Follow the source to edit it. Verify explicit assignments, disabled actions, native defaults and reset. Command chips identify the panel, finger count, modifiers and direction.
- [ ] **6c** Distinguish **Hold to switch an active drag to vertical** from a gesture that begins with Shift already held. Keep the normal Drag Selected Clips mapping. Confirm Shift + left/counterclockwise runs Vertical Drag Down and Shift + right/clockwise runs Vertical Drag Up.
- [ ] **6d** Save, close, reopen and physically execute all four movements. Test the pointer over the clip and elsewhere on the timeline, a playhead over the clip center, multiple selected clips and scaled OpenGate. Verify the correct clip moves with no horizontal drift.
- [ ] **6e** Keep fingers down across several tracks, reverse, then lift. Check one drag and one release. Drag above V1 with only one video track. Resolve creates V2 on drop, as Jordan verified. With Timeline → Linked Move Across Tracks enabled, V1 to V2 moves linked A1 to A2. With it off, check the other item stays on its track. Test independent audio in both screen directions and linked pairs from either side.
- [ ] **6f** Start a horizontal drag, press the configured modifier during the drag, rotate or swipe left/right to move vertically, release the modifier and continue horizontally without lifting. Repeat several times. Check Escape, focus loss and finger lift. Verify no stuck press.
- [ ] **6g** Gesture Monitor shows the actual action, direction and outcome. A failed start gives the reason and no movement count. The 7:43 recording logged four failed starts with one selected clip.

## 7. Navigation, track selection and Speed Editor

7:28:27 PM · 05:15–07:30

- [ ] **7a** Workspace → **Switch to Page → OpenGate** is a direct command beside Edit, discoverable in Keyboard Customization. Test menu and assigned shortcut from Fairlight and Color. Check for a visible flash of Original Edit.
- [ ] **7b** **Shift+4** returns to the last Edit mode. Test both Original Edit and OpenGate with unsaved panel arrangements. The original Edit button, gold key and Use Original Resolve UI each reach the intended workspace.
- [ ] **7c** Workspace → **Show Page → Edit** and **Show Page → Edit OpenGate** independently control the two footer symbols. Reproduce the 1:03:45 AM recording at 02:11 with Edit unchecked and Edit OpenGate checked. Only the key should be visible. Check both visible, each alone and both hidden. Toggle **Show Page Navigation** with F12 and check that the same choices return. Verify restart, navigation commands with a hidden button, and Fusion.
- [ ] **7d** Compare Fairlight’s track selection control with Edit. Select via the header, deselect by clicking away, and test multiple tracks, Clear Track Selection and Lane Color. Button targets must never select a track. Remove the extra selection widgets only after the native controls and Fairlight interaction match.
- [ ] **7d.1** Repeat the 8:44:37 AM recording in Original Edit and OpenGate. Start in blank A2 header space and drag across the controls to A1. Apply Lane Color to both. Click Mute, Solo, Record, the track name and its editor individually. Check that the control receives the click and the selection stays intact.
- [ ] **7e** Resume physical Speed Editor work. Check the device, active profile, assignment, save/reload, actual button events and execution in Resolve. Cover single press, hold, double press and combinations, including conflicts on Close Up. Check In/Out customization latency separately. The recording raised the unfinished feature and did not demonstrate a physical button test.
- [ ] **7f** Use the keyboard-style assignment flow for any physical button. Map single and double presses independently, a held modifier plus another key, and a held button plus left/right jog. Keep hands on the device while switching between horizontal and vertical movement. Check release, reversal, profile changes and native pass-through. Verify the mapped action runs once without a duplicate native action.

- [ ] **7g** Under Speed Editor → OpenGate UI, assign **Timeline Zoom** to **Hold**. Set Press to an explicit command or Disabled. Keep the direction slots at Native. Hold the button and turn the dial right, left and right again. Verify release, reversed mappings with **Timeline Zoom In / Out**, and both Edit layouts. Check the supported buttons individually.
- [ ] **7h** Transfer a saved Trackpad preset to a clean Mac. Check **Keyboard & Panels Customization → Trackpad Physics → Set up this Mac**. Import the preset, enable Trackpad Physics locally and check Gesture Monitor. Verify normal two-finger scrolling and any macOS desktop gestures separately.

- [ ] **7i** In OpenGate at 100%, narrow the Mixer to one track plus the bus. Check the controls, horizontal scrolling and the gray margin with one and several tracks. Expand, restore, detach and return to Original Edit. Verify native widths return.

## December 27 candidate 5bbdd995

- [ ] **8a** In Speed Editor Customization, choose a paired button such as SRC O/WR. Save **Hold → Add / Edit Marker Color** and select JOG. Hold, turn both directions and release. Confirm one marker with the final swatch. Repeat with Escape, a different button release, the optional editor enabled and an existing marker. Compare M and a standalone Single press.
- [ ] **8b** Right-click a ruler marker and choose **Open Marker Box**. Repeat from Index → Markers. Verify duplicate names, a duration and an offscreen marker. Drag the box by its title. With **Pin to Timecode** on, pan away and back and change zoom. Verify the same frame at the drop point. Unpin, float and dock at the timeline edge. Resize the lower-right grip in both dimensions and check wrapping and scrolling.
- [ ] **8c** Drag the hover preview into the timeline. Check the red X, copper clock and blue pin. Double-click the text after dropping at a different time and edit the owning marker. Check name, notes, timing and swatch updates, playhead visibility and **Behind Clips**. Right-click the box to toggle fields. Close and reopen from the ruler or Index. Verify field persistence and that boxes clear on changing timelines and restart. Delete the owning marker. Check **Timeline View Options → Marker Boxes → Close All Marker Boxes**.
- [ ] **8d** Compare the start and end boundary against the index at 24 fps, at a nonzero start and at a drop-frame minute. For unavailable timecode data check the frame-number fallback. Compare the tint edges with the strokes at native and scaled widths.
- [ ] **8e** Change a custom color on an existing marker and a per-marker line override. Undo and redo each from Edit. Move the marker, undo a cut, undo the move and redo both. Check the box and paint follow only the correct marker. Test deleting and recreating a marker at the same frame.
- [ ] **8f** Adjust thickness and opacity without releasing the slider. Make multiple choices, then dismiss with Escape or an outside click. Check the options menu omits duplicate docking entries and that header docking works. Compare playback and cursor response with the menu closed and with several pinned boxes.
- [ ] **8g** Narrow the Mixer to a single strip. Verify the bus returns on widening and on Native return. Verify the three-finger Split Clips mapping in Edit and the held dial zoom with focus on Gesture Monitor.

## 9. Ruler markers and clips together

December 27 · 8:39:48 AM · 00:24–02:10 and 02:55–03:57

- [ ] **9a** On a disposable timeline, place a red marker at the cut, blue before and green after. Invoke Forward on All Tracks with the playhead at the cut. Expect red and green. Move the playhead just past the cut and repeat. Expect green. Invoke Backward on All Tracks and expect blue and red. Repeat with both ripple settings and a remapped shortcut.
- [ ] **9b** Shift-click the red ruler marker out and back in while keeping the clips selected. Add a marker to a manual clip selection with Shift. Check that a plain click on empty gray space clears both selections and that a control click preserves them. Check that clip markers remain attached to their clips.
- [ ] **9c** Drag a selected clip in either direction. Compare exact frame offsets for every selected ruler marker and clip. Verify the omitted marker stays put. Test a snapped drop, a duration, a pinned box, an offscreen marker, a stationary marker at the destination and a canceled drag. Check a single point marker at several zoom levels.
- [ ] **9d** Undo once and redo once. Check clips, marker starts, lengths, notes, colors and boxes together. Repeat with two markers moving through each other's previous frames. Reopen the project and check the colors. Verify a ripple trim separately.
- [ ] **9e** Open the native Markers color menu. Choose a custom swatch and verify the new marker. Check Flags separately. Repeat with the checkbox disabled and verify native all-track behavior.

## 10. December 28 live checks

- Built `755c7312` on `integration/dec28-speed-candidate`. The installed
  build is `755c7312` with rollback to `a4b954b9`. Use the December 28 recordings at 8:09, 8:12
  and 8:22 AM for the live checks below. The audit records the fixture results.

- [ ] **10a** Hover a ruler marker without clicking. Before the preview
  appears, click where its body will be. Check the timeline gets the click.
  Hover again, drag the visible header and body directly, then test the clock,
  blue pin, close and an adjacent clip click. Test both Edit layouts.
- [ ] **10b** Repeat 9a–9d from a selected clip and from a selected ruler
  marker. Check the moving preview, the exact snapped frame offsets and one
  Undo and Redo. Compare automatic and manually time-pinned boxes.
- [ ] **10c** Repeat 6d–6g with tight turns, a partially scrolled section
  and a quick reversal. Compare vertical travel and the original horizontal
  feel at three zooms. Check real lift, a momentary contact loss and V2.
- [ ] **10d** In Gesture Monitor, click Fine, Normal and Fast independently
  for Timeline Jog and Clip Drag. Check the red indicators, hide and
  reopen the panel, lift and start again. Check Normal on a fresh launch.
- [ ] **10e** In Keyboard Customization → Commands → All Commands search for
  “gesture” and “speed”. Find Cycle Gesture Speed here and under OpenGate UI. Assign a key already used for an ordinary command. Save and switch presets.
  Tap during each eligible gesture and check Fine → Normal → Fast → Fine.
  Verify regular command delivery after lift and typing during rename. Test
  Roll and Trim handles. Verify vertical travel, unrelated swipes and the
  physical Speed Editor do not change with the monitor buttons.
- [ ] **10f** Check ordinary launch shortcuts and the command submenu in
  both layouts. Verify smooth playback, playhead painting, page return and
  the full native-entry flow with a disposable project.

## 11. December 28 candidate 33dc51e0

- [ ] **11a** On a disposable copy of the project, ripple-delete 108 frames
  before Visual. Check the marker at 00:01:56:06 and Undo back to 00:02:00:18
  at 24 fps. Compare gradient, notes, duration, line, selection and box offset.
  Redo. Repeat with ripple trim, ripple off, adjacent markers, a stationary
  destination, an individual left-edge resize and a clip marker at the same frame.
- [ ] **11b** Test mixed moves by mouse, held Move, four-finger drag and
  Speed Editor in both directions. Compare exact frames and one Undo/Redo.
  Repeat with a canceled move, a vertical move and a native ripple that already
  moved the ruler. Check deletion, Undo and a new marker at the old position.
- [ ] **11c** Compare clock, screen and floating pins. Pan away and return,
  zoom through compact size, click to expand, resize and reopen the project.
  Double-click a box field and type. Check the native dialog before finishing.
  Type in the dialog and return to the box. Check one Undo/Redo for the full
  edit. Cancel a second draft and check that it creates no history entry.
- [ ] **11d** Repeat the 9:55:55 recording. Click a point marker and compare
  its highlight to Resolve's. Sweep a marquee over a marker and clip, reverse
  before release and repeat with Shift. Verify the highlight changes during
  movement and the duration band has no white rectangle.
- [ ] **11e** Repeat 10d–10f with different finger counts. Compare playback,
  click response, playhead and box damage at five scales in both Edit layouts.
  Check ordinary hotkeys and command submenu after a normal launch.
- [ ] **11f** Hold Trim In or Trim Out and jog across a ripple boundary.
  Compare the native marker positions, paint, line settings and pinned box
  before release, after release, after one Undo and after one Redo.
  Repeat with a mouse trim and a menu ripple delete. Check the native history
  for a single step and repeat with Ripple Timeline Markers off.
- [ ] **11g** Give identical native markers distinct OpenGate colors and
  box placements. Ripple-delete across an earlier stationary marker. Check
  the resulting positions and metadata, then Undo and Redo. Repeat with
  reordered, duplicated and copied markers. Verify the same result on reload.
  If a move remains ambiguous, check that no other marker inherits the box
  or paint. Undo and check that the original fields and placement return.


## 12. December 28 candidate 24bdbba7

See the [timeline stack acceptance checklist](opengate-timeline-stack-acceptance.md)
for the single-pane switch regression and the expanded transfer checks.

- [ ] **12a** In both Edit layouts, use Display Stacked Timelines and the
  native add-view control to open two panes with one tab each. Test a normal
  tab click, the dropdown, plus, close, a drag inside the strip and Escape.
  Drag one tab to all four edges of the other pane. Check the preview, release,
  divider sizes, active editor, original scenes and playhead in both panes.
- [ ] **12b** Change the divider and switch pages, reopen the project and
  restart Resolve. Check order and size. Close a pane, restart and verify
  that it stays closed. Test a different project and an unsaved workspace.
  Record separately the shared-strip tear-off, return to a strip and Source
  docking cases that still require native tab transfer.
- [ ] **12c** Use the purple audio edits in the screenshot. Zoom through the
  width where the bodies become flat lavender and back. Repeat with a solid,
  gradient and texture on both Edit pages. Compare the neighboring unassigned
  edits, label, waveform, fade, selection and playhead. Check each visible
  pixel of a narrow edit and the full body after returning to the first zoom.
- [ ] **12d** Compare playback, scrubbing, drag and resize on the same project
  and monitor settings. Record input misses and frame time spikes at 100% and
  147%. Check both active panes and the ordinary keyboard and command menu
  paths. Repeat section 11 for marker behavior.

## 13. December 28 candidate 722ded4e

- [ ] **13a** Drag the track header slowly, then rapidly in both directions.
  Check newly exposed clips during movement, final width on release, scroll
  controls, narrow layouts and the same width on sibling timelines. Reopen
  the workspace and confirm the saved width.
- [ ] **13b** Compare 100% and 300% with section 12. Record movement and
  release separately for the header and panel divider. Check clip dragging
  and native playback on the same project.
- [ ] **13c** With all-track ruler selection enabled, test both directions
  with a point and a duration marker. Record actual clipboard membership,
  deletion and ripple behavior separately. Check one Undo and Redo for
  each edit, including custom paint and marker boxes.

## 14. December 28 candidate f06f8aab

- [ ] **14a** Open two different timelines side by side. Put a point on the
  same timecode in both and pin a box to each with the clock control. Pan,
  zoom, switch focus, close a pane, reopen and restart. Each box should stay
  inside its own timeline and follow its own timecode. Check the blue floating
  control separately.
- [ ] **14b** Hover a small point, move into the box while the playhead advances
  and grab it. Repeat with one point and with a duration. Pan an offset pin out
  of view and back. Check deletion and Undo on the owner only.
- [ ] **14c** Compare the 120-pixel duration with the screenshot. Test Name
  first and Notes first, both handles, clipped ends and a crossing playhead.
  Repeat in Original Edit and OpenGate.

## Evidence log

- Local build f06f8aab passed bootstrap, signatures and marker fixtures.
  See the [audit](opengate-task-audit-20261020.md) for the supplied-identity
  test and live gaps. Installed build f06f8aab with rollback to 755c7312.


- Local build 722ded4e reduced header motion p95 from 34.4 to 9.9 ms at
  100%. Release took 28.9 ms. The [audit](opengate-task-audit-20261020.md)
  records the remaining drag and resize costs and the mixed edit gaps.


- Local Mac build 24bdbba7 passed signature and bootstrap checks. The new
  fixtures checked single-tab pane placement, project isolation and narrow
  clip paint. The viewport rerun passed after three cursor failures. See the
  [candidate audit](opengate-task-audit-20261020.md) for timing and scope.
  The installed build is 755c7312.


- Built `a4b954b9` on `integration/dec28-candidate` and verified it loaded
  in Resolve. Rollback is `613c1b5e`. Replay the December 28 12:50:02 recording on a disposable
  timeline in both Edit layouts. At 00:03 and 01:57 compare Z and X marker
  membership before and after zoom. At 00:08 drag the clips and then the
  selected ruler marker. Check the same snapped displacement and one Undo
  and Redo. At 00:39 grab the untouched preview header and body. Repeat
  with the clock and blue pin. At 01:16 hold Shift and move beyond the
  visible tracks, reverse and release. At 03:12 compare the four fields
  during preview, editing and native dialog handoff. Check for repeated
  clicks and new crash reports. Fixture results are in the audit.

- Local candidate `613c1b5e` passed the four-finger baseline, marker preview,
  box, live-data, paint, header sweep and workspace fixtures. Only track
  selection went to main. Resolve previously loaded `613c1b5e` with rollback to `62f8480b`.
  Repeat the 10:53 grab and float sequence, the 11:04 note handoff, the
  11:05 Original Edit sweep and Z selection, and the 11:17 rectangle across
  ruler and clips. Check the saved Page jump setting at both zoom extremes.
  Verify a drag from each selected surface and one Undo and Redo. The
  fixture checks do not establish live acceptance.

- Candidate `62f8480b` previously loaded in Resolve with rollback to `1b563f57`.
  Repeat 6d with the saved four-finger profile and Shift held before contact.
  For the box, drag the header and body straight from hover, then click the
  clock on a fresh preview and pan. Repeat 9a–9d after zoom and undo, using
  the 10:06:21 AM recording as the comparison. The fixtures passed for the
  surface grab, pin, gesture routing, ruler selection and displacement.
  Live mixed movement, snap, grouped undo and redo remain open. The new
  marker-selection events distinguish selection, missing scale and release.
  Full first-open, paired Edit, marker paint and timeline performance passed.

- Candidate `1b563f57` passed paired Edit and surface navigation fixtures.
  The test removed the simulated native checkbox-to-button connection.
  It exercised a native re-show, all four visibility combinations, the
  full bar, a rebuilt menu, hidden-key access and restart with both hidden.
  The 100% timeline fixture measured 3.137 ms p95 per moving playhead loop,
  14.932 ms per full drag repaint and 28.096 ms per resize. The 1,500-clip
  input fixture reported zero document rereads. The signed helper is local.
  Live checks remain open.

- Candidate `755f0fd0` passed the direct header, Fairlight artwork, Lane Color,
  marker live-data, paint, preview, box and paired Edit fixtures. The mixed
  drag uses a verified 21.1.1 ARM64 binding. It needs a measurable frame axis
  and stable selected clip identities. Live native movement and grouped history
  remain open. The installed build is `6670aae8`.

- Candidate `88f4e639` passed the timed hover, direct drag and pin tests.
  Move slowly from the ruler into the box and check that the header,
  controls, text and dimensions stay in place. Move away without grabbing
  and verify dismissal. Repeat with a drag and a clock click. Check the
  same interactions with the marker behind the playhead in both Edit layouts.

- Candidate `a29e5704` passed the preview-to-box and pin tests. At 01:51
  in the 1:23:08 AM recording the preview displayed 00:30:14:02. Check
  that the same time survives clicking the clock and dragging the preview
  directly, including with the playhead under the marker. Verify the copper
  clock controls timecode placement and the blue pin controls stacking.
  The local package passed verification. Live Resolve interaction is pending.

- Candidate `f11ca7ba` passed the two-layout drag fixture with both command
  paths. The physical A1 test remains open. The local installation is
  `6670aae8`. See the [drag audit](opengate-task-audit-20261020.md).

- The 1:03:45 AM recording showed two overlapping hover previews, lost timing
  on opening the box, a native window title bar after unpinning and colliding
  boxes on zoom. Verify the clock, inline text, Done, Escape and timestamps
  from the hover preview and the right-click entry. Compare the Edit checkbox
  with the actual native icon and fit the restored Mixer beside the timeline.
- December 27 · Installed `6670aae8` locally with verified rollback to `5bbdd995`.
  Resolve loaded the candidate and all 69 settings hashes matched after launch.
  See the [installation and test audit](opengate-task-audit-20261020.md).

- Candidate `5bbdd995` compiled and passed signature verification. The local installed version remains `bb2b499a`. The new tests use Qt fixtures and leave the live checks open.
- The marker box fixture exercised dragging, pinning, wrapping, resizing, panning, zooming, floating, edge docking, closing, reopening, field reload and timeline isolation. The native marker fixture exercised index row matching, duplicate rejection and exact 24 fps and drop-frame boundaries.
- The Speed Editor fixture checked one held confirmation, unrelated button release, cancellation and repeated release. The marker paint fixture exercised compare-and-replace on Undo and Redo. Actual hardware and Resolve history callbacks await live verification.

- Installed `bb2b499a` and verified launch, controls and the workspace menu. The comparison build `a97fa313` is available for rollback. See the [candidate audit](opengate-task-audit-20261020.md) for build and fixture results. Live interaction checks remain open.
- The [native workspace acceptance flow](opengate-native-entry-flow-acceptance.md)
  remains the regression check for the assembled workspace, including direct title
  dragging, flat Panels, pinned bands, unsaved state, restart and Native return.
- The marker editor option defaults to off. Both wheels default to Flick on and
  preserve explicit saved settings. The wheel fixtures exercised independent
  mouse reversal, momentum and contact samples.
- The marker menu fixture checked both preview orders, two project IDs, a
  reopened store, nested folders, expired links, a cycle and changed band pixels.
  The Mac adapter uses the media-pool root UUID on Resolve 21.1.1. Verify the
  lookup with live projects. An unavailable ID disables the menu.
- The marker paint fixture measured 1.451, 2.245 and 3.941 ms p95 for 24 solid,
  dashed and dotted gradients respectively. These are synthetic paint timings.
- **1–4** Menu, wheel, keyboard context, marker paint and native field fixtures
  cover the new controls, saved preferences, field order, range edges and alignment.
  The Fairlight projection fixture covers a partially visible duration. Verify the
  actual page transition, marker dialog, rapid M, hover and native drag in Resolve.
- **5** The 80-track, 9,600-clip fixture measured 41.73 ms cached versus 96.25 ms
  for the previous path across 25 frames. The Qt viewport fixture compared the
  original scene with Original Edit pixel for pixel. Both Edit layouts drew the
  playhead over a colored clip and cleared its old position. Check actual input latency and playback
  with the same project and settings. Native GPU rendering remains open.
- **6** Mapped drag fixtures exercised scaled and Original Edit swipes, rotations,
  reversal, release and modifier transitions. Test the actual V1 drop, linked
  movement, independent audio and the Gesture Monitor on hardware.
- **7** The paired workspace fixture exercised Switch to Page with the key hidden,
  Native return, restoring an unsaved layout and switching a saved Speed Editor
  profile back to Native through the timeline dropdown. Existing track selectors
  stay in use pending comparison with Fairlight hit targets.
- The Speed Editor fixture exercised 25 paired controls, 11 held operations
  and four single-press controls. The command fixture covered double press,
  modifier chords, bidirectional zoom and native tap fallback for paired keys.
  SHTL, JOG and SCRL still require a separate capture path. Video Only, Audio
  Only, Ripple Delete and Stop/Play support single presses only. Verify physical
  delivery and the live command catalog on Cut and Edit.
- The headless Mixer fixture checked 67 points per strip, a one-point divider
  and restoration of the 201-point native minimum. Resolve was open during the
  native-window session check, so that suite compiled and skipped execution.
- To move mappings between Macs, use **Export Saved Preset** and **Import Preset**
  in the corresponding profile menu. Select the imported preset. Enable Trackpad
  Physics locally. The receiving Mac keeps its own global switches. Its Resolve
  preset supplies its native keyboard bindings. Test a gesture in Gesture Monitor
  before checking the resulting timeline change.
