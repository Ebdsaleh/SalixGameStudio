# CRI076a — Integer Fit presentation and input foundation

Base 4c4368ea, CRI075b native acceptance. Pure header-only geometry
and eight tests; no existing caller migrated, no new ABI or schema.

Keep CRI073b continuous Fit unchanged. Resolve a distinct integer
drawable rectangle using exact 64-bit aspect comparison, nearest
integer nonlimiting extent (ties up), and integer centering (odd
leftover pixel on right/bottom). Reject a rounded zero extent.
Integer rasterization cannot always maintain mathematically exact
aspect; use actual per-axis effective scale for both drawing and
input. No assumption that native scaling must be identical on axes.

Use top-left drawable origin for SDL, bottom-left origin for GL
(calculated from actual drawable height). Adapt the original logical
Camera view to region-local drawable pixels by multiplying affine
rows/offset by effective scale, with extent equal to native region.
Do not add the viewport origin to the adapted view: native viewport
owns it. Keep original logical view for inverse input. Window input
uses actual independent window-to-drawable ratios, rejects bars and
half-open edges; caller supplies correct dimensions and coordinate
space (not ImGui panel coordinates). Factory-generated snapshots
required. Not a native setup or resize callback; no OS queries,
viewport binding, scissor/clear changes or SDL scale reconciliation.
SDL set_viewport is still a stub; reconcile that deliberately in
native presentation integration. No assertion of complete DPI or
Fit native behavior. Existing matched-region draw paths unchanged.

Tests: exact and odd-size Fit, rounding, input rejection, independent
DPI ratios, real rolled Camera roundtrip, invalid/mismatched input,
large integer dimensions. Native verification pending.

## Caller integration decision gate

The accepted resolver provisionally ignores both scale and rotation
when use_entity_rotation=false to match existing Editor. Recommend
that a new explicitly planar pass inherit scale even when rotation
is disabled, so scaling an Entity resizes its Sprite2D. Exact
hierarchy signed-scale policy requires review, especially for shear,
negative scale and spatial tilt. Do not silently change accepted
resolver or legacy project appearance. Explicit engine-owned pass
selection (not inferred solely from orthographic or backend), default
framing only when no authored camera is selected, reject invalid
explicit camera. No persisted mode setting without owner review.
Other RenderableElements and spatial rendering must be preserved
during migration. No audit closure or Ghost Test yet.

Developer CMD:

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Engine && salix configure && build_debug.bat SalixEngine_tests && build\Debug\SalixEngine_tests.exe --test-suite=CRI076a,CRI075b,CRI075a,CRI074c,CRI074b,CRI074a,CRI074p,CRI073a,CRI073b,CRI073c,CRI073d,CRI073e,CRI073f,CRI073g,CRI071,*Sprite2D*,*CameraBatch*,*RealmManager*,*RealmBatch*,Salix::ecs::Realm,Salix::ecs::RealmLifecycleRegression,Salix::ecs::RealmAdditional20261019,CRI068,CRI072a,CRI072b,CRI072c,CRI072d,*IRendererBatch*,*OpenGLRendererBatch*,*OpenGLTextureBatch*
```

Expected 1079 cases. No full coverage run, no main/tag changes.

## Native acceptance

5 December 2026 ERIDU, HEAD test/origin/test 5269fd81, Engine scope.
Configure successful and incremental build successful; this log
does not show a fresh compile of the math translation unit.
1079/1079 selected tests, 5722/5722 assertions, zero failures,
7461 intentionally filtered, doctest SUCCESS. Eight new cases and
96 additional assertions. MSB8028 persists. Accept mathematical
Fit foundation, not native viewport or actual DPI integration.
No fresh coverage measurement. Proceed to isolated native viewport
validation without changing the project/pass or inheritance policy.
