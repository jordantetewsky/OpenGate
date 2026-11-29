# Native Cut preview boundary follow-up

Read-only examination of the freshly extracted Resolve arm64 image
`801848888e276e40cefcc89011155702ddf67bb6ecfccff4de60ff505685e2a9`
narrows the outstanding mixed Native/custom boundary. No new preview adapter,
installation, profile change, capture or live invocation accompanies this note.

Evidence, complete function hashes, direct-call inventories and assembly are in
`build/speed-editor-complete-mapping-20261128/close-up-boundary/`.
REA verified the opened artifact identity; focused LLVM and instruction decoding
provided these static findings. The REA session was closed normally.

The previously unidentified selected-target virtual slots are partly resolved.
The native collector casts `Sm2TiItem` to `Sm2TiMedia`. Media and AudioClip
primary vtables use plain field getters at slots `+0x270/+0x278`; VideoClip uses
time-rounding getters. These specific implementations are not arbitrary GUI
callbacks. This does not prove every collector target type or make the entire
update safe under the nonrecursive device-manager lock: editor, signal and other
virtual paths remain outside that local proof.

A complete direct B/BL scan of `__text` finds two callers of preview target
selection `1046a2730`. The second, `1046a1c04`, is a separate one-shot workflow
that immediately ends and retains its compound. It is not a substitute for the
continuous kind 6-to-7 transition. All twelve direct family-cleanup callers and
six GUI-release callers were enumerated. Alternative cleanup entries still reach
`1046b066c`, whose missing-timeline exit skips live UI cleanup, compound end and
flag `+0x332` reset. Other examined end entries either exclude kinds 6/7 or start
another operation. Owner destruction disposes its transaction, but a page change
has not been shown to destroy that singleton owner.

The exact remaining requirements are a source reservation spanning the native
kind 6-to-7 transition without lock inversion, and cleanup of the same original
preview transaction when its Cut target disappears. Retained thread evidence
separates physical-key handling from GUI dial delivery; GUI affinity alone does
not reserve the source device. No ordinary-kind10-only API was added without a
complete production Original caller.

The installed internal observer can record owner/compound identity, kind, page,
`a8`, `332`, selected/source vtables and target presence only in its admitted
detector and command-consumer windows. Pure GUI begin/release need not produce
those windows; selector605 can show a later state, not prove the entire GUI
preview lifetime. No new physical-button tour is needed. Those snapshots cannot
prove mutex nesting or cross-thread lock order, or identify an unobserved
cancellation callback.
The previously denied external attachment route must not be retried. If static
source-reservation proof remains unavailable, the missing lock evidence requires
a separately reviewed in-process observer of the concrete GUI begin/update/end,
target-invalidation and call/lock boundaries;
the current installed observer does not provide that evidence. Nothing has been
armed, and this is not a request to accept or test incomplete mappings.

The minimum missing observation is narrower than button identification:

| Question | Required observation |
| --- | --- |
| Can the originating device remain reserved across kind6-to7? | Entry/exit of UI begin `1046b04ec`, update `10469ed04`, target selection `1046a2730`, selected-device request `1009b76a0` and device notification `1009b2240`; record thread, source registration generation/address, manager current device/tree count, owner/compound identity, concrete target vtables and indirect callees. Record acquisition attempt/success/unlock for the actual manager mutex and any locks crossed by those concrete editor/notification calls, with per-thread held-lock stack and nesting depth. Include source selection/removal on the HID thread and selector605 enqueue/consume identity/order. |
| Who completes a preview when its original Cut target disappears? | Entry/exit of GUI release `1046ae460`, family cleanup `1046b066c`, common END `10469c1ec`, reset `1046aac08`, owner destructor `10469b0b0` and compound finalization/disposal. Correlate owner and compound lifetimes, original Cut/child/selected target identities, kind/page/a8/332, live UI flags and target+148 around target invalidation. Identify the concrete teardown caller, including the case where family cleanup exits early. |

These are observation requirements, not a claim that finite traces prove every
lock order or target class. The concrete callees and actual teardown owner would
bound further static analysis and executable lifetime tests. The needed fact is
either an existing source reservation excluding selection/removal for the entire
native transition, or a separately proved safe lock protocol; a pointer snapshot
or absence of a deadlock in one interaction is insufficient. For disappearance,
the needed fact is the exact original transaction's cleanup path, not merely a
later idle snapshot or destruction of some replacement target.

The installed observer cannot collect these facts passively: recording is
explicitly armed, its windows exclude unpaired GUI-only calls, and it has no
per-thread manager/editor lock stack or target-destruction entry hooks. With
Resolve currently closed there are no existing interactions to observe. Even if
that build were already loaded, arming it would not add the missing hooks. No
available existing observation meets this specification without a reviewed
instrumentation change and loading that change; this note authorizes neither a
partial installation nor a restart/attach/capture. Retained recordings remain
usable without any of those actions.

Independent directional assignments do not require identical Hold/left/right
commands in the existing eight-operation Session: begin owns preparation and
restoration, updates consume signed native deltas, and END with argument0 skips
physical-family release dispatch. Changing operation must finish the old exact
compound before beginning another. A separate pre-existing cleanup hazard was
found: common END calls Cut restoration without a null check when saved page17
and flags5a/5c require it. Session now reads the guarded native getter chain
without dereferencing missing intermediates and keeps cleanup pending if the Cut
singleton is absent. This prevents a known missing-target call; it does not prove
the target survives all reentrant calls within native END or establish cleanup
after full target teardown. No native flags or target fields are synthesized.

Further source-lifetime inspection after adding immutable HID-loop scheduling:
manager removal calls physical device vtable slot `+8` at `1009b6860`. The current
vtable resolves to deleting destructor `1009af7d0`, which marks `+288` closing,
waits for worker flag `+2d8`, invokes `IOHIDDeviceClose` through stub `108526120`
and data slot `11d293778`, destroys the base object, then calls operator delete.
The sibling destructor `1009af768` follows the same close-before-base sequence.
Neither path has a reference-count retention gate. Retaining the HID CoreFoundation
object therefore does not establish lifetime of the native C++ device. The report
broker now guards both concrete destructor bodies and the actual close stub in
addition to its existing registration guards.

The exact source-selection helper `1009b76a0` is a direct load from manager `+a0`
followed by a direct tail branch to `1009b2240`; the first preview update calls it
directly. There is no replaceable function-pointer data slot on this edge for a
thread-scoped source override. The new callback-scoped HID source reservation
cannot be borrowed on the GUI thread. Extending its delivery lock across GUI
preview would also introduce a concrete inversion: removal holds manager `+38`
while close waits for delivery, and GUI preview cleanup reenters manager `+38`.
It is not a demonstrated solution to the kind6-to7 source boundary.

Calling owner reset `1046aac08` is not a missing-target cancellation replacement:
it drops the owner's compound and target references and clears owner state,
but does not perform the Cut live-preview cleanup skipped by `1046b066c`.
Calling the singleton owner destructor is not a scoped transaction operation.
The exact original-preview cancellation boundary remains the one specified above;
no adapter bypasses it or synthesizes native target/pressed/manager state.
