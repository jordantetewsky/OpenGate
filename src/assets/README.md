# Application artwork

OpenGate's placement artwork is the open gate and directional arrow. Runtime vector
painting lives in `src/core/panelplacementglyph.h`; `opengate-symbol.svg` is the static
outward-arrow rendition for application icons. The Windows generator reads that SVG
and writes `opengate-*.png` and `src/platforms/windows/resources/opengate.ico`.

The legacy `unbound-symbol.svg`, PNGs and `unbound.ico` are retained with their MIT
notices for source/history attribution. OpenGate's current icon resource and placement
controls must not use that artwork, respecting Wolfgang Woehl's request for a distinct
visual identity. Native Resolve icons/content remain Resolve's own controls.

Windows branding source changes require a real Windows build before distribution.
