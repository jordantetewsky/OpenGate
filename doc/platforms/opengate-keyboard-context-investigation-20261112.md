# Native keyboard contexts and Speed Editor scope — November 12

## Scope and current runtime

Jordan requested investigation and UX discussion, not another implementation or
installation. Installed combined source remains `8bd5203` (Speed Editor fields plus
panel tear-off repair), runtime SHA-256
`9225c0f7b010aea2c07637bdcd470d176d3b432d91af1196d480a03fb74851c2`.
Its live command catalog fails at `native-command-identity-ambiguous: Context_toggleKeyframeCurve`.
Read-only preset inspection and bounded native disassembly explain why treating the
bare command name as globally unique is incorrect. This does not yet establish that
all native command identities or runtime dispatch have been recovered.

Native source artifact: `/private/tmp/opengate-speed-editor-trace/Resolve.arm64`,
SHA-256 `801848888e276e40cefcc89011155702ddf67bb6ecfccff4de60ff505685e2a9`
reverified during this investigation. Addresses are unslid static virtual addresses.
No target code was executed or patched. REA reported no open binary session; prior whole-image Ghidra deadline
failures were not repeated. Bounded LLVM disassembly reused
the existing function-start and import index. Evidence is in that same directory.

## Observed saved keyboard identities

The active saved native preset was decoded read-only using the existing version-1
Qt serialization layout; no keyboard preference was written. Focused evidence:
`native-context-preset-evidence.json`.

The preset contains all three separate keys:

- `EditTimeline.Context_toggleKeyframeCurve`
- `FirstCutTimeline.Context_toggleKeyframeCurve`
- `KeyframeEditorWidget.Context_toggleKeyframeCurve`

It also distinguishes application `viewZoomSubZoomOut` from
`ColorTimelinePanel.viewZoomSubZoomOut`, and contains separate Fusion and Fairlight
zoom commands. The application Zoom Out entry currently includes key codes 49 (1),
46 (period), and 67108909; Zoom In includes 50 (2). These are saved preference
observations, not a claim about unsaved editor state or actual physical dispatch.
The recording shows native Active Key rows for Application and individual panels;
that UI corresponds to distinct stored binding contexts.

## Native ActionEntry context representation

The earlier reader named ActionEntry bytes +0x20/+0x24 as one flags uint64. Static
construction shows they are two int32 context values. The application constructor
writes (-1,-1) at `0x10520a958` / `0x10520aa6c`; the contextual constructor writes
context values at `0x10520bc74–0x10520bc7c`.

The full binding key is not necessarily the bare QAction objectName at +0x18:
export `0x105209bc0` selects nonempty persistence alias +0x10, otherwise ID +0x18,
and pairs it with the context path produced by `0x105207010`. The context path
uses +0x24 through `0x104d6aab0` and +0x20 through `0x104d64188`, joining applicable
parts with a dot. Pair equality at `0x104d755c4` compares both strings. A nonempty
context prefixes the command/alias in the saved key; Application remains unqualified.

For contextual entries +0 contains a stable context name; for application entries
it is a menu category. Therefore blindly prefixing every command with its displayed
category would incorrectly turn View/File menu organization into binding scope.
Context-aware identity must follow the native representation and its sentinels.

The registry separately defines native page contexts (including EditPage, CutPage,
ColorPage and FairlightPage) and panel contexts (including EditTimeline,
FirstCutTimeline and KeyframeEditorWidget), using stable untranslated identifiers.
Detailed evidence: `native-context-identity-investigation-20261112.md` in the trace
directory. The duplicate live records' actual context-field values and behavior
after editor rebuild have not yet been sampled; static layout plus saved keys
establish the identity defect, not a fully verified replacement reader.

## Runtime routing boundary and remaining uncertainty

Bounded shortcut setup at `0x104d5276c` obtains a current enum from
`0x10124a258` when its mask argument is absent, maps values 1–18 through the table
at `0x117821ee0`, and passes the resulting mask to `0x104d51f38`. The latter filters
registered names by mask bits. The setup ultimately calls QAction setShortcut /
setShortcuts at `0x104d53058` / `0x104d53068`. Evidence files:
`action-manager-scope-shortcut-setup.asm`, `shortcut-current-scope-source.asm`,
`shortcut-scope-mask-names.asm`.

This establishes scope-dependent shortcut setup, not the complete runtime selection
order. Exact panel-versus-application fallback, simultaneous active contexts, focused
versus hovered targeting, modal/text-entry guards and actual page-change behavior
still need focused observation. Do not claim a universal panel > page > application
precedence rule from the editor's display or saved keys alone.

Existing OpenGate `NativeShortcutContext` reads known preset namespaces, and
`PanelCommandContext` derives focused panel ancestry. Reuse those owners where
appropriate; their mappings are partial and are not proof of native dispatch parity.

## Required design direction, not implemented

Speed Editor profiles must preserve both command identity (including its native
context) and the context in which a device binding applies. A command's menu category
is not that context. One physical button/gesture can have different assignments on
different pages/panels while retaining an application-level assignment. Exact fallback
policy remains explicit pending native investigation. All contexts belong in the same
existing independent profile/persistence owner, including import/export and restart.

The editor must make the edited context visible and stable while the user navigates
commands. Clicking the command browser must not silently switch the binding target to
the customization panel itself. Modifier layers and wheel modes resolve within that
context. A focus/page change during a held gesture must not redirect its release to
a different command; lifecycle ownership remains an activation gate.

Current agreed interaction: clicking an existing assigned command reveals/selects it
in the Commands browser; × removes it while preserving selected key/gesture/context;
replacement works immediately without reopening. Native reset shows the actual native
function name with a subtle tint, synchronized with Native / Custom / Disabled.
Expose verified native functions under a Speed Editor category, not OpenGate UI.
Drag/drop onto separate top/front single/double zones is deferred until this flow
works. Per-direction dial drop behavior is later. Native keyboard remove/reassign
failure reported in the recording remains a separate unproven regression.

The uncommitted partial-catalog exclusion workaround was archived as
`build/deferred-partial-catalog-exclusion-20261112.patch` and removed from the working
source. It was never installed; native context identity is the required correction,
not discarding valid contextual commands merely because their bare IDs repeat.
No production changes or new installation were made during this investigation.
