# Mixed-page shortcut context follow-up

Installed ca505c1 logs show backtick arriving at Qt and being blocked by
FusionWidget.fuHotkey_GLView_Viewer_Unview_All. The persisted active preset also
assigned the same key to FusionWidget.fuHotkey_FuFrame_Tool_ViewClear and
FairlightTimeline.editLinkClips. Jordan confirmed hovered maximize works after
clearing the conflicting assignments. No mappings were changed by this agent.

A proposed narrow Edit-page exemption passed fixtures, but Jordan clarified the
future goal: removable panels from every page and mixed-page surfaces. A page-only
exception is not a sufficient general policy. The proposal is saved as a local
build/macos/proposed-fusion-conflict-exemption.patch for research, and production
source remains unchanged. It is not installed, merged or a recommended fix.

Prefer a unique assignment for globally reachable hovered maximize. Future
reused bindings need verified active/target-panel context, native dispatch
ownership and visible conflict reporting. Do not discard native commands or
assume a panel is inactive solely because another page is the workspace shell.
The footer work does not change shortcut mappings or conflict policy.
