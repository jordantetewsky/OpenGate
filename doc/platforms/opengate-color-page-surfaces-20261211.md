# Fairlight and Color paint surface evidence

Retained Resolve widget captures identify **FL Timeline** as `UiFLTimelineView`.
The Color page has `m_pColorTimeLineForm` with class
`UiVSRMiniTimelineContainerImp`, and a separate `thumbnailView` with class
`UiVSRWidgetContainerImp`. The Color page inventory also shows the corresponding
`frameTimelineClips` and `frameThumbnailView` containers. These are distinct
from the existing Edit paint adapter's `frameConformTimelines` and
`m_TiTimelineView` view.

The branch should read the existing native clip-instance paint on each surface.
Before adapting the renderer, capture the actual item association and paint
primitive on the relevant native page while a known painted clip is visible.
Measure a page return and thumbnail/filter changes as well as the first open,
since a visible row index and cached thumbnail identity cannot own an assignment.
Fairlight audio and the Color clip strip can present the same definition through
different native paint primitives. A page visit must perform no paint writes.

The compatible-view adapter now attaches the existing read-only paint overlay
to Fairlight's proven view class or a graphics viewport inside the known Color
clip containers. It uses the same clip assignment reader as Edit and preserves
the native viewport and input path. The file-backed fixture verifies Edit →
Fairlight → Color → Edit, reusing the exact assignment with one original
history event. It models compatible graphics views, without standing in for
the actual Color thumbnail renderer.

The retained Color page capture also names `UiMiniTimelineWidget m_pTimeLinePnl`
and `UiVSRWidget vsrWidget`. The existing page inventory now records whether
these surfaces and `FL Timeline` actually expose a graphics view and scene.
These fields are read-only. A surface with a different native renderer needs
its own measured adapter. Live Fairlight and Color paint remain open.
