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

## Paired IN/OUT timer verification (2026-12-23)

On the installed ARM64 slice, the IN callback at `0x1046c1cd4` checks the OUT timer's state at object offset `0x118`. The OUT callback at `0x1046c1d8c` checks the IN timer's state at `0xf8`. When the opposite timer is active, both stop the timers at `0xe8` and `0x108` and dispatch enum 8 (`markResetInOut`). The initializer at `0x10469a434–0x10469a454` sets both timers' intervals to `0x64` (100 ms). This is the paired input window in the static implementation, not measured physical press-to-command latency. The general Speed Editor gesture detector's 250 ms timer is separate. OpenGate keyboard Chords use a 100 ms profile default with explicit per-chord overrides and wait for a competing larger chord only when necessary.
