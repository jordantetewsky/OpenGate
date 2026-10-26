# Floating Source blink investigation — October 26

Navigation checkpoint merged/pushed to personal/main as 6833b68. Installed helper
remains c7920d6-dirty. Jordan reports successful native loading/reveal but a brief
floating Source interruption. Keep Timeline compressed on load, maximized Mixer
clipping, proper panel boundaries and built-in Resolve Layout corrections open.
Mixer crash evidence is preserved separately under build/macos/mixer-crash-20261026;
ResolveDebug records signal 11 while recalling Mixer via setHiddenByUser/showPanel.
Do not conflate that with Source blinking.

Latest session visible-Source double-clicks 895, 990, 1024, 1058, 1092, 1126 and
1160 show activation/reordering without top-level Source Hide/Show. Older traced
floating controls likewise lack Source presentation hide/show around loading.
This narrows the question but does not prove a particular GPU/stack mechanism.

A bottom-to-top native ordering hypothesis was tested with real native windows.
Both the original and proposed top-to-bottom sequence passed intermediate-order
checks. A follow-up owned Qt::Tool Source activation control also stayed above
main before and after the queued hierarchy work. The hypothesis was not reproduced;
the proposed production reorder was removed. Do not install it as a proven fix.
Logs: window-order-before-run.log, window-order-after-run.log,
window-activation-control.log under build/macos.

The remaining candidate is read-only diagnostics. SourcePresentationTrace owns a
750-ms, maximum-256-sample capture of Source subtree/ancestor presentation events
and native window-order snapshots following Media Pool pointer input.
ViewerDiagnostics provides the existing Source identity; InteractionDiagnostics
connects the input boundary. No clip loading, panel state, command replay, native
method invocation, geometry or visibility writer is added. It uses shared core
and existing platform adapters; Windows adapter review found the same bottom-up
raising pattern but neither Windows runtime behavior nor a Windows repair is claimed.
Qt paint events do not prove GPU frame presentation.

The event observer is registered once, not during event dispatch: the fixture
caught duplicate observation in the initial registration approach and the final
trace-on/off checks pass, including native input count and retained geometry and
native handle identity. Universal macOS compilation and bootstrap checks pass.
No new installation, merge or push of this diagnostic branch has occurred.

Candidate receipt and review patch: build/macos/blink-diagnostic-candidate.
Precise next live test after candidate-specific installation authorization:
ordinary launch, Source already visible and floating, double-click clip A then B.
Confirm the picture changes and whether the frame/title or only the contents blink.
No layout reset or repeated layout tour. The candidate is diagnostic, not a
claimed blink repair. Native-entry contract remains unchanged; previous loading
and recall acceptance stands, uninterrupted presentation remains open.

## Authorized diagnostic installation

Jordan authorized this candidate. Resolve was verified closed before installation.
Installed e4f3901-dirty; all 4 bundle files match and all 24 protected
settings/preferences are unchanged. This supersedes the earlier uninstalled state.
Receipt: build/macos/blink-diagnostic-install/receipt.json. Recovery transaction:
/Library/Application Support/CineWaltz/OpenGate/Transactions/070CE60F-01CD-42DC-884C-0351DD337753
No blink repair or new live acceptance is claimed. Ordinary launch enables the
bounded capture; no special environment flags are needed.

## Live floating/docked comparison and bounded repair candidate

Jordan confirms blinking while floating and no blinking while docked. Diagnostic
session 9c4851c9-ee06-4757-94af-2864d1fafca7 (e4f3901-dirty) is copied to
build/macos/blink-live-20261026/session.jsonl. There are 24 bounded captures with
no dropped samples. Floating first-press captures 1082, 1122, 1158, 1194, 1288
and 1325 begin with UiMainWindow ahead of unboundFloating_widgetEditSourcePlayer.
In five of these, the next event-turn snapshot still has main ahead; the capture
ends with Source ahead. These are sampled order transitions, not exact measured
blink durations. Floating load captures contain paint/activation activity without
Source Hide/Show, Resize, ParentChange, WinIdChange or PlatformSurface transitions.
Docked controls have one main-window host. The evidence supports a temporarily
covered floating host, not an established clip-rendering failure.

The original native-adapter ordering-sequence experiment remains withdrawn.
A second experiment applying order directly inside WindowActivate failed the
native regression: native activation could reorder afterward. It too was removed.
The final candidate keeps activation coalescing and the existing native ordering
implementation. WindowHierarchy finishes its already-pending stacking decision
at managed pointer-press delivery, after native activation. It stops that pending
timer, calls the existing apply path once, then returns false to deliver the
original input. No replay, second state owner, new keep-showing timer or visibility
write is added. A scoped guard covers normalization and ordering against reentry.

The same pointer-boundary fixture fails on the original scheduler and passes on
the repaired scheduler. It verifies exactly-once native pointer delivery, retained
Source geometry/visibility, hidden-window exclusion, Source/main order and external
window focus. Existing native panel-session checks pass, including group order,
pinning, hidden state and modal/Workflow behavior. Logs: blink-pointer-before.log,
blink-pointer-after.log and blink-pointer-panel-sessions.log. These establish the
boundary change, not live blink acceptance. The next live test remains visible
floating Source, double-click A then B, actual picture changes and no flash.

Parity: WindowHierarchy is shared by Mac and Windows; no Mac-only command/reveal
policy was added. Both native order adapters retain their existing interfaces and
mechanisms. Windows compilation/runtime remains unverified and is not implied by
Mac fixture passes. SourcePresentationTrace is shared and now samples full native
order only at host transitions, not each child's propagated activation event;
this reduces diagnostic distortion, not product speed optimization.

Organization review: WindowHierarchy retains its sole ordering responsibility;
SourcePresentationTrace owns bounded read-only evidence. ViewerDiagnostics and
InteractionDiagnostics only connect existing Source identity and input delivery.
Platform adapter additions are test-only observers; their production order logic
is unchanged. The installed diagnostic is unchanged until Jordan authorizes this
separate behavior candidate. No new merge or push of this branch is authorized.

Final local checks: universal macOS helper build and bootstrap pass; assembled
custom-view navigation/first-open/Native-return suite passes; interaction capture
checks pass with loading trace on and off. Logs: blink-pointer-build.log,
blink-pointer-io.log, blink-pointer-navigation.log, blink-pointer-trace-on.log and
blink-pointer-trace-off.log. Live no-blink acceptance and Windows execution remain
pending. The source is checkpointed locally; no candidate installation yet.

## Authorized behavior-candidate installation

Jordan authorized installation of 0f092e38559f9e719c3c24942d5ebb81d0688c6d.
Resolve was verified closed. All four installed payload files match the clean
checkpoint; all 24 protected settings/preferences remain unchanged. Receipt:
build/macos/blink-repair-install/receipt.json. Recovery transaction:
/Library/Application Support/CineWaltz/OpenGate/Transactions/20E2CEBB-C644-4FEF-9E87-1A1531730433
Actual floating no-blink acceptance is pending. Ordinary launch; test visible
floating Source by double-clicking A then B, verifying both pictures and continuity.
No merge/push of the blink branch and no Windows runtime acceptance.

## Live repair result and deferral

Jordan reports 0f092e3 feels no different and authorizes moving on to Mixer,
with blinking deferred as polish. Do not merge this ineffective behavior repair.
The requirement remains open; retain this isolated branch and evidence. Accepted
loading/Source recall/Match Frame/Find fixes remain merged and pushed on main
6833b68. Mixer work starts separately from that accepted checkpoint. The installed
0f092e3 payload is not changed merely by switching source worktrees.
