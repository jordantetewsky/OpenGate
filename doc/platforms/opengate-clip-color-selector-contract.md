# Clip Color Selector interaction contract

December 23 design discussion. This branch records the interaction before
implementation. The performance and live damage repair candidate remains
independent. Native reference: the Cut page Speed Editor Audio Level/Mark
rotary marker-color selector, documented in Blackmagic's Resolve 17 New
Features Guide, page 54. The clip selector uses OpenGate's own visual design.

## Entry and lifetime

One `Clip Color Selector` command is discoverable through Keyboard & Panels
Customization, Speed Editor Customization and Trackpad Physics, using the
existing command catalog and registration path. The command owns a single
selection session on the focused Edit or Fairlight timeline with selected
clips. It does not open a separate project or modify a selection merely by
opening. A page change or loss of the captured clip targets cancels the session.

- Held keyboard activation keeps the selector open until key release,
  regardless of trackpad contact lifts or mouse-wheel inactivity. Release
  commits the highlighted paint, unless the session was already canceled.
- A normal key press or a configurable opening swipe can latch the selector
  open. Finger release does not commit in this mode.
- Browse with horizontal swipes, circular jog, the physical Speed Editor jog
  wheel, two-finger scroll, middle-mouse wheel or the left/right arrow keys.
  Direction follows the saved Color Manager order. Moving between input
  devices preserves selection and browse position.
- A fresh deliberate down swipe, Return or explicit swatch confirmation
  commits. A fresh up swipe, Escape or outside click cancels. A held key's
  eventual release after cancellation cannot commit anything.
- A rotation keeps its browsing axis across tangent changes and pauses until
  the fingers lift. Confirm/cancel requires a new vertically admitted gesture,
  with the classifier's independent threshold, to prevent a circle from
  triggering either action.

## Palette presentation and paint

Show a shallow arc of rectangular paint swatches with small gaps above the
Timeline. The centered swatch is the focused color. Earlier colors arc left
and upward, later colors arc right and downward. Show neighboring colors,
category and selected preset name; retain the same category and preset order
as Color Manager, including gradients and textures. Reuse ColorPresetPaint
and the existing committed palette traversal. Virtualize the visible swatches
rather than drawing all 128 presets per input sample. Animate only the strip
position from the continuous browse input. The Gesture Monitor can project
this same selection state without owning a duplicate selection.

Remember the last committed preset by its stable ID in user settings. Reopening
starts there even if the palette was reordered or the preset renamed. A removed
preset resolves to an available adjacent choice. A canceled session does not
replace the last committed ID. Cycling continuously in either direction should
wrap through the palette order.

Preview the selected swatch on the actual captured Timeline clips immediately.
The temporary presentation override must use the existing clip color binding
owner and damage notification path; it cannot write project metadata or
produce one Undo operation on each swatch change. Confirmation uses the
existing native clip assignment backend exactly once. Undo restores each clip's
original color. Cancel drops the temporary overlay and restores the individual
original appearances, including for a mixed-color selection. Unsupported
translucent colors stay visibly unavailable under the current native paint
contract. Native thumbnails, waveform, labels and playhead remain visible.

## Implementation boundaries and acceptance

- The selector session owns only temporary target identity, palette cursor,
  confirmation/cancellation and remembered ID. Its painter owns drawing and
  hit testing. Existing Color Manager remains the only palette definition owner.
- Edit uses the existing clip assignment backend and projected native paint
  damage. Fairlight must verify actual clip target identity, paint and Undo
  before enabling the same command there; lane/track painting is a different
  operation.
- The keyboard, physical Speed Editor and Trackpad runtime forward activation
  and browse/confirm/cancel to a single session. Reuse the existing physical
  jog interception and explicit gesture axis recognition; release their input
  ownership on confirm, cancel, page departure and quitting. Normal shortcuts
  and Timeline Jog resume immediately afterward.
- Verify actual command discovery in all three customization surfaces, key-down
  and key-up lifetime, repeated direction changes, circular safety, palette
  ordering/reordering, mixed-color cancel, every input route, live native
  preview and exactly one persistent Undo transaction. Do not expose a
  placeholder command or claim Fairlight acceptance before its adapter works.
