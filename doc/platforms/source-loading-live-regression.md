# Source loading and native command regression gate

This is a required live Resolve check on each platform. No result is inferred
from compilation, panel fixtures, focus events, selected Media Pool items or a
Source page becoming visible. Repair runtime `2b6c5c8` **failed** Jordan's live
trial (blank maximized Source and missing Workspace Toolbar) and was rolled back.
Subsequent local fixes do not establish that Media Pool loading succeeds.

Use tester-approved disposable media/project content. Do not create or modify a
user's project, media or database automatically. Use two clearly different clips
A and B, plus a compound clip C with a recognizable result. Keep the expected
Source title and image identifiable; alternate clips to avoid a false pass from
an already loaded viewer. Record Resolve version, OS, OpenGate build/session,
arrangement, input route and result. Screenshots/video are opt-in evidence, not
part of automatic diagnostic export.

For each row, double-click A, B, C, then A in Media Pool. The actual Source title
and rendered image must match each target without dragging, a second command or
a workspace switch. Then play/scrub the loaded clip to check the real viewer.

| Arrangement / action before loading | Mac | Windows |
| --- | --- | --- |
| Original Resolve UI baseline | Pending on candidate | Pending |
| OpenGate, Mixer docked | Pending | Pending |
| OpenGate, Mixer floated using its placement control | Pending | Pending |
| Hide/recall Mixer in the retained floating host | Pending | Pending |
| Close floating Mixer (existing X docks), then load | Pending | Pending |
| Source floated, then docked again | Pending | Pending |
| Source inactive in a tab group, recall/select it, then load | Pending | Pending |
| Source hide/recall using Panels and its assigned hotkey | Pending | Pending |
| Page departure/return, then restart with retained arrangement | Pending | Pending |
| Native return, Source and Program backtick maximize/restore, load | Pending | Pending |
| OpenGate re-entry after Native operations | Pending | Pending |

Stop at the first failure and export support before changing arrangements. Record
whether dragging the same clip works, and whether Native succeeds. Do not use
workspace switching as evidence that an earlier paint failure passed. Native
maximize/restore must leave the viewer and neighboring Index/Timeline correctly
painted, with no stale or overlapping transport strip. Panels must be absent in
Original Resolve UI and present on OpenGate re-entry.

## Command coverage and live outcomes

| Command | Automated evidence | Required live outcome |
| --- | --- | --- |
| OpenGate maximize/restore | `panel-commands`, `native-preset-bindings`, `opengate-first-open`, `native-controller-flow`, displayed `viewer-expansion-latency`: dispatch, bounds, owner restoration and surrogate painting | Correct real Source/Program image and neighboring painting after repeated restore in both modes |
| Detach/float | `panel-sessions`, `panel-groups`, `opengate-first-open`: native fixture hosts, gestures, docking, retained-host recall | Real content, signals and Source loading survive each transition |
| Stabilize | `native-edit-command`, `workflow-wrappers`, `native-preset-bindings`; seven selected-clip API unit tests | Menu and remapped shortcut each run once on selected video, including hidden Inspector; actual Resolve completion and result, with no unintended clip affected |
| Fixed Playhead | `native-edit-command`: correct Edit action, both directions, hidden custom row and exactly-once handler | Actual playback switches between fixed and moving playhead modes, from menu and shortcut |
| Resolve Cinema Viewer / other native viewer maximize | Window-priority fixtures only; exact command identity must be recorded | Native command fires, renders, exits and restores focus/arrangement; do not substitute OpenGate panel maximize coverage |

Installed Resolve 21.1.1 SDK inspection (`Scripting/DaVinciResolveScript.pyi`)
found `MediaPool.GetSelectedClips()` and `Timeline.GetCurrentVideoItem()`; neither
reports the media loaded in Source. No documented Source-loaded-clip getter was
found. The new diagnostics observe native item-view double-click/activation and
Source stack changes without selecting media or reading clip names. They help
locate the failed transition but cannot establish successful decoding/rendering.
Until a reliable native load assertion is established, the table above remains
a live gate, separate from automated fixture receipts.
