# Internal native operation observation

## Build and installation

Clean source `ab41bd5` built for arm64 and x86_64 and was installed atomically.
Helper SHA-256: `c5271272e8d4bff8ab417962008210ae334818c3026435cfab20c5b6eebcfdb7`.
All 18 installed files match the staged hashes, strict bundle signature verifies,
and Workspace, SpeedEditorProfiles and Arrangements settings are unchanged.
The staged install/rollback fixture restored its baseline byte-for-byte.

Transaction: `/Library/Application Support/CineWaltz/OpenGate/Transactions/2C08671D-8676-4E54-B3AE-43367D794F96`.
Its `Restore Previous OpenGate.command` restores the working 2628793 checkpoint.
The older pre-test installation remains separately retained under transaction
F6F760CB-43DA-467C-B1E6-43140C796393. Source main was not merged or pushed.
Receipt: `build/speed-editor-operation-install-20261123/install-receipt.json`.

Resolve was left running; the new helper requires restart. No capture was armed
during this pass. Installed is not loaded or live accepted. New native callback
acceptance and subsequent callable native-operation implementation remain open.

This fills the GUI observation gap left by the successful November 23 physical
input and public-API outcome captures. Those measurements remain valid; no full
button tour is requested. This code observes native execution and does not enable
a callable MOVE, ROLL, AUDIO LEVEL or CLOSE UP executor.

## Boundaries and ownership

The existing PID/session-guarded Start/Stop request owns this source alongside
raw reports and native input events. It never arms on launch. The new source
leases four existing DATA function pointers only while explicitly capturing:

| Boundary | Unslid slot | Observed behavior |
| --- | --- | --- |
| Qt detector signal activation | `0x11d29bb30` | Before/after synchronous native slot effects, exact metaobject/sender/owner and GUI affinity required |
| Native stack command reader | `0x11d305af0` | Before/after a consumer selector window, exact caller and stack object required |
| Actual native queue pop | `0x11d328228` | Confirms the reader really fetched a selector/value; reader return value alone is insufficient |
| Consumer lock release | `0x11d2bb0a0` | Closes the last selector window before the normal consumer exit; other exits remain incomplete |

The reader returns one even when no receiver exists and the old event fields
remain untouched. The queue-pop boundary prevents those stale fields from
becoming invented observations. Empty queue selector zero does not open a window.
Each callback forwards its native call exactly once, preserving scalar returns
and exceptions. Callback code/state stay pinned for late calls. Partial lease
acquisition uses the same explicit restoration path as normal stop.

The initialized native owner is read without calling its lazy initializer.
An exact primary QObject vtable and GUI-thread affinity guard the lifetime token.
Post-call reads require the same living QObject and initialized owner. A missing
or replaced owner produces unavailable state, not evidence of successful cleanup.
No clip/transaction pointer is retained as an execution target or emitted to JSON.

Native detector windows include ROLL, MOVE, AUDIO LEVEL and CLOSE UP. CLOSE UP
ordinary selector 311 values 1/0 stay distinct from held BEGIN value 10; actual
UI kind 10 (Change Y Position) stays distinct from alternate kind 16 (Live Zoom).
Selector 307 is an update window; 306 is an end request. Their presence does not
prove an edit, commit, cancellation, or a usable external invocation contract.

Each source record has a capture index, beginning/ending mach ticks, snapshots,
window completion reason and owner continuity. Unknown exits, reentrancy,
exceptions, disarm, unread state and overflow remain explicit. Storage is bounded
to 32,768 records on the heap; GUI draining is bounded to 256 records per tick.
The unarmed path forwards without owner discovery or snapshots.
GUI snapshots include the native active value used by held cleanup. Existing
native input records now also include device held-owner identity separately from
held-operation kind, without changing their call-site or device lifetime rules.

## Clock and analysis

Start, Stop and Finished metadata include wall-clock samples bracketed by mach
ticks. Stop bounds admission; later file draining must not extend the recorded
interval. `native_trace.py` checks indices, counters, loss and clock consistency,
then correlates internal windows with the API outcome interval. Old traces with
no clock anchors remain explicitly unaligned; no timestamps are invented.

`analysis.py outcomes.json capture.jsonl` now accepts the internal trace as well
as the previous external-observer JSON format. Raw wheel units remain separate
from clip-frame/dB deltas. Operation summaries report observed windows, matching
end requests and transaction presence transitions; they never certify safe
execution or cancellation. Callback observation overhead means these captures
are not latency benchmarks.

## Verification and remaining live gate

Static anchors and code hashes are retained in
`build/speed-editor-operation-pointer-boundary-20261123/`, including findings and
ten assembly extracts. The retained arm64 image SHA-256 is
`801848888e276e40cefcc89011155702ddf67bb6ecfccff4de60ff505685e2a9`.
Loaded code ranges and expected pointer values must match before acquisition.

Core window pairing and the macOS forwarding fixture pass, including optimized
ASAN. The fixture covers exact forwarding, missing-reader receiver, empty queue,
normal/unknown unlock, native exception propagation, QObject destruction,
rearming and bounded loss. These are substituted original callbacks, not live
Resolve ABI acceptance. The real coordinator/file watcher passes rearm and
request-guard fixtures with macOS watcher access; the sandboxed watcher checks
failed to receive filesystem notifications and were rerun outside the sandbox.
Python outcome/operation/clock analysis tests pass, including missing indices,
clock jumps, old traces, mismatched end requests and owner disappearance.
Final counts: 34 assembled rearm checks, 10,041 request/storage checks, 27 native
event-forwarding checks and 32 Python tests, all passing. Native forwarding,
observer and coordinator checks used optimized ASAN. The updated CLI was also
run against the retained MOVE repeat: both +973-frame translations remain
reported, while missing historical clock anchors are explicitly unaligned.

The new native pointer seams still require installed live acceptance. No new
capture has been armed, no project mutated, and no native executor advertised.
The next live observation can collect the missing GUI lifecycle during the same
ordinary operations already demonstrated; it does not require rediscovering all
physical button identities. Native/custom mixed gestures and callable held or
latched operations remain blocked on that lifecycle evidence and implementation.

## Responsibility review

- `SpeedEditorOperationWindows` pairs windows; it performs no native reads/calls.
- `speededitoroperationreader.h` owns exact native identity and lifetime-safe reads.
- `speededitoroperationobservation.h` owns callback observation and bounded storage.
- `SpeedEditorOperationLease` owns admission/restoration of existing DATA pointers.
- `SpeedEditorInputProbe` coordinates Start/Stop and serializes all three sources.
- `native_trace.py` owns offline internal-trace completeness and clock projection;
  the existing analysis entry point reuses it alongside outcome analysis.

The unavailable external-attachment route is not retried. There is no second
capture coordinator, profile writer, command executor or native state owner.
Native entry, panel layout, ordinary-launch hotkeys and the command submenu are
unchanged. Windows physical observation remains unavailable/unverified.
