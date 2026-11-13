# Native Speed Editor runtime interception boundaries — 2026-11-12

Offline analysis only. No installation, runtime mutation, callback replacement, hardware test, firmware write or live acceptance occurred in this pass. Addresses are unslid for Resolve.arm64 SHA-256 `801848888e276e40cefcc89011155702ddf67bb6ecfccff4de60ff505685e2a9`, UUID `423A1472-54B0-39CE-9124-697B0D504821`.

## Smallest credible no-text-patch design

1. Preserve the original native IOHID report callback in full, inside a nested thread-local provenance scope identifying an admitted native device and lease generation.
2. Interpose the exact SyManager class enqueue slot. Consume only verified custom key selector/phase calls made inside that physical scope, or ordinary dial selector 557 made inside the exact native queued-dial scope. Forward all other calls unchanged. Release ownership belongs to the accepted down edge, not the currently selected profile.
3. Interpose the exact dial payload class operator slot. This preserves the native queued callback, registry check, locks, gates, mode scaling and bookkeeping, while supplying provenance around its downstream enqueue. The wrapper must call the original once; it is not a replacement for the main native dial handler.
4. Establish creation-time epoch admission through a proven queue barrier, or stamp the exact dial CallEvent at the native image's postEvent import. A callback-time-only generation cannot distinguish old queued input from new input. Drain native tap/hold detector ownership before changing profile admission.

The global exact-slot design avoids changing borrowed SyManager/device object vptrs and covers dial events destroyed without ordinary event-filter delivery. It is a viable implementation candidate, not an established safe runtime hook. It requires exact loaded image and pointer guards, runtime page protection validation, atomic owned-pointer exchange/restore, an in-flight lifetime policy, and a pinned adapter while native code can still call it. Restore only when the slot still equals our pointer; another interceptor must not be overwritten. C++ callbacks must not unwind through native frames.

## Exact class slots and ABI evidence

| Boundary | Slot / original | Observed inputs and extent |
| --- | --- | --- |
| Dial payload operator() | `0x11d2e9738` → `0x1009b956c` | x0 = payload; double +8, byte +0x10, native-device pointer +0x18. No useful return contract. Payload vptr `0x11d2e9708`, nine callable entries through `0x11d2e9748`; RTTI at vptr−8; typeinfo starts `0x11d2e9750`. |
| SyManager enqueue | `0x11d328220` → `0x1014869f4` | x0 = this, w1 = selector, w2 = value, w3 = coalesce. No useful return contract. vptr `0x11d3281d0`, twelve slots through `0x11d328228`; typeinfo `0x11d328230`, name `9SyManager`. |
| Native postEvent import | `0x11d29bee8` → loaded Qt symbol | `_ZN16QCoreApplication9postEventEP7QObjectP6QEventi`; native stub `0x10852ac98`. x0 receiver, x1 event, w2 priority. Report-handler call at `0x1009b2ce8`, qApp receiver and priority 0. |

The vtables occupy `__DATA_CONST,__const`; postEvent slot occupies `__DATA_CONST,__got`. Mach-O segment `__DATA_CONST` is `0x11d290000..0x11d6c0000`, maxprot/initprot 3/3. These header flags do not establish actual dyld runtime protection; DATA_CONST may be read-only after fixups. Verify actual region/max protection, COW behavior and original pointer value. Observed indirect calls use ordinary ARM64 BLR; this does not authorize another image/architecture.

Bounded ADRP+ADD reference scan found the dial payload vtable instantiated only in report handler `0x1009b2b8c` and std::function clone functions `0x1009b9504`/`0x1009b9544`. Both clone functions copy exactly the captured 24 bytes after the vptr. This supports one dial-lambda class, but is not an exhaustive proof against indirect constructors or aliases. Original callback rechecks registration and must still run for unowned devices.

## HID callback lease and manager lifecycle

`0x1009afb5c` registers `IOHIDDeviceRegisterInputReportCallback(device+0x318, device+0x320, 128, 0x1009b7a84, device)`. The first argument is the IOHIDDeviceRef loaded from +0x318. The callback at `0x1009b7a84` moves incoming report x5 into x1 and length x6 into x2, then tail-calls `0x1009b2b8c`, retaining context x0. Forward the exact original callback arguments and every report; report 3/4 can coexist and the original handler performs active-device arbitration before parsing. Do not skip the whole report handler to replace dial dispatch.

Native manager run function `0x1009b6bbc` stores CFRunLoopGetCurrent at manager+0xa8 under manager+0x38 lock, schedules IOHIDManager on that run loop in default mode, installs added callback `0x1009b9480`→`0x1009b547c` and removed callback `0x1009b9488`→`0x1009b65d0`, then runs the loop. Its IOHIDManagerRef is local x21, not a recovered persistent manager field. The loop pointer is cleared on exit. The thread is not statically established as the GUI thread.

Under manager+0x38 lock: registry first node +0x88, root/sentinel +0x90, count +0x98; node left +0, right +8, parent +0x10, IOHIDDeviceRef key +0x20, native-device value +0x28. Active device is manager+0xa0. Native getter `0x1009b04f4` can construct the manager; an observer should use verified initialized state rather than cause native initialization accidentally.

A bounded candidate is CFRunLoopPerformBlock on the retained, verified native HID run loop, followed by wakeup. In the block, enumerate/revalidate under the native manager lock, verify device vptr, IOHIDRef, closing state and original buffer identity, then register wrapper. Original add/remove/report callbacks are serialized on that loop in the recovered path. Exact runtime scheduling still needs observation. A GUI thread must not retain a raw borrowed device as a permanent object.

Add registers the input callback before the object enters the registry. Removal unlinks/frees its registry node, clears active device if matching, then virtual-deletes the device while holding the manager lock. Destructor `0x1009af768` resets native vptr, sets closing byte +0x288, waits active operations +0x2d8 to zero, closes the HID device, clears +0x318 and destroys the base. Do not restore a callback through a cached device after removal. Reconnect needs a proven reconciliation/removal policy; initial events before a wrapper is installed must retain Native ownership and custom admission must wait for neutral state. IOHID exposes no callback getter in the inspected API, so third-party callback ownership cannot be inferred.

## SyManager receiver and provenance

Native physical handlers obtain their current receiver through:

```
contextManager = 0x102ad26f8();
context = 0x102ad8600(contextManager, 1, 1);
siteManager = 0x102b0bcb0();
receiver = 0x102b0e800(siteManager, context);
```

`0x102b0e800` resolves a 1-based context index using `0x102ada854` and bounds-checks the SiteManager vector begin/end +0xa0/+0xa8 before returning begin[index−1]. There is no observed retention or lock around lookup. Thus no stable global SyManager pointer is proved. A global enqueue slot wrapper already receives the current live this pointer from the native caller and can validate class identity while using physical TLS; it need not cache the receiver. Record receiver identity if required for a transaction, but do not dereference it later after context teardown.

Exact native enqueue return addresses can strengthen provenance:

- Physical press: call `0x1009b3998`, return `0x1009b399c`; selector 308/309/310, value 1 for the three target keys.
- Physical release: call `0x1009b0e44`, return `0x1009b0e48`; corresponding selector, value 0.
- Ordinary dial: call `0x1009b0bd0`, return `0x1009b0bd4`; selector 557, coalesce 1.
- Held dial: return `0x1009b0c08`, selector 307; preserve Native.
- Shuttle: return `0x1009b0c74`, selector 598; preserve Native.
- Mode setter's stop-related 605: return `0x1009b22d0`; occurs before mode commit and is not proof of successful SCRL/JOG transition.

A selector-only filter is insufficient. TLS must be nested/reentrant and keyed to an admitted verified device; a raw selector can originate elsewhere. Run custom GUI commands only after exiting native locks, using copied stable identities and current context checks.

Enqueue itself locks receiver+0x158, writes zero to `0x1011e8c8c()` result+0x55e8, then mutates/coalesces its queue (head +0x288, tail +0x290, count +0x298). Suppressing a call skips that activity write as well as queue insertion. Its semantics remain unknown; do not claim all native side effects are preserved merely because the original report handler ran.

## CallEvent destruction and epochs

The native report handler creates a 56-byte CallEvent, vptr `0x11d2e96d0`, QEvent type 0, holding the 32-byte dial std::function heap payload at event+0x30, and posts it to qApp at priority 0. Payload layout is vptr, double, flag/padding, device pointer. The queued callback `0x1009b956c` checks registry membership under manager+0x38, unlocks, and tail-calls `0x1009b06bc(device, double, byte)` when registered.

Critically, CallEvent destructors `0x1009b7e1c` and `0x1009b7e98` invoke payload virtual +0x30, THEN destroy/free it via +0x20/+0x28. Deleting or removing the event executes native work. An event filter that invokes the payload and consumes the event executes it twice. An event-filter-only wrapper can miss shutdown deletion. The exact payload-class operator slot wrapper covers both ordinary and destructor-only execution, but cannot recover its creation generation from the 32-byte payload.

A direct copied-POD call to `0x1009b956c` is ABI-compatible with the recovered reads, but does not solve safe replacement of original scheduling. Replacing only a verified postEvent call under report TLS can preserve original report arbitration and substitute or stamp that exact event. Hooking postEvent globally without receiver, event-vptr, payload-vptr and provenance checks is too broad. Never simply delete the original event to discard it: its destructor executes the original operation.

Alternative barrier inference: equal-priority Qt posted events are FIFO. A mode/profile admission change serialized on the HID loop can mark transition pending and post a priority-0 GUI barrier after the original report returns. Suppress ordinary 557 during transition; commit new admission only after that barrier. This can drain/drop pre-transition dial reports without a creation stamp, but needs actual proof for nested event loops, event removal/shutdown, concurrent producers, mixed report records, and the separate SyManager queue. Old queued deltas must not be reinterpreted merely from the new current mode.

## Remaining live proof and acceptance gates

- Actual device kind, HID transport, report thread/runloop and input callback ordering; wrapper install/reconnect/remove/restore without stale references.
- Exact loaded-image slot values, runtime page protection/COW availability, compare-exchange ownership and teardown quiescence. No available repository mechanism currently proves arbitrary global DATA_CONST hooking; the native keyboard editor only shadows a newly owned dialog's vtable during initialization.
- Native/custom down/up pairing, no duplicate native selector, zero custom leakage on unowned devices, context transition and command execution outside locks.
- No outstanding native held gesture, delayed single/double timer, SyManager action or old dial event when admission changes. Physical neutral alone is insufficient. Native timeout configuration and callback settlement must be observed; do not substitute a guessed fixed delay.
- Custom RIPL entry may request native JOG mode 1 for wire response, then intercept only ordinary 557; native SCRL becomes a genuine 1→3 transition. Verify mode commit, native holds, same-JOG fractional remainder and active-device arbitration. Mode setter success cannot be inferred from selector 605.
- Restart/profile switching acceptance and visible timeline response remain separate from compilation and fixture results.

Evidence files in this directory: `report-handler.asm`, `queued-dial-callback.asm`, `sy-manager-dispatch.asm`, `dispatcher-find.asm`, `dispatcher-owner.asm`, `hook-register-report.asm`, `hook-manager-runloop.asm`, `hook-device-add.asm`, `hook-device-remove.asm`, `hook-device-dtor.asm`, `hook-callevent-dtor.asm`, `hook-callevent-delete.asm`, `hook-dial-payload-clone-heap.asm`, `hook-dial-payload-clone-inplace.asm`, `rebased-pointers.json`, `indirect-symbols.txt`, `index.json`. Existing repository ownership note contains the main dial and mode setter analysis.

## Bounded alternative: enqueue-entry ARM64 provenance shim

A standalone assembly/naked thunk at the exact SyManager class slot can capture the original LR and callee-saved registers before entering C++. This avoids IOHID callback replacement for the first-three gated native logical edges. Never read these registers in ordinary C++ after a compiler prologue and assume they still belong to the caller. Preserve x19–x29, ABI-required SIMD state, stack alignment and original enqueue arguments; observational forwarding must call the original exactly once. A bounded first live candidate can log snapshots and forward every event Native, with no custom suppression or mode writes.

| Original LR at enqueue entry | Device register | Key/mode register | Meaning |
| --- | --- | --- | --- |
| `0x1009b399c` | x19 | w21 logical key; w22 selector | Common native press, w2=1, w3=0. Exact custom candidates keys1/2/3 with selectors308/309/310. |
| `0x1009b0e48` | x20 | w21 logical key; w22 selector | Common native release, w2=0, w3=0. |
| `0x1009b0bd4` | x21 | no physical key | Ordinary dial557, w3=1. Native payload-wrapper TLS can additionally establish queue callback/device provenance. |
| `0x1009b0c08` | x21 | no physical key | Held-operation dial307, preserve Native. |
| `0x1009b0c74` | x21 | no physical key | Shuttle598, preserve Native. |
| `0x1009b22d0` | x19 | w20 requested mode | Stop-related605 from setter before mode commit; optional path, not a complete SCRL/mode observer. |

Press sets x19=this at `0x1009b30fc`, w21=translated key at `0x1009b3164`, and preserves them to the common call. Release sets x20=this at `0x1009b0d80`, w21=translated key at `0x1009b0db0`. First-three selector cases are documented in the repository ownership note. Mode setter is invoked by the press handler at `0x1009b3954` (common mode case, including mode3 SCRL) and `0x1009b36d8` (conditional mode1). These direct calls do not themselves pass through the enqueue hook.

Limitations of this smaller boundary:

- It sees accepted logical dispatch, not every physical report. Native duplicate-down handling can call release internally through the same release callsite; treat that as the native logical ownership boundary, not proof of a wire key-up.
- Special/mode keys and native-gated input may never reach the common enqueue. Thus the snapshot stream cannot by itself establish that all physical keys are neutral, observe every SCRL transition or replace reconnect/device lifecycle evidence.
- Original enqueue returns while the physical caller still holds the native device lock. Posting a GUI closure from a non-GUI source thread does not prove it runs after unlock. For custom actions, a source CFRunLoop block scheduled after the current native callback, then GUI delivery, is a candidate completion boundary; verify the observed thread actually runs that loop and never wait synchronously across these locks. The observation-only candidate need not solve command execution yet.
- Global class-slot plus caller-register capture removes the need for a stable borrowed receiver and gives current native device provenance, but does not remove creation epochs, native queue/timer settlement, admission identity, teardown or exact-image guards.
