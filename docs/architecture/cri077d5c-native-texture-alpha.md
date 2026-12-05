# CRI077d5c — Native texture alpha and tint composition

Base 30b5469c accepted. Test-only gate with real SDL/OpenGL, explicit
planar Designer and independent Portal targets. Extend the native
overlap contract using a generated lossless 8x8 RGBA PNG, white RGB
and alpha quadrants 0,128,255,64, over an opaque green sprite. The
top sprite is blue-tinted and has higher sorting layer and farther Z.
Use actual asset loading (stb_image), no new runtime dependencies.
The embedded PNG is generated for this fixture; no repository assets
are changed. Mandatory collider overlays are hidden in fixture only.

Four flip combinations at each of two tint alpha values (1 and .5)
give eight frames and 32 interior samples per panel. Check independently
against expected source-over RGB (effective alpha = texel alpha times
tint alpha, tolerance two RGB levels), and compare panels. Verify
geometric picking deliberately selects the top authored quad even
at transparent texels, in contrast to zero tint-alpha rejection
already tested in d5a. Also verify background and renderer/camera
state preservation in each frame.

FBOs are RGB, so no output alpha-channel contract is implied. This
does not change picking to per-texel alpha, test texture filtering
edges, out-of-range Z, adversarial GL state or FBO failure recovery.
No production or vendor changes. Native validation pending.
Expected focused 23 and full 1194 test cases. No fresh coverage.

## Native acceptance — CRI077d5c

5 December 2026 ERIDU Windows x64 Debug, bdfd2e96. Pull,
configuration and Editor test build succeeded. Focused 23/23 cases,
1294/1294 assertions, 1171 intentionally filtered. Full Editor
1194/1194 cases, 7827/7827 assertions, zero failed/skipped. +1 case
and +489 assertions relative to d5b. Native PNG load, all eight
flip/tint frames, interior RGB and geometric picking accepted.
No fresh coverage or audit closure.
