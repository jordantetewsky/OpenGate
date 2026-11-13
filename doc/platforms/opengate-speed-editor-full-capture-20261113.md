# Full Speed Editor input capture — November 13

## Scope and preserved checkpoint

Jordan requested an ordered capture of every physical button, including double
press, hold, tap-then-hold and held wheel gestures, with a 15-minute window.
Accepted remap checkpoint remains local main `6a137e2`, production-equivalent to
installed `ce2404c`. Jordan additionally confirmed frame-left/frame-right commands
work when assigned to supported Close Up/Place on Top. Slip Src/Dest remain
unverified for runtime interception; this capture does not enable more mappings.

## Ownership and data flow

- `speededitorhidreports.h` decodes physical reports and per-device edge sets;
  it does not infer gestures or commands. A macOS CLI owns a separate nonexclusive
  IOHIDManager and writes raw/decoded reports. No device output, feature report,
  authentication, reset or seizure is implemented.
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
session identity. It is never automatically armed. The raw recorder is a
separate process, with independent timer, stop-file and SIGINT support.

## Operator flow

1. Install diagnostic helper atomically, preserving the accepted live bundle and
   settings. Relaunch Resolve; verify the new build/session.
2. User selects Native Speed Editor and opens a disposable populated timeline.
   Keep that profile for the whole capture; native insert/delete/trim commands
   really run. Use the mouse to stop playback or recover the view.
3. Start passive CLI outside the execution sandbox, await its device-ready line,
   then atomically request native start with seconds=900/current PID/session.
   Verify input-trace.started and its dedicated trace_path before saying GO.
   Stop the passive recorder if native admission fails. Do not spend the user's
   test window waiting for setup or assume that device-ready means reports arrived.
4. User follows speed-editor-full-capture-checklist.txt. Keep a five-second pause
   between groups. End early on user DONE by writing native stop and the raw
   recorder's stop-file. Preserve both artifacts and active-session metadata.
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
