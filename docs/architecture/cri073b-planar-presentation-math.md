# CRI073b — Pure planar framing and Fit presentation mathematics

Base 7c65df90; main remains fb4f6552. CRI073a native acceptance recorded.
Continue the owner's approved rendering workstream and coordinate
direction. Add a standalone math header and nine focused tests.
No modification to existing Transform, Camera, SDL, OpenGL, ImGui,
project descriptors, shader or renderer interfaces.

## Scope and conventions

Fit separates a positive logical canvas size from a positive drawable
size. Scale is min(drawable width / logical width, drawable height /
logical height). Center the scaled extent, preserving aspect ratio.
The result is a continuous double-precision viewport, not a rounded
native integer rectangle. Example: 640x480 into 1920x1080 yields
scale 2.25, extent 1440x1080 and origin (240,0). Invalid or minimized
dimensions return no result.

Logical and drawable coordinates have top-left origin, Y down. Forward
mapping is geometric (can include edges/outside). Input inverse rejects
bars and nonfinite coordinates; content bounds are half-open (left/top
included, right/bottom excluded). Callers must provide actual drawable
coordinates; no OS window, DPI, SDL logical-coordinate or ImGui input
adapter is implemented here. Use FitViewport values from the factory.

PlanarView holds an axis-aligned center and extent in world units and
a logical canvas extent. Initial framing places a chosen world point at
the bottom-left of the canvas. Example origin (0,0), logical 1280x720,
PPU 100 => extent (12.8,7.2), center (6.4,3.6). This is a camera framing
choice, not a moving world origin. World is X right/Y up in both
currently supported coordinate conventions. Invalid dimensions, density,
or nonfinite initial origin/derived extent or center are rejected.
The subsequent geometric maps assume valid finite view/point inputs,
with positive extents; they do not clip points outside the canvas.
Moving the view changes center; zoom changes extent, not asset PPU.
Do not conflate continuous lower boundary y=height with a valid
last screen pixel. No integer viewport rounding policy is finalized.

Nine cases test landscape/pillarboxing, matching/portrait, odd sizes,
downscale, minimized sizes, inverse pointer mapping and exclusion of
bars/edges, bottom-left framing, camera movement and zoom, compositional
world/drawable round trips across resize, invalid view inputs. These
are pure math tests, not actual camera or DPI integration tests.

## Native validation (Developer CMD)

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Engine && salix configure && build_debug.bat SalixEngine_tests && build\Debug\SalixEngine_tests.exe --test-suite=CRI073a,CRI073b
```

Expected 16 cases (7 previous + 9 new). No native renderer consumers
changed, so the already accepted 185 renderer tests need not be rerun
for every isolated math addition. Rerun them at integration gates.
No full coverage baseline, Editor or Game regression required.
Native validation pending.

## Next

Review real Camera selection/lifetime and shared planar view
integration. Establish how to pass a resolved view through the existing
rendering contract before changing an ABI. Actual drawable/window DPI
conversion, integer viewport rounding, rotated/mirrored views, sprite
pivot/offset and stable ordering remain tracked. Keep Editor navigation
and existing authored Realms safe. No new interfaces or project setting
schema approved by this batch. ISDLRendererAccess remains provisional;
SGS-ARCH-003 remains in remediation, all other audit findings queued.

## Native acceptance

ERIDU console and separate configure log, 3 December 2026:
fast-forward to 4294ccf2 (HEAD test, origin/test), configure exit 0,
Windows x64 Debug build successful, PlanarPresentation.test.cpp
compiled. CRI073a and CRI073b: 16/16 cases, 345/345 assertions,
zero failures, 8445 intentionally filtered, doctest SUCCESS.
MSB8028 persists. No fresh pixel test or coverage measurement.
