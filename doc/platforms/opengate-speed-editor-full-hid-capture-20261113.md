# Complete physical Speed Editor report capture

The temporary `speed-editor-hid-capture` executable opens its own nonexclusive
IOHID client in a separate process. It observes exact vendor/product
`0x1edb / 0xda0e` only. It never sends an output/feature report, seizes the device,
changes firmware, replaces Resolve's callback, or installs a daemon. A separate
process avoids sharing the native application's IOHIDDevice callback object.

The local macOS SDK `IOHIDManager.h` explicitly describes the
`kIOHIDOptionsTypeSeizeDevice` flag as the exclusive-open option. This helper passes
`kIOHIDOptionsTypeNone` to both manager and device opens. Its manager uses
`kIOHIDManagerOptionIndependentDevices`: each matched device is opened explicitly,
registered with a private input buffer, and scheduled on the helper's runloop.
That supplies an actual per-device open result before printing `ready`.

Production module responsibilities:

- `src/core/speededitorhidreports.h` decodes complete input packet structures and
  tracks each device's pressed-set differences. It knows no command assignments,
  profiles, native interception, timing thresholds, or UI.
- `infrastructure/macos/speed-editor-hid-capture.cpp` owns the temporary macOS HID
  client lifecycle and JSONL recording. It is not linked into Resolve.
- The existing native capture remains responsible for native queue/dispatch
  observations; it is correlated by the shared `mach_absolute_time` clock.

## Format evidence

Retained binary evidence is the same guarded Resolve arm64 image documented in
`opengate-speed-editor-native-trace-20261111.md` and
`opengate-speed-editor-signal-boundary-20261113.md`.

- Report handler `0x1009b2b8c` reads a report identifier byte at each packet offset.
- Report 4 has six little-endian uint16 raw key slots (13 bytes including ID).
  Parser call `0x1009b2e14` passes six slots to `0x1009a6f68`; handler advances
  packet offset by 13 at `0x1009b2f40`. All nonzero raw IDs are retained, without
  restricting them to command-queue-visible keys or the current six-key runtime.
- Report 3 is seven bytes: ID, flags, signed int32 movement, final counter byte.
  Parser `0x1009a6e98` reads flags bits 0/1, signed movement scaled by 4096, and the
  final byte. The helper retains full flags and raw movement units as well.
- Report 10 is five bytes and remains an auxiliary packet; no native behavior is
  inferred from it.
- Unknown and truncated packets remain in the raw recording and are marked as
  such. They never mutate pressed state or silently masquerade as neutral input.

The first pressed-set observation is explicitly marked `baseline`. A button
already held when capture begins must not be mistaken for a newly observed full
press/release sequence. Device removal records held state separately rather than
inventing physical release packets.

## Running and acceptance

Build/test: `bash infrastructure/macos/test-speed-editor-hid-capture.sh`.
Run: `build/macos/speed-editor-hid-capture --seconds 900 --output ABSOLUTE.jsonl`
with optional `--stop-file ABSOLUTE.stop`. Output uses exclusive file creation.
SIGINT, SIGTERM, the stop file, a write error, or the duration ends this temporary
process. Device callbacks, buffers and connections are closed before exit.

Stdout prints `waiting-for-device`, `ready`, and `stopped`; stderr explicitly
reports failed opens, callback errors and no captured reports. An absent device
or zero-report recording is not a successful hardware test. `ready` proves a
matched device opened and its callback was registered, not that a physical input
has yet arrived. The first known button press must confirm delivery before the
full ordered test. Resolve's native profile is required for the companion native
behavior capture. Both connections operating concurrently still require live
acceptance; offline SDK/code evidence cannot establish OS permission or current
hardware availability.

Every recorded report includes exact raw bytes, report ID/type, device registry
ID and Mach ticks. Button packets include the complete pressed set and changes;
dial packets include flags, signed units, scaled movement and counter. Dial-only
traffic has its own million-report budget; reaching it does not drop any packet
containing button data. Dropped dial count, errors, report totals and write status
are explicit in the final summary. This is physical telemetry, not a claim that
all native gesture actions or command contexts have been identified.

The isolated fixture verifies all 65,535 nonzero raw key values, simultaneous-key
normalization, baseline/hold/release differences, signed dial movement, compound
packets, truncated/unknown packets and empty input. It performs no hardware open.
The executable compiles with system IOKit/CoreFoundation only; no Qt dependency.

## Five-second connection check

A read-only connection check found registry device `4294972275`. Inside the
execution sandbox, device open returned `0xe00002e2` (`kIOReturnNotPermitted`) and
never printed ready. Repeating the same nonexclusive check outside that sandbox
opened the device, registered its callback, printed `ready devices=1`, and closed
cleanly after five seconds with zero errors. No user gesture was requested, so
zero reports were recorded and the helper correctly returned the distinct
no-input exit status 4. This proves device connection readiness only; the
first physical press still must verify delivery alongside Resolve.

Artifacts:
`/private/tmp/opengate-hid-readiness-1794538345190.jsonl` (sandbox denial) and
`/private/tmp/opengate-hid-readiness-unsandboxed-1794538369201.jsonl` (open/close
success). The actual fifteen-minute launch needs unsandboxed execution of this
read-only helper; no macOS permission denial was observed in the second check.


## Corrected capture while Resolve owns the device

The successful standalone readiness check did not establish coexistence. With
Resolve running, the same nonexclusive second-client open returned
`0xe00002c5` (`kIOReturnExclusiveAccess`). The external helper is therefore not the
full native-behavior capture path. Resolve's manager run method calls
`IOHIDManagerOpen(manager, 1)` at `0x1009b6c58`, and later unconditionally calls
`IOHIDManagerOpen(manager, 0)` at `0x1009b6d1c`. It does not branch on a failed seize
attempt to establish an explicit shared-open fallback. No exclusive flag is
changed. Previously failed DYLD startup insertion is not repeated.

The corrected probe waits for a **new registration by Resolve**, caused by a USB
reconnection after arming. `SpeedEditorReportLease` leases only Resolve's existing
`IOHIDDeviceRegisterInputReportCallback` import slot at `0x11d293790`. It substitutes
a passive callback only when every argument matches the recovered native call:

- Return address `0x1009afb94`, callback `0x1009b7a84`.
- Native context vptr `0x11d2e94e8`; vendor/product `0x1edb / 0xda0e`; not closing.
- HID argument equals native context `+0x318`.
- Buffer argument equals context `+0x320`, size exactly 128.

The original registration function is called exactly once with unchanged device,
buffer, size and context. The passive callback copies at most 128 bytes and calls
the native callback exactly once with every original argument, including errors.
It does not re-register an already active device, take over the HID connection,
send feature/output reports or alter native authentication.

Registration method `0x1009afb5c` and callback `0x1009b7a84` are hash guarded, as is
the exact import stub `0x108526144`, in addition to the existing full binary identity
verification. Added-device code constructs the object at `0x1009b5650`; constructor
`0x1009af3fc` installs the derived vptr and HID/vendor/product fields before the
registration virtual slot `+0x48` is invoked at `0x1009b56ac`.

`MacSpeedEditorReports` owns only raw recording. Its reusable bounded rings reserve
8192 reports for button/unknown/error packets and 32768 for dial-only traffic.
Native callbacks allocate no memory and never wait for the GUI reader; overrun,
copy failure and oversized reports are explicit counters. Parsing, device ordinals,
and JSON serialization occur during GUI drain. Atomic in-flight writer accounting
and an armed recheck prevent late records from being omitted by final drain.
Registration count and actual report callback count are separate readiness signals.

Stopping disarms recording and restores only the owned import pointer. Callback
code and raw state remain process-pinned because native device objects may already
hold the forwarding callback. Those callbacks transparently forward until native
disconnection/destruction. No blind callback restoration is attempted.

`test-speed-editor-native-reports.sh` uses synthetic contexts and native-function
stubs, without opening hardware or installing hooks. It verifies exact registration
matching, argument preservation, callback forwarding before/after stop, ring reuse,
concurrent producers, wheel flood reservation, bounded malformed input handling,
and final drain racing with disarm. Actual registration and physical report delivery
remain live acceptance steps after installation and USB reconnection.
