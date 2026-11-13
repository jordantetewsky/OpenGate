# Native zoom dispatch investigation — 2026-11-12

Read-only, offline investigation. No production edits, private method calls,
runtime attach, hardware access, installation or project mutation.
Target: installed Resolve ARM64 slice, SHA-256
`801848888e276e40cefcc89011155702ddf67bb6ecfccff4de60ff505685e2a9`,
511507696 bytes. Existing `Resolve.arm64` and `index.json` reused.

## Established static evidence

* Qt metaobject at `0x11d4c53f0` is **UiMainMenuSlots**. Decoded Qt metadata has
  1260 local methods. Local indices 617/618 are zero-argument Qt-exposed private slots
  `viewZoomSubZoomIn_triggered()` / `viewZoomSubZoomOut_triggered()` (flags 8).
  String table `0x11d7fd120`, method data `0x117884d6c`.
* Static metacall `0x10551ff88` uses table `0x117884280`; index617 branches at
  `0x105520b34` to `0x10554b1e8`; index618 at `0x105521500` to `0x10554b2e8`.
  Evidence: `main-menu-metacall-zoom.asm`, `zoom-in-native-menu-handler.asm`,
  `zoom-out-native-menu-handler.asm`.
* Both handlers first test native `0x104c06558`; its non-null route uses
  `0x104c07bf8` then zoom-specific `0x104c20124`/`0x104c20164`. Otherwise they
  get native page enum through `0x102f003c0`. Enum3 routes to
  `0x102f5c0d4`/`0x102f5c1c8`; enums2/11 to
  `0x1049a0260`/`0x1049a0294`; enum15 constructs exact bare command ID and calls
  `0x1050fe330(1, QString const&)`. Other enum branches return.
* `0x102f003c0` retrieves current page through owner `0x102fa5f48`, which calls
  QStackedWidget::currentWidget and compares known native page widget pointers.
  Exact human page labels were not re-established in this pass; enum numbers
  should NOT be guessed from earlier unrelated scope enums.
* `0x1050fe330` obtains context from `0x102efab78` → `0x102fb54ac(selector)`;
  selector1 invokes `0x104d43f84(context, QString const&)`. That function checks
  context active byte+0x28, enabled command map entries, filter callbacks,
  and priority context lists+0x58/+0x60 before calling `0x104d42c84`.
  The latter performs further native restrictions then calls `0x104d42104`.
  Calling a final zoom endpoint would bypass this native routing/enable logic.
* Native linked QAction registration `0x1055363b0` explicitly sets QObject
  objectName to the command ID and copies enabled/checkable/checked state;
  it connects triggered(bool) to OnLinkedGlobalActionTriggered(bool).
  Evidence: `main-menu-action-info.asm`. This is a registration mechanism,
  NOT itself an invocation API or proof that every matching QAction is unique.
* Existing preset evidence includes both bare zoom IDs and distinct
  `ColorTimelinePanel.viewZoomSubZoomIn` / `ColorTimelinePanel.viewZoomSubZoomOut`
  full keys. Their equivalence for dispatch is not established by identical
  bare command suffixes. Never strip the prefix and silently reroute globally.

## Proposed focused boundary

Shared `NativeCommandDispatch` contract should accept verified full command ID
and origin scope, return a structured result (unsupported, unavailable, disabled,
ambiguous, invoked), and execute only on qApp GUI thread. Initial supported set
can be the two **bare Application IDs** with empty command context. Keep profile
binding scope separate from command's native context: application zoom assigned
only on Edit still uses native application routing when the binding scope matches.

A shared QObject action resolver owns QPointer lifetimes and native QAction
lookup; OS adapter owns exact-image verification and any native-owner checks.
Reuse `NativeKeyboardEditor::Detail::image()` cached image verification rather
than creating another hash owner. Resolve existing native menu QAction by exact
objectName, native menu membership/owner, uniqueness and current enabled state.
Use `QAction::trigger()` once on GUI thread, preserve receiver/QPointer through
reentrancy, invalidate caches on action addition/removal/destruction/page/menu
changes. No keyboard synthesis, shortcut changes, guessed labels, persistent
pointers or raw ABI function calls. Do not execute OpenGate's own mirrored action.

Before enabling, bounded GUI-thread diagnostics should report candidate count,
class/objectName, native menu ancestry, enabled/visible/shortcut context, and
UiMainMenuSlots presence + exact metaobject/method signatures. Use a small list
of the two IDs and omit addresses/private dumps. Native global QAction discovery
needs live proof: this offline pass does not establish its actual ownership or
whether multiple linked clones exist in the running session. If duplicates have
no proven canonical native owner, fail closed rather than trigger all.

`QMetaObject::invokeMethod(slots, exact method name, Qt::DirectConnection)` is
technically available via the metadata, but it bypasses QAction enabled gating
and is NOT an automatic fallback. It would require an independently validated
current native enabled-state check and owner lifetime before use. Prefer QAction.

For context-qualified IDs, further work must identify the current native action
context owner + membership/lifetime, or expose a public QObject method reaching
that context. Current static private dispatch is multi-stage and cannot be
replaced by a bare-ID QAction without changing semantics. Leave those command
routes explicitly unsupported until verified; do not silently call global zoom.

## Verification still required

1. Resolve live unique native QAction / UiMainMenuSlots objects without private
   reads; observe native action enabled state with menus closed and after normal
   menu refresh. A stale disabled state must not be worked around by raw calls.
2. Execute one enabled native zoom action in the intended page/panel, visibly
   observe timeline zoom and unchanged keyboard shortcuts; then the opposite.
3. Repeat with focus in another panel, a floating panel and a modal/editor dialog;
   verify native routing and no duplicate custom/native hardware delivery.
4. Fixture verifies exact matching, stale/destroyed QPointer, ambiguity,
   disabled actions, GUI-thread enforcement and supported-image rejection.
   Fixtures establish adapter behavior, not the live zoom result.
5. Explicit press/release/hold/repeat policy belongs to the shared event owner;
   QAction is an instantaneous invocation and supplies no key-up lifecycle.

## Function bytes for a possible supported-image adapter

These are offline bytes, not runtime observations or authorization to call them.

| Address | Bytes | SHA-256 |
|---|---:|---|
| `0x10551ff88` | 8268 | `602eb009d77f62e3af169c0959e2a9c5148038517f0fdc073a07859e72212eb2` |
| `0x10554b1e8` | 256 | `7de60ac3ed7902c9210253b4bdfde621c1011f469594ab77d72fe1e482b7200f` |
| `0x10554b2e8` | 256 | `a9c3cffe5d6e1d6a84b561f024b75ba02f57baa3d03260b3b36111982fb6a72c` |
| `0x1050fe330` | 120 | `97acfcfdab13b3f5db0f770f8f6787b4d0199156ace063a99e3d6e7a2582c2d7` |
| `0x104d43f84` | 3108 | `e7e7655f041aef50f57e7ad36b303a9fd8e844c00726c1fb26dad74f22b92443` |
| `0x104d42c84` | 1488 | `8ce3617f18eff84ca1dfaf2beb7bc98e1a980cce6f0aa2f23b92432a2760cde7` |

## Source implementation and fixture — 2026-11-12

The initial `src/core/nativezoomcommanddispatch.h` implementation provided the focused shared Qt
resolver. An injected image validator is required; the platform integration must
supply the existing verified-image result. Default discovery enumerates existing
QMenu actions and trusts only `UiMenuItemAction` instances with actual membership
and no OpenGate-owned ancestry. It supports the two exact bare IDs only. Rejected
ownership is reported with bounded Qt class/object names and no pointers. The
module does not activate a page, move focus, show menus, or synthesize input.

The initial `bash infrastructure/macos/test-native-zoom-command-dispatch.sh` compiled and
passed with `native zoom command dispatch failures=0` using Resolve's installed
Qt libraries in a separate headless fixture process. Tests cover unsupported
qualified IDs, image/thread rejection, exact ownership, disabled/blocked actions,
duplicates, deletion/rebuild, recursive dispatch, bounded diagnostics and native
membership changes. Host emitted headless pasteboard/XPC/no-screen warnings.
`git diff --check` passed. No installation or live Resolve action was performed.

The caller must enforce application/session readiness, binding scope and modal
input ownership before dispatch: `QAction::trigger()` does not itself enforce Qt
shortcut focus/modal eligibility. Current action enabled state is respected;
stale native menu enabled state remains a live verification gap. An `Invoked`
result means the signal was triggered, not that timeline zoom visibly changed.

## General command dispatch boundary — 2026-11-12

The zoom-only source and fixture have been replaced by
`src/core/nativecommanddispatch.h` and
`infrastructure/macos/test-native-command-dispatch.sh`. Production probe inspection
uses this shared resolver; its two known zoom IDs remain diagnostic samples only.
There is no physical-button or command whitelist in the dispatcher.

`NativeCommandIdentity::Command` copies three distinct values from the verified
catalog: `id` (full persistence identity, including alias/context), `nativeId`
(underlying native action identity), and `context` (stable native context ID and
label). `NativeCommandCatalog::command(id)` and `commandDescriptors()` publish
these values and clear them synchronously when the native model changes. Unknown
IDs and loaders without dispatch metadata produce no command descriptor. No
native pointer crosses this boundary.

`NativeCommandDispatch::supports(command)` reports structural Application-route
capability only: both IDs must be present and the native context ID must be
empty. `inspect(command)` additionally verifies the image, GUI thread, exact
native QAction name, ownership, uniqueness, membership and enabled state.
`execute(command)` repeats those checks and triggers that existing QAction once.
A saved Application alias uses its verified `nativeId`; a qualified panel/page
identity is rejected even if a global action has the same underlying native ID.
Neither API strips qualifiers or guesses from captions. Callers must obtain
metadata from the verified catalog, and still enforce binding scope, modal/input
ownership and session readiness before execution.

The generic fixture passes with a non-zoom Application marker action, a distinct
saved alias, rejected qualified aliases, and the prior image/thread/ownership/
lifetime/enablement/reentrancy checks. Native identity fixtures pass for full
alias/base/context publication and immediate descriptor invalidation. The
shared model remains portable; the non-macOS adapter continues to report that
native identity discovery is unavailable. Windows compilation and live native
command execution were not tested in this pass.

## Startup descriptor capture

`NativeCommandDescriptors::capture(requestedSavedIds)` obtains a copied subset of
verified command records on the GUI thread at committed-profile publication or
readiness changes. It borrows an already-open native editor without changing its
model; otherwise it uses the existing verified native factory to initialize a
temporary hidden editor and destroys only that owned editor after capture.
Native source-model discovery is shared with `NativeCommandBrowser` through
`nativeCommandModel`, including command-widget ownership and proxy unwrapping.
No shortcuts are reassigned, no dialog is shown, and no action is invoked by this
capture path. It does not run inside physical input callbacks.

The returned descriptor map is pointer-free. Missing exact saved IDs remain
missing; no QAction-caption lookup, alias guessing or qualifier stripping fills
them. Status distinguishes Ready, Unavailable, WrongThread and InvalidRequest;
retryable failures retain factory/model readiness reasons. This loader does not
have an independent project-readiness signal: its coordinator must gate project
readiness and bound lifecycle retries. Draft profile edits must not trigger it.

The isolated injected factory/model fixture passed hidden-instance cleanup,
borrowed-model preservation, alias/context retention, unknown identities, worker
thread rejection and retry reasons. Live hidden-factory startup capture has not
yet been accepted in Resolve; existing native factory validation remains in force.
