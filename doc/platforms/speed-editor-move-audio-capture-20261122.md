# MOVE, ROLL and AUDIO LEVEL capture — live input and outcome evidence

## November 23 live capture outcome

### MOVE repeat: measured translation, no split

Jordan requested another capture and clarified that the demonstrated operation
was MOVE, not SPLIT. The first capture's changed duration did not establish that
Jordan had invoked SPLIT; describing it as a proven split was too strong.

The existing outcome sampler now has an explicit `timeline-clips` policy: rescan
video/audio tracks each sample, capture new identities and disappeared identities,
and avoid dereferencing removed objects. Limits are 16 tracks, 256 clips per scan,
512 distinct IDs across a trial and the existing 45-second/sample ceiling. Existing
selected/neighborhood policies retain their behavior. Thirteen offline checks pass,
including split-created clip movement after selection clears, removed objects and
inventory bounds. No installed runtime or native state writer changed for this
sampler correction. Public API calls remain read-only and snapshots non-atomic.

Live repeat `d2f1286a-c896-469e-b700-cff0d8199803` used the same running build and
Native profile. All six video/audio clips were inventoried across 153 snapshots.
No clip identities appeared or disappeared. One linked video/audio pair moved
from frame 31,916 to 32,889: **+973 frames for both start and end**, retaining a
3,210-frame duration and unchanged source ranges. Other clips stayed fixed.
This establishes actual translation in the observed test, not trimming or splitting.
There were 174 native MOVE held updates and three balanced key-47 press/release
episodes. Raw native integer values summed to 1,006 across the full input trace;
do not equate that entire-trace sum with a universal frame conversion or silently
ignore timing/transaction boundaries. Preserve the original samples for alignment.

Recorder explicitly stopped; 471 raw / 1,206 native records, zero drops/errors,
no overflow, no pending lease/protection repair. Artifacts alongside the earlier
capture: `move-dynamic-repeat-outcomes.json`, `move-repeat-input-final.json`, and
`move-repeat-summary.json`. Existing `analysis.py` only compares identities present
at both window endpoints; it is insufficient alone for a future trial with new or
removed IDs. This repeat's summary was checked across every inventoried identity.

### Earlier capture and installation evidence

External Frida attachment was denied, including outside the sandbox and an
administrator-authorized check. The successful earlier capture route was the
internal OpenGate recorder. Jordan authorized installing the latest branch. The
first JOG callback exposed a routing stack overflow in build `2b3d990`; commit
`2628793` removes whole-queue aggregate reset temporaries. A 512 KiB worker-thread
fixture reproduced signal 10 before the repair and passes afterward with optimized
AddressSanitizer. Production arm64 callback stack allocation fell from 801,088 to
12,624 bytes. Corrected installation and live JOG down/up/native mode were verified;
Resolve remained open for the subsequent capture. This is scoped regression
acceptance, not acceptance of every mapping or the reported performance issue.

Retained artifacts: `build/speed-editor-live-capture-20261123/`. Resolve PID 82937,
session `3abe2eb5-c2c7-423f-9777-036cc8006d73`, Native profile, build `2628793`.
The internal recorder was explicitly armed twice and explicitly stopped; both
finished with zero raw errors, drops, copy failures, oversized reports and native
overflow. First trace: 3,575 raw / 9,174 native records. Second trace: 566 raw /
1,270 native records. Both cleanup reports have no retained leases or protection
repair pending. Registration wrappers retain the existing process-lifetime native
forwarding contract; no Frida scripts were loaded.

- CLOSE UP: physical press/release sequences, close double sequences and held-dial
  selector 307 / held kind 10 recorded. This does not supply the unavailable
  internal GUI transaction observation or fix mixed Native/custom double mapping.
- SPLIT/MOVE: key 47 releases and 290 native held-dial updates, held kind 19,
  recorded. The 30-second outcome sampler tracked a selected/linked pair whose
  start stayed 0 while end changed from 8,228 to 323 frames. Selection cleared.
  This is not a calibrated clip-translation result; changed target/split behavior
  must not be mistaken for a frame-per-wheel-unit scale.
- ROLL: key 11 press/releases and 488 native held-dial updates, held kind 3,
  recorded. Neighbor candidates show edit-boundary and source-frame changes.
  Jordan explicitly demonstrated and requires an edit operation that leaves the
  playhead stationary while held. Full-window API timecodes also changed between
  operations; post-trial wall/mach alignment found no complete API read wholly
  inside a sampled short hold. Thus stationary playhead is a user observation and
  required behavior, not independently proven by these non-atomic snapshots.
- AUDIO LEVEL, native target selection: outcome sampling began with no selected
  clips. One audio clip became selected and changed from +10 to -5 dB; another
  tracked audio clip remained at +4 dB. Raw key 44 and held kind 13 updates were
  recorded. Do not impose preselection as a prerequisite: Resolve chooses a native
  target when no clip is selected. The exact targeting rule remains unproven.
- AUDIO LEVEL, multiple selection: four audio clips on tracks A1/A2/A3 began at
  [0, 0, 15, 4] dB, were observed at [-6, -6, 9, -2], then
  [-13, -13, 2, -9], and finally [-5, -5, 10, -1] while still selected.
  These consistent snapshots demonstrate relative group adjustment, preserving
  different starting gains. Intermediate per-item reads are non-atomic. After
  selection cleared, only the third tracked clip changed further, ending at -4 dB.

This pass provides native input and bounded public-API outcome evidence. It does
not contain the Frida GUI BEGIN/UPDATE/END/CANCEL records described in the prepared
observer contract below. Do not claim that a callable native operation adapter,
latched mode, keyboard/trackpad mapping, vertical clip movement or universal
wheel-to-frame/dB transfer function is implemented or verified from this capture.
User-facing remapping must preserve native target selection, group-relative gain,
ROLL edit semantics, and release behavior rather than substitute playhead nudges.

## Prepared operation-observer design (Frida route not run)

Jordan requested capturing native SPLIT/MOVE, ROLL and AUDIO LEVEL as reusable
context-aware operations, alongside the existing CLOSE UP investigation. The
same native operation should eventually be assignable in the Speed Editor and
keyboard editors, controlled by a held button plus wheel, a held keyboard key plus
three/four-finger trackpad movement, or a latched mode. This requires native
BEGIN / UPDATE / END / CANCEL semantics, not simulated keyboard nudges. The intended
later features are horizontal clip movement, a separate clip-up/down-track mode,
and latched native operations that do not require holding a button. Retain the
measurements for future trackpad gesture input. This pass builds observation tools;
it does not implement or enable those modes or infer an equivalent trackpad scale.

## Observation contract

- Native profile, one Speed Editor, explicit current Resolve PID, user ready, and
  a disposable timeline. Do not attach or arm merely because files were built.
- Fifteen-minute input ceiling, with explicit record-budget/truncation reporting.
  Capture raw key reports for CLOSE UP=4, SPLIT/MOVE=47, ROLL=11, AUDIO LEVEL=44, and every
  wheel report from the selected device, including after release. Preserve flags,
  units, timestamps, direction changes, and before/after native held state.
- Native hold operation evidence distinguishes raw keys from logical operations:
  MOVE uses held kind 19 / BEGIN 366; ROLL kind 3 / BEGIN 298; AUDIO LEVEL
  kind 13 / BEGIN 362. All three use update 307 / END 306. These selectors are not frames or dB.
- Independently sample selected clips plus linked items through the documented
  Resolve 21.1.1 API. Record stable item IDs, start/end frame positions with
  subframe precision, track type/index, AudioVolume in dB, volume enable state,
  selected IDs, page, playhead timecode, source-frame ranges and timeline frame rate. Do not read names/media paths or
  alter selections, clips, volume, playback, pages, settings or projects.
- Outcome windows are 30 seconds by default, at up to 4 Hz, with a 45-second hard
  ceiling so the connector can return safely. Start a separate labeled window
  for each trial within the fifteen-minute input session. Gaps remain gaps.
- Public API snapshots are non-atomic, not a per-packet timing measurement.
  Capture each read span and preserve original samples. Input/output correlation
  does not prove a universal scaling law, acceleration curve, or latency.

## Operator sequence once the user is ready

1. Run the existing CLOSE UP lifecycle sequence separately. Its twelve-sample
   wheel limit remains suitable only for that bounded lifecycle check; do not
   use it as MOVE/audio calibration. Unload it before the measurement observer.
2. Load the guarded measurement observer and verify its `armed` record. A guard
   mismatch means stop, not bypass. Confirm current process, profile and device.
3. Select one clip with room to move on the disposable timeline. Start outcome
   sampling, wait five seconds for a quiet baseline, then hold SPLIT/MOVE and make small slow turns right, pause, left,
   pause, release. Wait after release to observe whether movement stops or commits.
   Retain unequal start/end deltas as possible trim/change evidence, not translation.
4. Repeat as separate labeled trials for faster turns and reversals; record page,
   snapping/zoom conditions, focused panel, and whether a boundary was reached.
   The public API provides page and selection, not verified native panel focus. Use measured wheel
   quantities, not guessed angular distance, when comparing trials.
5. Repeat with multiple selected/linked clips if needed. Their individual frame and
   track deltas must remain visible. A no-selection trial records no baseline targets
   rather than guessing the playhead clip. Stop any destructive/unexpected edit.
6. ROLL: position at a disposable edit and select a clip on either side. Start an
   outcome window with `target_policy="selected-neighbors"`, wait five seconds,
   then hold ROLL, turn
   slowly both directions, pause, release, and wait. The sampler includes immediate
   neighboring clip candidates on the same tracks; inspect both timeline boundaries
   and source-frame changes. If native edit selection exposes no selected clip,
   explicitly use `target_policy="playhead-neighbors"`; never silently substitute
   the playhead clip. These candidates do not prove the actual native target set.
7. AUDIO LEVEL: select an audio clip with headroom, start a new outcome window,
   wait five seconds, hold AUDIO LEVEL, turn slowly both ways with pauses, release, then repeat faster.
   Compare dB values, enabled state and each selected/linked clip independently.
   Do not assume that a missing AudioVolume value means 0 dB or that saturation is
   a different wheel scaling. No automatic level changes are performed by the tools.
8. Track movement is a distinct trial. Establish whether Jordan means an existing
   native gesture or a proposed new mode before prescribing an input. Measure
   track-index changes and simultaneous frame changes if that gesture is exercised.
   Native track-header movement commands are not interchangeable with moving clips.
9. For eventual latch behavior, observe release, selection change and page change
   as separate labeled lifecycle trials; do not derive a latch by replaying key-down
   or writing native held fields. Existing CLOSE UP cancellation evidence remains
   relevant but does not prove MOVE/audio transactions have equivalent cleanup.
10. On done/timeout/error unload the observer and close the owned Frida session,
   preserving cleanup status and full messages. Never terminate Resolve. Retain
   each outcome result and inspect coverage before requesting only missing trials.

## Files and responsibilities

`infrastructure/macos/speed-editor-observation/` contains preparation tools only:

- The input observer owns bounded guarded native input/held-state observation.
  It makes no native function calls, replacements, or native state writes.
  Interceptor entry listeners still patch executable instructions and add overhead.
- `operation-observer.js` owns observation of native GUI operation episodes,
  owner transaction/page state, native update quantities and cleanup requests.
  Its records describe observed native stages, not an input-agnostic callable API.
  It does not synthesize begin/end or translate native units to frame/dB values.
  UI callbacks are correlated with copied device state; this is not proof of an
  immutable physical-event origin through Resolve's asynchronous native queues.
  A delayed END for a different operation retains the actual active episode and
  records the requested operation separately instead of overwriting its provenance.
- `outcomes.py` owns read-only baseline target selection and bounded API snapshots.
  Importing it does nothing. For the Resolve connector, concatenate its source with
  `result = sample_outcomes(resolve, "move-slow", duration_s=30)` only when ready.
  For ROLL, pass `target_policy="selected-neighbors"` or the explicitly chosen
  `"playhead-neighbors"`. Baseline candidates are bounded to 8 tracks, at most
  256 items per scanned track, and 32 tracked items total. Source start/end frame
  positions and playhead timecode are included alongside timeline clip positions.
  The sampler retains at most 16 selected and 32 total tracked clips. It
  stops on project/timeline change, identity change, unreadable data or bounds.
- `analysis.py` owns offline endpoint comparisons and timestamp-window input
  summaries. Run `python3 analysis.py outcomes.json input-messages.json`. It
  separates flags and signed/absolute wheel units from measured frames, tracks
  and dB, retaining reversals and all original samples for subsequent analysis.
- `operations.py` summarizes stage coverage from retained operation records. It
  distinguishes begin callbacks from observed transaction creation, end requests
  from cleanup returns, and cleanup from proven cancellation. Missing stages or
  replaced transactions remain explicit, including episodes spanning sample windows.
- Offline tests use mocked objects and clocks. Passing them is not evidence of
  live Resolve API availability, native ABI acceptance or a measured response.

No second profile, input runtime, native executor, or settings owner was added.
The production helper and installed payload are unchanged by this capture pass.

## Evidence and unresolved work

The connected Resolve 21.1.1 scripting stubs/documentation were inspected on
November 22: Timeline.GetSelectedClips; TimelineItem.GetStart/GetEnd with subframe
precision; GetSourceStartFrame/GetSourceEndFrame; GetCurrentVideoItem;
GetCurrentTimecode; GetItemListInTrack; GetTrackTypeAndIndex; GetLinkedItems;
GetProperties; and
TimelineItemProperties.AudioVolume explicitly specified as −100..30 dB. These are
API contracts, not observations from Jordan's live timeline.

Exact-image static evidence lives in
`build/speed-editor-move-audio-evidence-20261122/` and
`build/speed-editor-audio-level-evidence-20261122/`. The MOVE Edit consumer receives
a candidate displacement after accumulation/clamping; that argument alone is not
the final clip position. AUDIO Edit/Cut share a volume consumer; its raw delta
is not labeled dB without correlation to the documented clip property.

Still requires live evidence: actual frame/dB response, speed dependence,
quantization, snapping and boundaries; selections and linked clips; release and
context cancellation; and any native gesture for vertical clip movement. A safe
latched BEGIN/UPDATE/END/CANCEL executor and future trackpad transfer function are
subsequent implementation work, not claimed complete by this capture package.

## Prepared artifact and verification

Prepared bundle: `build/speed-editor-move-audio-capture-20261122/observe-input.js`.
Rebuild with:

```sh
python3 infrastructure/macos/speed-editor-observation/prepare-input-observer.py --output build/speed-editor-move-audio-capture-20261122/observe-input.js
```

This command only reads/verifies the installed on-disk arm64 slice and writes the
local script; it never attaches or installs. On November 22, full slice SHA-256
`801848888e276e40cefcc89011155702ddf67bb6ecfccff4de60ff505685e2a9`, UUID
`423a147254b039ce9124697b0d504821`, and all fourteen selected code ranges matched.
The generated script rechecks the live UUID and all fourteen ranges before attaching
its first listener. The loaded process still must be selected explicitly.

Verification: 16 input JavaScript checks, 13 native-operation lifecycle checks,
five synthetic Mach-O validation tests, ten outcome tests and five offline
operation-coverage tests passed (49 total); generated JavaScript
syntax passed. The input record ceiling is 100,000, selected callback ceiling 60,000,
and time ceiling 900 seconds. Reaching any ceiling ends capture with explicit
truncation; a 15-minute ceiling is not a promise of 15 minutes of continuous high-rate
input. Partial exports and missing sequence records remain visible in analysis.
No live ABI, actual frame/dB response, or latched behavior is claimed by these tests.

Prepared connector payloads alongside the observer: `move-outcomes.py`,
`roll-outcomes.py`, `audio-outcomes.py`, and explicit `roll-playhead-outcomes.py`.
Each contains the complete read-only sampler and a 30-second trial invocation;
read the chosen file and pass its contents to Resolve's `run_script` only once the
user is ready. Python syntax was checked without executing the payloads.

The ordinary ROLL result 3 / UI operation 4 is observed. Alternate ROLL result 4 /
UI operation 14 is deliberately not mislabeled as ordinary ROLL; its raw button
and wheel reports remain recorded, but its GUI lifecycle is not decoded here.

Final responsibility review: code-image verification/bundle preparation, native
input observation, GUI operation observation, read-only timeline sampling, and
offline outcome/stage comparison have separate interfaces. The operation observer
uses the input adapter's existing listener, identity, time and stop/budget ports;
it does not introduce another capture session. Shared fake Frida setup moved from
the original test file into `mock-frida.js`, reused by input and operation tests.
No application production code or state writer changed.
Existing CLOSE UP lifecycle tooling is retained for its separate internal cleanup
question; it is not reused as a sampled or truncated calibration input source.
