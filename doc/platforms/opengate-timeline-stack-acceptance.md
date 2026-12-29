# Timeline tabs and stacked timelines

Run in Original Edit and Edit OpenGate on a disposable project. Start with
Resolve alone, then repeat with the installed helper and the same project,
window, zoom, settings and input sequence. Record the build and actual
results. The December 26 checklist sections 12 and 14 cover the earlier
pane and marker checks. The December 28 candidate 864a0e6a has simulated
tab transfer, playhead and pane tests. Live acceptance remains open.

## First check the ordinary switch

- [ ] Double-click Timeline 3 in the Media Pool, then Timeline 4. Repeat
  with one tab, multiple tabs, Display Stacked Timelines on and off,
  and after reopening the project. Repeat by tab click and dropdown.
  Try duplicate names, rename, reorder and rapid switching.
- [ ] At the native switch, compare the Program sequence, displayed scene,
  selected tab's sequence, tab text and painted label. Record the current
  index even when it stays fixed. Check the active editor and command target.
  A stale label with a correct sequence differs from a stale tab binding.
- [ ] Compare the same action with native scrolling, the OpenGate scroll
  viewport alone and stack handling alone. Record the exact point where
  the paths diverge. Check that a normal switch leaves sibling panes intact.

## Placement and input

- [ ] Use Display Stacked Timelines, plus, close and dropdown in both layouts.
  Verify one toolbar, consistent tab visibility and reachable controls.
  Clicking inside a pane activates its timeline. A click on a button performs
  its action once. Drag inside the strip to reorder.
- [ ] Drag a tab past the strip. Test all four edges for a split, the center
  for joining a tab group, and the outside for a floating pane. Test a
  single tab and a shared strip. Verify the preview, release and Escape.
  Return a floating pane to its slot. Reject duplicate or failed transfers
  without losing the original. Check a project switch during a transfer.
- [ ] Test two and three timelines in both orientations. The current
  splitter has one axis. Mixed rows and columns need a separate layout
  decision. Move the divider in both directions and check usable minima,
  smooth motion, one toolbar and accurate hit targets.
- [ ] Drop a tab onto Source. Confirm viewer routing and playback, then
  return to Program. Check the red Program, blue Source and gray parked
  playheads at their own positions. Hidden or offscreen playheads should
  incur no drawing work.

## Editing and restoration

- [ ] Put distinct custom gradients and boxes at the same timecode on two
  timelines. Switch focus, pan, zoom and move the selection. Forward and
  Backward on All Tracks, copy, paste, delete, ripple delete, trim, Undo and
  Redo must affect the active timeline only. Verify exact gradient stops,
  marker text and placement through delete, Undo, Redo and Undo again.
- [ ] Switch pages, return to Native, reopen the project and restart.
  Verify orientation, order, membership, tab groups, divider sizes, floating
  geometry, last active timeline and unsaved workspace changes. Close a
  tab and a pane, restart and confirm both stay closed. Check another project.
- [ ] Compare playback, jog, drag, divider motion and resize against
  the single-pane baseline at 100% and 147%. Record frame times, missed
  clicks and visible paint errors on real media, including narrow clips.

## December 28 switch investigation

The installed Resolve 21.1.1 ARM64 slice matched SHA-256
801848888e276e40cefcc89011155702ddf67bb6ecfccff4de60ff505685e2a9.
The native controller at 0x1030e102c compares the incoming sequence with
the sequence in each tab. A match leads to QTabBar::setCurrentIndex at
0x1030e11e0. A miss calls 0x1030e025c at 0x1030e1148. The current-tab
replacement branch reaches 0x1030dd868, which updates the sequence handle
at 0x1030dd9d0 and calls QTabBar::setTabText at 0x1030dd910. The tab
menu handler at 0x1030e36fc also reaches the replacement helper via
0x1030e3004. These are static paths. The exact branch taken on the
recorded Media Pool double-click remains unobserved.

OpenGate's TimelineTabDrag listens on the tab bar. NativeTimelineTabs
checks the tab and scene together when a transfer is pending. The
NativeTabViewport scroll wrapper was active in the recorded session.
Its currentChanged listener handles scrolling, and NativeTimelinePlayheads
listens for index changes and tab clicks. Neither is a title writer.
The session log lacks a tab identity and text comparison. The recording
shows the mismatch, but does not establish which stage failed or whether
the same failure occurs with Resolve alone.
