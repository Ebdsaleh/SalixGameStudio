# CRI077d2 — Shared planar sprite geometry in the Designer

Base fbbb2d0a, CRI077d1/d1a native accepted. For explicit Planar2D
YAML projects the Designer now resolves sprite geometry with the
same Engine resolver and descriptor PPU as gameplay and Portal.
It deliberately retains its spatial authoring camera (including
perspective), viewport aspect, existing collider picking, gizmos,
grid and diagnostics. This is an authoring representation, not
a second gameplay Fit pass. Adapt the centered resolved XY quad
to the spatial matrix draw, preserving owner world Z for editing;
apply texture reflection around the resolved center, not the pivot.
Stable layer order; same resolved tint clamp. No global PPU changes.
Legacy/Spatial keep their original geometry and queue unchanged.

Designer intentionally displays the valid sprite subset even when
other visible renderables or invalid sprites make the Realm
incompatible with gameplay. Mark the frame incomplete and overlay
a notice. No legacy sprite fallback on invalid planar geometry
or settings. The Portal remains the authoritative whole-Realm
gameplay preview. No new interfaces, persisted data, or Engine changes.

Four Editor cases: descriptor density, top-left pivot, reflection
and camera preservation; hierarchy signed scale and stable sorting;
incomplete content/recovery and invalid density; Legacy/Spatial
unchanged. Headless matrix submission evidence only for Designer;
native GL pixel comparison for this spatial adapter remains pending.
Expected full Editor suite 1171 cases. Native build/regression pending.

Remaining Designer policy: decide the dedicated planar authoring
camera/grid, clipping/depth/alpha and interaction semantics before
claiming visual parity. Current spatial overlays, picking and gizmos
are deliberately unchanged; the XZ grid and spatial depth behavior
are not a planar gameplay contract. Authored Realm conversion and
Ghost Test follow; no coverage rerun or independent audit closure.


## Native acceptance of CRI077d2

5 December 2026 ERIDU Windows x64 Debug, 99c43301.
Both incremental configuration/build stages completed successfully
(SalixGameStudio and SalixEditor_tests). Full Editor regression:
1171/1171 cases, 6533/6533 assertions, zero failed or skipped,
SUCCESS at 18:48:55. Four additional cases and 68 assertions.
The separate configure transcript still refers to 18:17; the
new build transcript contains both successful reconfigurations.
Accept the geometry and compatibility contract only. No fresh
coverage measurement or native Designer pixel proof in this run.

## CRI077d2a — Native matched-view comparison

Tests-only next gate: render the same live preview Realm through
actual Designer and Portal FBOs with a matched XY orthographic view,
descriptor PPU distinct from renderer PPU, and an asymmetric four
quadrant BMP. Sample all four quadrants for each flip combination,
check the off-centre authored pivot and distinct backgrounds, and
preserve gameplay Camera selection/projection, Editor projection,
density and framebuffer binding. One additional case; expected
1172 full Editor tests. Native execution pending. This is bounded
opaque sprite parity, not a general proof of spatial/planar visual
equivalence, depth, alpha blending, DPI, or interaction parity.

Next proposed authoring policy: use an XY orthographic authoring
camera with independent pan/zoom and an XY grid for the explicit
planar editing mode, no gameplay Fit bars in the Designer; do not
change the gameplay Camera. Keep spatial editing available as an
explicitly separate mode, preserve existing Legacy/Spatial paths.
Picking/gizmo plane and overlay/depth policy need separate validation.
No production policy change in CRI077d2a.


## CRI077d2a native failure and CRI077d2b fixture isolation

5 December 2026 ERIDU Windows x64 Debug, 68b59c69. Incremental
configure/build succeeded. Full Editor regression: 1171/1172 cases,
6730/6750 assertions, 1 failed case, 20 failed assertions, zero
skipped. All failures in the new native comparison at the shared
RGB helper. Channel errors are 255; grouped by flip 0/1/2/3,
counts are 4/6/6/4. Prior accepted tests all passed.
The separate previous configure log is older (17:51, Engine);
the current build transcript confirms successful configuration.

Source inspection: Entity automatically adds a BoxCollider of unit
size, including the Camera entity. Designer draws visible colliders
with green GL_LINE triangles, while Portal does not draw overlays.
The exact failure counts at quadrants 1 and 2 are consistent with
green overlay contamination: both expected-vs-actual and cross-panel
comparisons fail when expected is not green. The original helper
did not identify the panel or actual RGB, so this is a strong source-
supported diagnosis, not direct confirmation of sampled colours.
Hide both automatic colliders in the sprite-only fixture, retain
every original sample, expected colour, flip and tolerance, and
label comparisons with actual/expected RGB, sample coordinates and
channel. Four added assertions for collider presence and visibility.
No production change. Native rerun pending; expected 1172 cases,
6754 assertions, zero failures/skips. Do not accept pixel parity
until the corrected test passes. Visible overlays and interaction
remain distinct validation work; no fresh coverage or audit closure.

## CRI077d2a / CRI077d2b native acceptance

5 December 2026 ERIDU Windows x64 Debug, 684da83d. Configure and
Editor build succeeded; focused CRI077d2a: 1/1 cases, 221/221
assertions (1171 intentionally filtered). Full Editor: 1172/1172
cases, 6754/6754 assertions, zero failed or skipped. Both native
GL executions passed, with unchanged original RGB samples and
threshold. Fixture-only collider isolation resolved all 20 failures.
Accept bounded opaque sprite parity, not general overlay parity.
Standalone configure log remains from 18:17; incremental configure
success is recorded in the current transcript. No new coverage.
