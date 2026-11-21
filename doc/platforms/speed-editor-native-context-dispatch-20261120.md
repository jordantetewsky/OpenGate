# Native context dispatch boundary

This is an uninstalled implementation and offline fixture result, not live
Resolve acceptance. No project, focus, native shortcuts, or installed runtime was
changed. The shared Speed Editor runtime now uses this adapter for qualified
commands and retains its existing Application QAction dispatch path.

## Responsibilities

- `nativecontextsnapshot.h` copies the native manager's registered connector set,
  active connector, linked context lists and context names through bounded reads.
  It calls no native methods and writes no native state.
- `nativecontextdispatch.h` selects one exact context-qualified native command,
  applies native membership/enablement/filter checks and invokes its owner once.
  It does not choose profile bindings, change context, or move focus.
- `NativeCommandIdentity::Command` retains the catalog's numeric contextA and
  contextB alongside the existing full ID, native base ID and context names.
  Existing aggregate callers retain -1 defaults; Windows discovery remains
  unavailable and has no native context execution adapter.

## Static evidence and guards

The former temporary evidence directory was absent. Focused assembly and hashes
were regenerated into `build/native-context-dispatch-evidence-20261120/` from the
installed ARM64 slice: 511507696 bytes, SHA-256
`801848888e276e40cefcc89011155702ddf67bb6ecfccff4de60ff505685e2a9`.
REA session discovery reported no open binary. Xcode LLVM disassembled only the
selected ranges from a separately extracted thin slice; no native process was
attached or launched. `hashes.json` records the loaded-code guards.

Observed call/field relationships:

1. `0x100c03560` gets the manager from the holder indirectly addressed by
   `0x11d2b2be0`; holder bit0 marks construction and holder+8 is the instance.
   The adapter reads this state instead of calling the lazy constructor.
2. `0x104d5ce40` walks manager+0x58 (QSet of connector pointers) during native
   focus changes. Current connector is manager+0x78. Native `0x104d3fe80`
   checks the connector's virtual eligibility, current owner, and the current
   owner's linked lists +0x58/+0x60. The bounded reader uses these exact lists.
3. `0x104d630f0` enumerates connector+0x2c context IDs. `0x104d63504` selects
   action definitions by that same value. Existing catalog builder evidence
   maps these values to ActionEntry.contextA/contextB; the identity loader now
   preserves them instead of dropping them at projection.
4. `0x104d402a8` tests exact base action membership; `0x104d4032c` reads its
   native enabled byte. Connector+0x28 is native active state.
5. `0x104d486b0` invokes connector+0x70's filter through virtual slot+0x10 with
   `(filter, command, preferred connector, active connector)`. A false result
   leads to searching other owners. The adapter deliberately does not call this
   fallback resolver: it filters once, revalidates registry/current context and
   enabled state, then calls `0x104d42c84` for the selected connector only.
6. `0x104d42c84` preserves the native conditional-menu restrictions and checkable
   action toggle before invoking the connector's command. An Invoked result
   means this native dispatch entry ran, not that an editing effect was observed.

Native virtual calls require targets inside the verified image's __text range.
All copied pointers remain internal to a synchronous GUI-thread invocation;
the public context result contains only stable IDs/labels. Reentrant dispatch is
rejected, callback destruction retains an independent port/guard, and owner or
context mutation during a callback cancels execution.

## Supported scope and remaining gates

Ordinary panel `(contextA, -1)` and page `(contextA, contextA)` descriptors are
supported when native registry names agree. Differing nonnegative A/B values and
secondary-only contexts remain explicit Unsupported cases; their combined owner
semantics have not been established. This must not be advertised as all native
context combinations being implemented.

`context()` supplies the actual native active context and linked context names.
It does not infer current page from a label, or make a preview selection become
native input focus. Binding inheritance and user-selected preview scope belong
to the existing shared profile/context model.

The dedicated fixture uses real installed Qt QSet/QList/QMap/QString allocations
with a synthetic native manager, plus substituted native callbacks. It exercises
exact owner selection, alias/base distinction, disabled/filter rejection,
focus/registration mutation, duplicate owners, reentrancy, callback destruction,
page IDs, unknown identity, thread rejection and bounded invalid registries.
The optimized AddressSanitizer run passes 28 checks with zero failures; the
native-command identity fixture also passes. Native
private calls were not exercised in Resolve; assembled runtime integration,
actual focus/panel behavior and Windows verification remain open.

## Runtime integration and verification

`SpeedEditorCommandRuntime::Port` adds `supports(Command)` (defaulting to the
existing Application-only predicate) and optional `contexts()`. The latter returns
`SpeedEditorRuntimeCommands::Context { ids, fingerprint, reason }`: IDs are in
verified native priority order; fingerprint distinguishes different native owners
with the same named context. The native adapter preserves +0x58 list order, then current owner, then +0x60
list order, with first-occurrence ID deduplication. Native manager rebuild
`0x104d533e4` fills its +0x88 command-owner map in that order, inserting only missing
commands (`0x104d53694..0x104d53c70`, included in loaded-code hashes). This corrects
the earlier active-first assumption based only on the invocation resolver.
`dispatch_callers.asm` and `manager_context_updates.asm` preserve the evidence.
The native per-command override map at +0x90 is separate from this focus hierarchy;
we do not turn its command-specific override owners into generic page/panel scopes.
Membership or snapshot mutation invalidates the whole chain.

`SpeedEditorRuntimeCommands` owns the immutable committed binding projection and
copied command descriptors. The old per-button gesture-to-command hash is removed.
Resolution delegates to the existing `SpeedEditorRuntimeBindings`, preserving
explicit scoped clears, native identity separate from mapping scope, and inherited
Application assignments only when the supplied context chain is valid. A key with
context assignments or qualified commands cannot fall back to Application when
native context is unavailable or malformed.

Admission checks all potentially selected context layers before taking whole-button
ownership. Inactive retained modifier layers no longer block ordinary mappings;
active modifier layers and native gestures on an owned button remain unsupported
until their input adapter is available. Command collection includes base, contexts,
and modifier assignments. Unsupported inactive-context commands cannot be hidden
by current focus.

No native registry scan runs on an idle 8 ms poll. Context is queried when physical
input or deferred gestures are ready. A different native owner fingerprint clears
pending recognizers before new input, including switches within one named context.
Profile-generation and QObject lifetime guards cancel stale delivery/discovery.

The expanded assembled command-runtime fixture passes under optimized ASAN,
including scoped clear/reassign without reopening, same-basename native identities,
invalid/unavailable context, idle scan avoidance, pending double cancellation,
reentrant profile selection and coordinator destruction from context discovery.
The admission fixture passes. A separate translation unit including the actual
macOS SpeedEditorRuntime header compiles and links against installed Qt. This is
component/assembled-fixture evidence; native hardware dispatch and live page/panel
acceptance remain untested, and nothing was installed.
