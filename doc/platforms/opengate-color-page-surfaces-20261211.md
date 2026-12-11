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

This is read-only discovery from retained captures. No page adapter, fixture,
install candidate or live rendering result follows from the surface inventory.
