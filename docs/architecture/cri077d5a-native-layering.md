# CRI077d5a — Native planar layering and tint-alpha gate

Base 4fbbf050 accepted. Test-only native SDL/OpenGL integration. Reuse
existing shader and temporary-directory setup and independent Designer/
Portal FBOs. Enter actual explicit planar authoring camera mode; match
gameplay camera XY center and ortho height without modifying gameplay
projection. Hide mandatory collider overlays in fixture only. Use an
opaque white texture with RGB tint and authored identities for picking.

Three overlapping sprites inserted high, low, high layer with different
world Z (all inside editor clip range). Verify seven successive scenarios:
stable tie, half tint alpha, zero tint alpha, hidden sprite, changed layer,
hidden owner/recovered sprite, new top layer. Sample center and background
of each FBO, compare independently against expected RGB with <=2 levels
rounding tolerance, and compare panel outputs. For the same screen pixel
check the actual Designer geometric picking path and selected live owner.
Check PPU, FBO binding, editor/gameplay projections, active camera and
realm main-camera ID. No production changes or new mocks.

This gate tests ordinary default GL state and uniform tint alpha, not
texture-alpha holes, adversarial GL state, clipped Z disagreement, or
physical desktop UI. Geometric picking intentionally selects partially
transparent quads and ignores zero tint alpha; per-texel alpha picking
is not implied. Native texture-alpha and viewport/aspect/lifetime
edge cases remain separate. Expected full Editor 1191 cases, focused
20 with previous five suites. Native validation pending. No new
coverage or audit closure.

## Native acceptance — CRI077d5a

5 December 2026 ERIDU Windows x64 Debug, a7d86781. Pull, configure
and SalixEditor_tests build succeeded. Focused: 20/20 cases, 777/777
assertions, 1171 intentionally filtered. Full Editor: 1191/1191 cases,
7310/7310 assertions, zero failed/skipped. +1 case and +198 assertions
relative to d4c1. Accept seven native overlap/tint-alpha scenarios
and geometric picking contract within tested conditions. No new coverage.
