# Native workspace unification — first implementation slice

Jordan's direction is one native Resolve workspace enhanced by OpenGate. The
native workspace must have the OpenGate header, floating windows, hide/recall,
docking and reclaimed vacant space together. This is an implementation checkpoint,
not a completed one-UI redesign or a demonstrated latency improvement.

## Preservation

Branch `feature/unified-native-workspace-20261129` starts from `9e42e08` plus all
127 changed/untracked paths in `keyboard-speed-editor-colors-20261112`.
Snapshot commit `513ffc5` preserves that exact working source, including the
deletion and new keyboard/Speed Editor modules and fixtures. Copy hashes and the
original status are in `build/unification-baseline/`. The original worktree,
installed runtime, rollback and user settings were not modified.

Separate commit `56e8787` marks two parameters `[[maybe_unused]]` in the borrowed
native-device access adapter. They are intentionally unused outside arm64; the
unchanged snapshot otherwise fails universal compilation under `-Werror` on
Intel. This annotation changes no native call, assignment, profile or routing.

## Implemented behavior

- The existing main-window OpenGate Panels header stays available in the native
  workspace. A reversible layout-margin lease reserves the measured native
  title/project-header region without replacing the native layout or panels.
- The native page registers its content edges even with no visible panel leaves.
  Actual layout margins and reserved bands delimit the drop region; desktop and
  header/footer space do not become targets.
- Edge drops use the existing `NativeWorkspaceBinding::dockSelection` and
  native-remainder arrangement. The remaining original native layout stays
  visible with its real controls. Existing restoration returns exact owners.
- Native leaf hit testing uses the leaf's own geometry instead of its parent's
  full bounds. A rejected content-boundary hit cannot fall through into a panel
  behind the reserved header. Floating/group section selection retains its path.
- Header hide/show calls continue through the existing visibility owner. The
  assembled fixture checks that hiding a native source reclaims space, recalls
  the same native control, and hides/recalls an edge-docked placement in place.

The existing native visibility/space-reclamation mechanisms are reused; this
does not claim that every unknown Resolve container now collapses correctly.
It adds content-edge placement to an empty page, not arbitrary free positioning
inside unknown native containers. It does not load the default arrangement on a
native-origin drag, clone native controls or create another layout/state owner.

## Responsibility and diff review

`WorkspaceHeaderClearance` owns only reversible top-margin reservation and uses
the existing OS inset query. `WorkspaceHeaders` wires that lease into its existing
scheduled refresh; `PanelControls` adds only the page-provider callback.
`WorkspaceViewport` computes native content bounds including vacant space.
`NativeDockSurfaces` retains its existing registry and resolves native content and
leaf targets. `DockScopeTargets` owns leaf/section geometry; `DockDestination`
continues native window-order selection before delegating to it.
`NativeWorkspaceBinding` maps the page target into its existing native-remainder
transfer. The old leaf-only admission restriction and native parent-bounds hit
path are replaced. No second visibility, persistence, keyboard or grouping owner
was added; no native input replay or polling loop was added.

Both platforms use the changed shared core. Their existing native top-inset
adapters were inspected. Windows compilation and runtime are unverified.
Behavior checks reuse the native-entry and header fixtures via focused helpers;
the production coordinator did not acquire their implementations.

## Verification

- New assembled native-unification fixture: passes all four content edges,
  native header clearance, real native-control identity, hide/reclaim/recall,
  empty-page edge docking and exact native restoration.
- Existing native-entry flow: passes, including bands, maximize, saved layout
  restoration, native gestures and fresh-process unsaved restart.
- Existing header fixture plus clearance lifecycle checks: passes, including
  idempotence, native margin changes, layout replacement and page departure.
- Existing first-open/restart fixture: passes.
- Existing assembled stack-docking flow: passes.
- Native keyboard preset fixture: zero failures.
- Preserved Speed Editor whole-runtime fixture: 1,321 checks, zero failures.
- Preserved mixed Native/custom assignment acceptance fixture: 7,203 checks,
  1,756 failures, matching the failure count already recorded in the keyboard
  continuation ledger. This unfinished feature is not closed by unification.

The first sandbox runs compiled but could not access WindowServer; successful
hidden Qt runs used normal WindowServer access. These are assembled fixture
results, not real Resolve GPU/pointer/hardware or comparative latency evidence.
The combined runtime builds with input customization enabled for arm64 and
x86_64; `lipo` confirms both slices and strict ad-hoc signature verification
passes. Runtime SHA-256:
`46d8550819bd8a0adb20aa4a6d0ab79846461724211b082d235fedeeaac9acb4`.
The build manifest identifies `56e8787-dirty`; exact production file hashes and
suite outcomes are in `build/unification-baseline/verification.json`. This is a
local runtime build, not an installer or an installed release.

Final preservation check: all 127 original paths and the original worktree's
Git status match the pre-work snapshot byte-for-byte. The isolated branch has
only the separately documented Intel parameter annotation in device code.

## Numbered contract mapping and remaining scope

1–2: existing startup, workspace list and Save/Update entry points remain.
3: native restoration remains available and is tested after each new edge drop.
4: native keyboard presets and temporary maximize remain on their existing paths.
5, 8: direct native title/control drag feeds the existing floating host attachment
callback; native-source hide reclaims the fixture's native layout space.
6–7: main Panels remains accessible; the native margin lease reserves header
clearance, and existing pinned toolbar/footer visibility and maximize are retained.
9: the same flat Panels inventory provides hide/recall in both placements.
10–11: existing native rendering, minimum-size and per-page requirements remain.
12: assembled fixtures cover the new flow and existing restart; real pointer
gestures, GPU painting, Relay/Deliver, remapped physical input and Windows remain
live/platform gates. Ordinary native keyboard dispatch is separately verified;
no command-submenu implementation changes occurred in this slice.

Visible mode terminology/transitions, full native sizing/vacancy parity,
core-edge behavior after a scoped native arrangement already exists, and measured
interaction latency remain further unification work. Do not label this slice
complete unification or propose it as a live-accepted installation.

Nothing installed, merged to main, pushed or published.
