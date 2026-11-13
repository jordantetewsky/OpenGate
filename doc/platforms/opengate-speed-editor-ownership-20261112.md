# Speed Editor event ownership investigation — November 12

## Requested first hardware experience

- SMART INSRT performs the command currently assigned to keyboard 1 for timeline zoom.
- APPND performs the command currently assigned to keyboard 2 for timeline zoom.
- RIPL O/WR selects a persistent timeline-zoom wheel mode.
- SCRL leaves that custom mode and restores native timeline navigation.
- Double press is explicitly disabled on SMART INSRT and APPND. RIPL O/WR in
  mode behavior has no independent double-press/hold action.
- Native/custom profile changes work in the running session, with complete release
  handling and no native/custom double execution. No firmware changes.

This note establishes candidate boundaries and known hazards from static code.
It does not establish that a hook is installed, safe in the running process, or
live-accepted. The currently installed keyboard preset must supply the actual
command identities; key labels 1/2 are not permanent command identities.

## Artifact and method

Existing evidence directory: `/private/tmp/opengate-speed-editor-trace/`.
Thin Resolve ARM64 SHA-256:
`801848888e276e40cefcc89011155702ddf67bb6ecfccff4de60ff505685e2a9`.
Unslid addresses refer only to that image. Reviewed existing LLVM disassembly,
decoded the press/release jump tables, and boundedly disassembled the SCRL
device/debug predicate. No live attach, device input, installation or user
settings changes occurred. The native timing companion is
[the native trace](opengate-speed-editor-native-trace-20261111.md).

## What must remain native bookkeeping

Report handler `0x1009b2b8c` parses report 4's six raw keys, maintains a per-device
previous-report set, computes changed keys and calls decoded press/release.
It also arbitrates the active device: another device with held keys or a native
held operation blocks switching the active device (`0x1009b2bc0–0x1009b2bf4`).
Report history is distinct from the device's accepted logical pressed-key tree.

Press `0x1009b30e0` performs application gates, periodic device activity work,
logical-key translation, lock acquisition and existing chord checks before its
action switch. An already present logical key causes a native release call
before continuing (`0x1009b32b8–0x1009b32d8`). After dispatch, the handler inserts
the key into the device tree rooted at +0x80, with first node at +0x78 and count
at +0x88 (`0x1009b399c–0x1009b3a20`), then releases the lock.

Release `0x1009b0d64` requires that logical key to exist in the tree. It may end
a native held operation, dispatches the key's release, removes the tree entry
and decrements +0x88 (`0x1009b0fa0–0x1009b0fc8`). Held-operation end clears owner
+0xa4 and dispatches 306 with the old operation kind; clearing +0xa0 is within
the receiver-found branch. A replacement must not assume every failure path
clears all native state.

Therefore, skipping an entire handler or calling only its action loses meaningful
bookkeeping. Conversely, retaining custom keys in the native tree is observable:
ordinary wheel dispatch checks +0x88 and skips navigation while any accepted key
is down (`0x1009b0b98–0x1009b0b9c`). Native chord filtering also sees those keys.
Any first implementation retaining that tree must test those interactions and
must not claim independent held modifiers yet.

## Exact first-three-key action boundaries

The translated IDs equal raw IDs 1, 2 and 3 in the inspected initializer. The
press jump table is at `0x1085c317a`; release table at `0x1085c3120`.

| Key | Press case | Release case | Native selector |
| --- | --- | --- | --- |
| SMART INSRT / 1 | `0x1009b3960`, w22 already 308 | `0x1009b0f80` | 308 |
| APPND / 2 | `0x1009b3574` | `0x1009b1064` | 309 |
| RIPL O/WR / 3 | `0x1009b3748` | `0x1009b10e0` | 310 |

All three use the common receiver call at `0x1009b3998` with argument 1 on
press and `0x1009b0e44` with argument 0 on release. Their switch cases do not
call the native held-mode helper. Native gesture interpretation occurs downstream
after queueing, so suppressing both paired selector emissions before enqueueing
can prevent native single/double/hold actions for a completely custom-owned key.
Suppressing only the first press while forwarding its release is not an ownership
model. Allowing a native double-press detector to also see the custom press is
not equivalent to explicitly disabling double press.

The narrow candidate is a scoped physical-event context around the original
press/release call, with interception of only the expected receiver dispatch for
that device/key/phase. Let the original handler complete its gates, tree updates
and lock release. Capture the custom intent at that dispatch; deliver GUI work
after native locks are released. No command should execute if native gating
prevented that action boundary from being reached unless a separately reviewed
policy explicitly replaces those gates.

SyManager's enqueue method `0x1014869f4` is a candidate observation/filter point,
but **selector-only filtering there is insufficient**: its arguments carry a
selector/value/coalescing flag, not physical device identity. Other callers may
use the same selector. Require verified receiver identity and scoped provenance
from the decoded physical path, including nesting/reentrancy and thread behavior.
The enqueue method also changes native activity state before queue insertion;
bypassing it is not literally side-effect-free. No existing safe interception
mechanism or runtime provenance has been verified in this investigation.

## Dial ownership and native return

Queued dial callback `0x1009b956c` verifies the captured device is still in the
manager's device list before calling `0x1009b06bc`. Preserve that lifetime check.
The main dial handler performs application gates, device activity, locking,
report-mode compatibility and native context/held-state checks. It produces:

- 557 for ordinary navigation, with coalescing flag 1;
- 307 for an active held operation, with flag 0;
- 598 for the Shuttle response, with flag 0;
- 605 in a stop-related branch.

The ordinary/held delta path accumulates a scaled fractional remainder at +0x98
and subtracts issued integral movement (`0x1009b0b64–0x1009b0b90`). Mode 1 has
additional page/context-dependent behavior; a blanket assertion that every native
Jog result equals one frame would be wrong. A custom zoom step also needs a
separately established movement threshold. Reusing this processing does not
prove equal response for zoom, markers or edits.

A scoped 557 replacement while the device is in native Jog mode is a candidate
for retaining native processing. It must not consume 307 from a native held
operation or discard 598/605 indiscriminately. Whole-dial-handler suppression
would skip activity, gates and fractional state; installing a second HID reader
would not itself stop Resolve's native handling. Neither is established as a
safe shortcut. Profile changes and wheel-mode changes must also invalidate or
drain prior queued dial events; the existing native queued payload has a device
pointer, delta and report flag, but no custom profile generation.

SCRL logical key 30 enters `0x1009b36ec`. Predicate `0x1009b0240` is true for
`Local.Debug.SimulateReplayEditor` or vendor/product 0x1edb/0xda11; that branch
emits paired selector 380. Otherwise SCRL calls mode setter `0x1009b2240` with
mode 3 and its release has no mode command. This predicate was decoded from the
same image; the connected device/debug values have not been observed here.

The mode setter is important to restoration:

- A non-Jog request is rejected while native held-operation +0xa0 is nonzero.
- Requesting mode 3 when already in mode 3 toggles +0xc0 and returns; it does
  not perform the ordinary reset path.
- A successful different-mode change resets controller state, invokes the
  device's mode operation, clears remainder +0x98, updates +0x90/+0xc0 and LEDs.

Clearing only OpenGate's custom-mode flag cannot guarantee the requested SCRL
return. Native mode selection must actually succeed and stale custom wheel work
must stop before navigation resumes. Do not directly write those internal fields
or fake a firmware/configuration transaction. This requires live evidence for
the ordinary native mode transition, including held-key and repeated-SCRL cases.

### Bounded candidate: native Jog underneath custom zoom

For the requested RIPL mode only, deliberately selecting native mode 1 first is
a plausible way to use native Jog report compatibility and delta processing,
then replace only the ordinary 557 navigation dispatch with the assigned zoom
pair. It also makes a subsequent ordinary SCRL press a real 1-to-3 transition,
avoiding SCRL's already-in-3 toggle. The switch handles modes 1 and 3 with the
same device virtual operation argument (only mode 2 passes true), so this does
not require inventing a wire protocol. It is not yet a verified callable adapter.

Four conditions prevent calling this proven:

1. The native mode operation can fail. Verify successful mode-1 state before
   claiming custom mode active; unsupported devices or failure retain native.
2. Entering custom zoom while already in mode 1 takes the setter's early return,
   so it does **not** reset native remainder +0x98. A residual fraction from prior
   native navigation must not become an unexplained initial zoom step. Establish
   a verified reset boundary or account for that transition without raw writes.
3. Mode 1 is permitted even while a native held operation exists. This is not
   permission to steal its wheel: +0xa0 nonzero dispatches 307 and belongs to the
   active native hold. Defer custom activation, or explicitly suspend it until
   the matching native release/306 cleanup completes. Do not manufacture a key-up
   to cancel another held key. A SCRL request during that hold is rejected by
   the native setter; any deferred return must retain that user intent and must
   not claim success before mode 3 is actually selected.
4. Dial events queued before entering/exiting custom mode carry no mode epoch.
   The registration check rejects a removed device, but does not reject an old
   report for a still-registered device. Native and custom event admission/order
   must be observed and a boundary established before this design is enabled.

The first sample should remain restricted to keys 1/2/3 plus ordinary native
SCRL, with no arbitrary modifier/hold interpreter introduced by this experiment.

## Handover without restart

The following are implementation requirements inferred from the native paths,
not completed runtime tests:

1. Latch an owner and profile generation at each physical down. Its matching up
   completes that owner's lifecycle even if the selected profile changes.
2. A native-owned down must retain its native release; a custom-owned down must
   not gain a native release-only action after switching to Native. Original
   pressed-state cleanup still has to complete.
3. Cancel custom timers/repeats and wheel remainder on focus loss, disconnect,
   profile/mode change and shutdown. Reconnect must not reuse a stale device
   address as proof of identity.
4. Already enqueued native selectors and pending native detector timers are not
   removed by changing a profile flag. Establish a serialized handover/drain or
   verified cancellation; do not erase unrelated native queue entries.
5. The UI thread invokes copied stable commands, rechecks current context and
   availability, and rejects stale custom work. Do not invoke user commands while
   holding device/SyManager locks.
6. A custom persistent wheel mode and a temporary native held operation need one
   explicit ownership priority and a paired return. Native SCRL/JOG selection
   must terminate the custom mode, including when its native setter is rejected.

No static evidence requires a Resolve reboot to switch profiles. That is a
feasible runtime handover design, not proof that handover is implemented.

## Guards and verification still needed

Reuse the existing verified-image adapter for the exact ARM64 image above.
Before enabling an interceptor, validate loaded code bytes, slide, calling
convention, object/vtable identity, thread/lock context and receiver lifetime;
unsupported images retain native behavior. This review provides these exact
function-boundary fingerprints, derived from the image's function-start table:

| Function | Bytes | SHA-256 |
| --- | ---: | --- |
| `0x1009b30e0` press | 2668 | `1760575306b949d40c9843b9847bded15f5077388a2ece17dcb5a1f5c41b2931` |
| `0x1009b0d64` release | 1060 | `3af8f9bfd6543d2a85f972caaa8a30dd75c41bd7d7bab33ddffb16f8246f7669` |
| `0x1009b06bc` dial | 1608 | `d6d181dbffe3afd4ea37db27d9378877402d20f93f51876ee45ad1e4833502d8` |
| `0x1009b2240` mode | 464 | `ffc610ca966b4f8d602e6a4b192d787b226e771e368a2e11d5767ce85259a53a` |
| `0x1014869f4` enqueue | 416 | `af7da53adffd54ee77e102e0ebaa423b18f968850ba6b7931070d4d62cefb662` |
| `0x1009b956c` queued dial | 228 | `54616afadf3adc8904aa6298dd9bc8ffe7f44f1a00e8981aa32e7301adf00b20` |

Required live evidence remains: actual device kind and transport; thread/order
traces for one press/up and wheel turn; exactly one custom action and zero native
insert/append/overwrite effects; disabled double/hold behavior; native/custom
switch while held and while wheel reports are pending; native SCRL return and
subsequent native Jog; focus, disconnect/reconnect and quit cleanup. Test USB and
Bluetooth independently. No Windows runtime evidence is supplied.

Evidence files: `report-handler.asm`, `device-key-press.asm`,
`device-key-release.asm`, `main-dial-audit.asm`, `mode-set.asm`,
`queued-dial-callback.asm`, `sy-manager-dispatch.asm`,
`key-translation-initializer.json`, `roll-native-trace-report.json`, plus bounded
`ownership-scroll-predicate.asm` and `ownership-scroll-config-key.asm`.
