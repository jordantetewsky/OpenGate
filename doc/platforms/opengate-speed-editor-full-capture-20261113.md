# Full Speed Editor input capture — November 13

## Scope and preserved checkpoint

Jordan requested an ordered capture of every physical button, including double
press, hold, tap-then-hold and held wheel gestures, with a 15-minute window.
Accepted remap checkpoint remains local main `6a137e2`, production-equivalent to
installed `ce2404c`. Jordan additionally confirmed frame-left/frame-right commands
work when assigned to supported Close Up/Place on Top. Slip Src/Dest remain
unverified for runtime interception; this capture does not enable more mappings.

## Ownership and data flow (corrected connected-device probe)

- `speededitorhidreports.h` decodes physical reports and per-device edge sets;
  it does not infer gestures or commands. The original standalone IOHID CLI is
  retained for offline device checks only: it cannot open while Resolve owns the
  device exclusively. Production capture uses `speededitorreportlease.h` to lease
  Resolve's existing registration import and `speededitornativereports.h` to copy
  raw reports before forwarding the exact original callback. It does not open or
  seize a second connection, change device flags, send reports or reset hardware.
  `speededitorreportstream.h` decodes/drains on the GUI thread with per-device
  edge histories, sharing native device ordinals supplied by the coordinator.
- `speededitornativeevents.h` owns bounded native provenance recording. It keeps
  131072 observations, with at most 98304 wheel observations, reserving capacity
  for buttons. Overflow/dropped wheel counts remain explicit.
- `speededitornativerouting.h` retains runtime ownership and offers the existing
  recorder one observation tap. `speededitorinputlease.h` borrows that tap when
  present; it cannot replace an already-owned enqueue slot. Stopping observation
  does not stop routing. A lost routing tap ends the trace explicitly.
- `speededitortracefile.h` owns a nonrotating artifact. The existing probe drains
  native callback records on the GUI thread, supervises time and storage failure,
  and logs lifecycle status. Samples no longer use rotating application logs.
  No profile/settings writer was added.

Raw and native records use the same mach_absolute_time clock with timebase
metadata. Native capture is once per Resolve launch and requires exact PID plus
session identity. It is never automatically armed. Raw recording now shares the
same start/stop lifecycle and artifact. The lease observes only new verified
Speed Editor registrations. After arming, USB must be reconnected. On stop, the
registration import is restored; already-registered callbacks remain pinned and
forward normally with recording disarmed. No blind callback re-registration.

## Operator flow

1. Install diagnostic helper atomically, preserving the accepted live bundle and
   settings. Relaunch Resolve; verify the new build/session.
2. User selects Native Speed Editor and opens a disposable populated timeline.
   Keep that profile for the whole capture; native insert/delete/trim commands
   really run. Use the mouse to stop playback or recover the view.
3. Atomically request native start with seconds=900/current PID/session. Verify
   input-trace.started and its dedicated trace_path before asking for USB reconnect.
   User unplugs/reconnects USB once AFTER arming. Require device-registered then
   reports-received from a known test press before GO. Current connected Bluetooth
   or USB devices are not retroactively wrapped; a restart alone is insufficient.
4. User follows speed-editor-full-capture-checklist.txt. Keep a five-second pause
   between groups. End early on user DONE by writing native stop; wait for both
   recorders to drain and input-trace.finished. Preserve artifact/session metadata.
5. Report button coverage, both edges, observed gesture sequences, native origins,
   missing controls, overflow, disconnects and write errors. No UI movement does
   not imply no input; ROLL may trim without moving the playhead. Do not promote
   raw button discovery to command-routing acceptance.

## Verification / current acceptance

Pure HID report fixture: all uint16 identities, full pressed sets, chord changes,
signed dial values, compound/truncated/unknown reports pass. Passive macOS helper
build passes. A 5-second unsandboxed readiness check opens actual registry device
4294972275 nonexclusively with zero errors; no gestures were requested, so zero
reports is explicitly not a hardware capture acceptance.

Native event forwarding fixture: 25 checks pass. Native routing fixture passes,
including actual shared enqueue observation, exactly-once Native forwarding,
and disarming without disabling routing. Command-runtime fixture passes.
Probe request/artifact fixture passes (including 900 seconds, stale PID/session,
file watcher, exclusive artifact creation, and first/last of 10000 saved samples).
File watcher required unsandboxed execution; sandbox run cannot deliver events.

Production diff review: existing recorder and hook owner reused; no parallel
routing controller or profile state; dedicated storage and physical decoding have
separate focused boundaries. Raw helper is macOS-specific; decoder is portable
C++ and the trace file uses shared Qt. Windows hardware/backend not tested.

Numbered Native-entry contract was reread before installation preparation.
Actions 1–3 and 11 retain workspace/menu/restore entry points; 4 retains native
hotkeys/backtick; 5/8 retain native title dragging, reclaim and owner restoration;
6/7 retain title controls and synchronized hideable bands; 9 retains flat Panels,
Commands access and navigation; 10 retains actual viewport/maximize behavior.
This diagnostic changes none of these paths. Prior assembled-flow evidence and
open native-GPU/platform gaps remain; it does not close item 12 live acceptance.
Build, installation and full live capture must be recorded separately below.

## Live readiness correction, November 13 evening

Installed4aee086 passed25file verification and loaded PID21588. With Resolve
running, the separate helper failed kIOReturnExclusiveAccess0xe00002c5, recording
zero reports. Prior nonexclusive readiness occurred with Resolve closed and did
not establish concurrent delivery. No15minute capture was started. User selected
Native, connected USB and quit Resolve, requesting corrected installation.

The registration wrapper must match exact native caller, callback, derived vptr,
HID handle,128byte buffer, vendor/product and nonclosing state. USB reconnection
after explicitarm uses Resolve's ordinary new-device registration. All other
registration calls and all original report arguments pass unchanged. No startup
DYLD preload (previously failed), native blind re-registration or deviceflag edits.
New module fixtures, integration build/install and liveUSB registration status
must be recorded separately; current fullcapture hardware acceptance pending.

Corrected integration fixture passes: raw samples reach the GUI decoder with
complete press/release edges, exact bytes and shared native-device ordinals.
The input request watcher, 900-second limit and nonrotating artifact tests pass.
Organization review: registration ownership, callback recording and GUI report
decoding are separate focused modules; the existing probe coordinates them.
Standalone HID capture is removed from the live operator flow. No profile state
owner, duplicate runtime controller or workspace implementation was introduced.

## Completed live capture — session 9598d306

Corrected source `e261f78` installed and verified (25 managed files, signature,
three protected settings files unchanged); transaction
`8E944A57-328C-41C7-AE5B-6B85C1CB16DE`. Resolve loaded PID23025/session
`9598d306-43df-4630-9cd6-97b50fbaa66f`, Native profile. The request armed 900 seconds;
USB reconnection produced a guarded native registration and actual raw reports.
JOG29 press/release and native mode selector605 were confirmed before GO.

Jordan changed test order, performed the IN/OUT clear functions, and ended early.
Explicit stop completed: all three pointer leases restored with no retained lease.
Captured7650 raw reports and17021 native observations across about537 seconds of
physical activity; zero raw errors, copy failures, oversize reports, dropped
button/dial reports or native overflow. All40 observed raw button IDs have balanced
press/release counts. All nine cameras (raw51–59) are present. IN7/OUT8 and their
combined chord are captured. This records input, not independent proof of the
Clear In/Out editing result.

The three absent buttons are TRANS34, SNAP46 and SPLIT47. Labels are established
from native selector-to-handler evidence, not the user's changed order. Camera
selectors370–378 enter the same camera handler with indices0–8. Detailed raw
coverage, durations, gaps, held-wheel directions and chords are preserved under
`build/speed-editor-connected-capture-20261113/capture-9598d306/coverage.json` with
its immutable `trace.jsonl` and session snapshot. No all-gesture acceptance is
claimed from similar camera behavior or measured press durations. The remaining
short physical pass is those three buttons, once another capture is armed.

This establishes live report capture/forwarding for observed inputs. It does not
enable new custom mappings, close all43-button coverage, or satisfy outstanding
workspace/GPU/platform acceptance. Recording is now off; future retest needs a
fresh Resolve session because the current probe admits one capture per launch.
