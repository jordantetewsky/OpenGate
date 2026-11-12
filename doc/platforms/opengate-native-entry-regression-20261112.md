# Workspace entry and native Inspector repair

Installed baseline: clean `07c349f`, runtime SHA-256
`c4b24b8559f656515553c4117dc39a22817953a0e5721ef233620506914ee92f`.
Repair branch: `fix/native-inspector-key-toggle-20261112`.

Restarted Resolve PID 85206 received saved-workspace selections but rejected even
the built-in Resolve Layout with “The saved native arrangement tree is invalid.”
`LayoutIndependentPanelState::preserve` read an absent anchor through mutable
QJsonObject indexing, inserting null. The existing validator correctly rejected
that malformed field. A non-mutating read preserves the incoming layout.

The same session recorded Q -> native Inspector activation -> another OpenGate
visibility request while mode was managed but no managed layout owned Inspector.
PanelControls now derives caller ownership from its existing active panel session
or actual parked native-layout owner. Both native menu and toolbar callers reuse
that check. Logical workspace preference no longer claims an unowned native pane.

Organization review: two production modules changed, no additional state writer,
controller, native API, persisted schema or duplicated layout model. The two old
mode-based gates were replaced by a shared ownership query in the coordinator.
The JSON projection retains its existing responsibility. Both platform wrappers
use shared PanelControls; Windows runtime acceptance remains unverified.

The caller-flow fixture originally passed because it checked the independent
editor survived, even when the workspace transaction rolled back. New assertions
require the requested layout to mount and contain Inspector. Those two assertions
failed before the one-line fix. Separate native fallback checks reproduced two
Inspector failures after the JSON fix but before the ownership fix. The combined
fixture now reports zero failures and retains the existing OpenGate caller flow.
Universal runtime compilation and exact install/rollback rehearsal pass.

Native entry contract reread before installation. Entry/evidence mapping:

| Contract | Actual entry point | Evidence and remaining gap |
| --- | --- | --- |
| 1–3 | WorkspaceArrangements -> ArrangementControls -> WorkspaceRestoration -> NativeWorkspaceBinding | First launch, real Native-return callback and actual preset mount covered by caller fixture; live restart and personal presets pending |
| 4–5 | PanelCommands, PanelExpansionController, native title-drag callback | Existing customization expansion/title-drag fixture retained; live native hotkey/drag acceptance pending |
| 6–7 | PinnedWorkspaceHeader, PageFooter | Existing owners unchanged; native-workspace UI fixture compiled; live band/space reclamation pending |
| 8–9 | WorkspaceCallers, NativePanelToggles -> PanelControls -> existing session/layout owner | Caller fixture passes managed retained close/recall and unowned native Inspector single activation; actual native keys and remaining-space layout pending |
| 10 | PanelExpansionController and native viewport | Existing expanded customization checks pass; GPU drawing and reported empty region remain live gates |
| 11 | PageWorkspaceState/PageLifecycle | No changed page state writer; broader page/Windows acceptance not established here |
| 12 | Assembled entry -> Native -> preset restore | Regression fixture now verifies mounted result, not mere transaction completion; full live contract remains unaccepted |

Candidate SHA-256:
`73e1f6e19d5bed0df110c1eeec1e4c3a04421587a0640ee0c53c115dcd319a13`.
Evidence and staged transaction: `build/native-entry-regression-20261112/`.
Installation receipt and protected-file verification must be checked separately
from compilation and fixtures. No main merge, publication or full color-feature
acceptance is implied by this repair.

Installation completed with Resolve closed. All 25 installed files and strict
signature verify; all 205 protected files are byte-identical before reopening.
Transaction: `/Library/Application Support/CineWaltz/OpenGate/Transactions/54C9DECD-B7AB-402A-9F9F-BCA541CF20F8`.
The transaction contains `Restore Previous OpenGate.command`. Actual user
workspace entry, Inspector keys and space reclamation remain live checks.

Jordan reported “it worked” after the installed repair and the requested live
workspace-entry/Inspector check. This accepts the focused regression repair,
not the broader space-reclamation contract, color completion or Windows support.
Main remains f915bfc and does not yet contain LayoutIndependentPanelState. A
whole-branch merge would include 290 changed files and unrelated feature work.
The focused repair should accompany the reviewed keyboard/workspace integration;
the native ownership correction can be considered separately on main.
