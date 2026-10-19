# Destination order query experiment

The drag resolver needs the current front-to-back order of known Qt windows under the pointer, including non-dockable occluders. Its previous query materializes a metadata dictionary for every on-screen system window, then filters by process.

This branch adds an ID-only native query using Apple's `CGWindowListCreate` and filters the returned current IDs against the resolver's existing candidates. No metadata, image capture, stale order cache, changed drop regions or skipped pointer updates are introduced. The reference metadata query remains available for diagnostics and test comparison. CoreGraphics returns raw window IDs in this array, not CFNumber objects.

Reference: https://developer.apple.com/documentation/coregraphics/cgwindowlistcreate and the installed SDK's CoreGraphics/CGWindow.h.

Panel-session and responsiveness fixtures compile. Added displayed assertions compare candidate order against the metadata reference after establishing native presentation. Execution, occlusion acceptance and timing comparison require Resolve closed. This experiment is not yet integrated or installed; no speed improvement is claimed.

Displayed validation (2026-10-19): the panel-session suite passed, including ID-order parity and docking/occlusion behavior. The unchanged responsiveness fixture passed functional assertions but failed frame-budget assertions: approach 17.485 ms p95, commit 26.978 ms, viewer 19.411 ms. This single run does not demonstrate a speed improvement over the metadata query. Report: `build/macos/responsiveness-id-query.json`. Keep this experiment excluded from integration until a benefit is established without correctness loss.
