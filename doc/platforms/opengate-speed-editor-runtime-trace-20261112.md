# Speed Editor runtime trace gate — 2026-11-12

The accepted combined UX installation remains `fef0ea6`, helper SHA-256
`c8eefa7d14e8cf0d489ebff56236cbeb60efd30fb579e4b084901253f84ed5f0`.
Jordan reports that contextual editing and persistence work. That is not physical
reassignment acceptance. This branch does not enable physical reassignment.

## Intended first physical assignment test

SMART INSRT: native Application `viewZoomSubZoomOut` (keyboard 1).
APPND: native Application `viewZoomSubZoomIn` (keyboard 2).
RIPL O/WR: latched wheel zoom mode. SCRL exits custom zoom into native Scroll.
Double press disabled on the first three. No synthetic keystrokes, firmware writes,
or native command approximations. These are acceptance targets, not current behavior.

## Implemented boundary

`SpeedEditorInputProbe` coordinates an explicit diagnostic capture only.
`SpeedEditorInputLease` validates the exact loaded ARM64 Resolve image, six
function bodies, and two original data slot pointers and owns hook admission/restoration. `NativePointerLease` owns aligned compare/exchange and reversible
page protections; it never patches executable pages. `MacSpeedEditorEvents` owns
bounded capture and unchanged forwarding. `NativeZoomCommandDispatch` resolves
existing native QAction objects for the two exact Application zoom identities;
the probe calls **inspect only**, never execute.

The shared cached image check moved out of `NativeKeyboardEditor::Detail` into
`MacNativeImageVerification::supportedImage`. Both the native keyboard factory and
command reader use it; the replaced keyboard-owned cache was removed. No profile
writer, duplicate assignment state, editor behavior, or Windows adapter changed.
`ControlService` only constructs the diagnostic coordinator.

The ARM64 entry shim captures original LR and x19–x28 before C++ changes them and
tail-forwards original enqueue arguments. The dial wrapper calls the original
payload exactly once. Every input remains native. It never removes/deletes a Qt
CallEvent to discard input: the native destructor itself executes the payload.

Hooks use exact data slots:

- Enqueue: `0x11d328220` → `0x1014869f4`.
- Queued dial: `0x11d2e9738` → `0x1009b956c`.

Addresses are unslid for image SHA-256
`801848888e276e40cefcc89011155702ddf67bb6ecfccff4de60ff505685e2a9`.
Six function hashes were rechecked against the saved ARM64 Mach-O's mapped segments.
Live region protection and actual host callback ordering remain unverified.

## Capture protocol and lifetime

Only after a candidate containing this probe is loaded, atomically write
`speed-editor-input-trace.json` in the control-launch directory (normally
`~/Library/Logs/OpenGate`). Request fields:

```
{"pid": CURRENT_PID, "session": "CURRENT_DIAGNOSTIC_SESSION", "operation": "start", "seconds": 60}
```

Both PID and session must match the running helper. A file left from an older
session cannot arm a later launch. No startup/environment flag silently arms it.
`operation: "stop"` disarms and restores owned pointers. Duration is 5–120 seconds;
capture stops at 512 samples or the timer deadline. Native handlers only write
bounded POD records, never Qt objects or diagnostic files. Observation adds bounded
copy/capture overhead; trace timestamps are not a native gesture-latency guarantee. GUI draining logs opaque
device/thread ordinals, native call origins, key/selector/phase and mode snapshots.
Raw pointer values and project content are not logged. Timebase is included.
Queued callback admission does not dereference a captured device before the original
native registration check; completion does not dereference it after dispatch.

One capture is admitted per Resolve launch; storage is never reused while a native
caller could still enter. The helper code is pinned for process lifetime before
installing pointers, because slot restoration alone does not prove quiescence.
Original targets stay valid for late callers, and disarmed callbacks forward.
Lease failure rolls back the other lease. Failed cleanup is retried a bounded
number of times, explicitly reported, and never treated as permission to unload.
Another interceptor's replacement is not overwritten.

## Verification ledger

- Pointer lease: 75 fixture checks pass, private Mach VM mappings only.
- Native enqueue/dial forwarding: 23 checks pass, including native-style indirect
  exception propagation, exact arguments, concurrency, overflow and disarm.
- Native zoom resolver: fixture passes; no Resolve command executed.
- Native command identity reader: fixture passes after cache extraction.
- Universal helper compiled with warnings as errors after the final adapter extraction.
- Request protocol fixture: 32 checks pass outside the sandbox, including malformed/
  stale/foreign/oversized requests, exact-image rejection, atomic request-file
  replacement and duplicate notifications. The sandbox run did not receive the
  file replacement notification; that failed run is not counted as a pass.
- No new installation, live native hook, physical button/dial test, merge to main,
  push, or publication in this pass. Windows runtime verification remains open.

## Required next evidence, not replaced by fixture passes

1. A freshly loaded candidate must retain the accepted combined color/tear-off/UX
   baseline. Verify its build and helper hash before arming.
2. Trace native first-three button down/up, double taps, holds, wheel, JOG/SHTL/SCRL.
   Verify native behavior remains unchanged and both owned pointers restore.
3. Establish source thread completion outside native locks, device/reconnect
   ownership, and native mode transition semantics. Logical release can also be
   synthesized by native duplicate-down handling; it is not proof of wire key-up.
4. Establish queue/tap/hold settlement and creation epochs before profile/mode
   switching. Callback-time current profile cannot reinterpret old wheel events.
5. Preserve enqueue's unrelated native activity bookkeeping before suppressing
   selected actions. Only then wire physical command execution and run the intended
   zoom acceptance test above, including release/mode/profile/context transitions.

## Workspace contract review

The numbered Native entry contract was reread. This change does not alter its
entry points: original menu/hotkey entry, native title dragging, vacancy reclaim,
flat Panels access, pinned bands, unsaved persistence and Native return stay on
existing paths. Their prior live gaps remain open; a diagnostic build or these
component fixtures do not establish the assembled contract's acceptance. No new
install should replace the combined accepted workspace payload with main-only code.
