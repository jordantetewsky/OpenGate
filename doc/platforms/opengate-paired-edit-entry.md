# Paired Edit entry points

December 24, 2026 · Design proposal for a later candidate

## First launch

OpenGate opens on the familiar Resolve Edit layout. The footer shows two adjacent Edit destinations, with OpenGate selected. The user can begin editing immediately and discover movable panels by dragging a title.

- **Edit** keeps Resolve’s existing icon and opens the native layout. This is the locked workspace.
- **OpenGate** sits immediately to the right of Edit. Its original icon pairs an editing timeline with an open shackle. Use the footer’s existing spacing, active underline, hover behavior and accessible labels. Only one destination is selected.

The two buttons go to the same Resolve Edit page and the same project. They select different layouts. Clicking either while already on Edit should switch layouts directly, without a round trip through another page.

## Navigation and visibility

Keep every existing route into Edit, including native page shortcuts, Workspace → Switch to Page, existing OpenGate workspace commands and saved arrangement choices. Inventory those routes before changing their behavior. A shortcut or menu item that explicitly names an arrangement should still open that arrangement.

Add **OpenGate** directly below **Edit** in Workspace → Show Page, checked by default. This checkbox controls visibility of the OpenGate footer button. It should never switch layouts or erase a workspace. Keep the existing Show Page Navigation behavior and support the same button in mirrored footers. Hiding the button must leave an existing route into OpenGate available.

The behavior of a generic Edit shortcut or return from another page still needs a decision. Preserve the existing route until that choice is settled.

## Remember the working layout

Reuse the existing Edit workspace state, restoration controller and native page navigation. PageWorkspaceState already saves the last managed view independently of the preset name. Before leaving OpenGate, checkpoint the actual working arrangement, including unsaved panel moves, groups, visibility and sizes. Returning through the OpenGate button should restore that checkpoint whether it came from a named layout or an unnamed custom arrangement. A page switch must never update a saved preset.

First use falls back to Resolve Layout. Later launches should respect the last active destination and its working state. Test both a modified named arrangement and an unnamed one across page changes and restart.

## Native Edit boundaries

Native Edit should feel like Resolve with three OpenGate additions.

- Temporary panel minimize and maximize, with restoration to the same native geometry.
- Track lane tints.
- Custom clip colors and their display settings.

Release managed layout ownership when entering native Edit. Keep native panel placement, navigation and controls under Resolve’s control. OpenGate title dragging, detaching, grouping and docking belong in OpenGate only. A drag in native Edit must never silently enter the movable workspace.

This changes the existing native-entry contract, especially clauses 5 and 12 in opengate-native-entry-flow-acceptance.md. Before implementation, settle the treatment of the extra OpenGate header and Panels controls in native Edit, then revise the acceptance flow explicitly.

## Acceptance for a future branch

Test first launch, both footer buttons, all prior Edit entry routes, Show Page visibility, mirrored footers, narrow windows and keyboard navigation. Switch back and forth with unsaved changes, then restart. Verify native panel actions restore exactly, native drags stay native, and both layouts display the same clip paints and lane tints. Compare native Edit against an unmodified Resolve session for layout, focus and input behavior.
