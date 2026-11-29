# FULL VIEW original gesture adapter

The supported Resolve arm64 image was reverified as
`801848888e276e40cefcc89011155702ddf67bb6ecfccff4de60ff505685e2a9`.
Retained family and slot disassembly is under
`build/speed-editor-mapping-audit-20261114/family-full_view.asm` and
`build/speed-editor-complete-mapping-20261128/native-families/full-view-*.asm`.
New predicate bytes and hashes are under
`build/speed-editor-complete-mapping-20261128/full-view-predicates/`.

`speededitororiginalfullview.h` owns the read-only FULL VIEW policy and resolved
native slot invocation. It owns no input, timers, selected device, native detector
fields, transaction or retained page target. The shared gesture router and native
`UiKeyDoublePressDetector` retain timing and cancellation responsibility.

The physical family configures flags1/gate0 when the current Edit/Cut full-view
predicate is false, and flags3/gate1 when true. It changes that policy on down only
when the native timer is inactive. The adapter supplies `refreshWhenIdle` policy;
the assembled router freezes the pending native timer's existing policy.

The Edit predicate uses root `11df81660`, root+150, pages+78, Edit+e0 control,
control+4 and Edit+e8. Cut uses pages+60, Cut+98 and Cut+a0. Reads reject missing
required page state rather than dereferencing a null native getter result.
Optional missing/expired fullscreen controls mean native false. No native field
is written by this policy reader.

The exact single slot `1046c44ec` operation1 calls native enum14 through
`10469c964`. It ignores detector result: both SinglePressed/result1 and result3
invoke it. With flags1/gate0 the native detector emits once on down and again on
hold timeout. These are distinct original outcomes, not an accidental duplicate.
The exact double slot `1046c4510` operation1 retains its complete current Edit,
Cut and Live branches. A recognized double remains that slot even if fullscreen
changed during the pending gesture; the native body itself rechecks the current
predicate and invokes enum14 when needed. Descriptor resolution must not discard
that double using a second live-policy reachability check.

Both complete slot entries ignore slot/receiver/argument pointers in operation1.
The adapter calls those complete guarded entries, never an instruction inside a
function, never raw physical down/up, and never fabricates a native Qt slot
object or detector result. Before a double it checks the Cut target also when
entered from Edit, because the native fallback branch can use Cut. Reentrancy is
bounded, and native exceptions or target loss never cause replay of an uncertain
effect.

The focused adapter fixture passes 34 checks under optimized AddressSanitizer,
covering exact predicate offsets, dynamic policies, source validity/remapping,
current-target absence, distinct slots, reentry, adapter disposal and thread
rejection. The fixture substitutes native slot effects; it is not live timing or
Resolve effect acceptance. Physical source admission and held-wheel coexistence
remain separately gated until the corresponding source policy is complete.
No installation, profile change, Resolve launch or capture accompanied this work.
