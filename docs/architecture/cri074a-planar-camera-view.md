# CRI074a — Validated planar Camera view resolution

Base 6cfbdddc. Owner confirmed visual preset checks; actual Editor
save/reopen blocked by missing save feature. See CRI074p2 acceptance.
Resume the shared planar rendering workstream without changing the
renderer ABI, existing dispatch, project schema or Camera behavior.

Add PlanarCameraView.h: ordinary resolved XY-to-logical affine data
(PlanarRenderView) from real Camera view matrix and vertical orthographic
size. Logical canvas dimensions supply aspect, independently of cached
native projection. No camera viewport mutation. World X/Y unchanged;
logical +Y down. Camera pan, zoom, roll and parented rig supported.
Opposite XY-facing direction reflects the mapping; no new mirror setting.
Finite view and ordered finite clips required; signed orthographic
near planes allowed. Planar geometry deliberately ignores Z/clip depth.
Only XY-normal views within 1e-5 tolerance accepted. Perspective,
isometric/dimetric, top-down XZ, ownerless and nonfinite rejected.
No automatic planar/spatial classification or fallback. Fit/DPI rounding,
explicit pass selection, missing-camera policy and renderer operation
remain separate decisions. Caller uses valid resolved values; mapping
functions are geometric (not input bounds validation); Fit helper
handles bars/half-open edges. Existing Camera float pose precision and
hierarchy lifetime constraints remain. This is not a spatial renderer.

Ten tests exercise real Camera, pan/zoom, roll, reflection, native
projection XY agreement at matching aspect, parented pose, Fit input,
preset rejection, invalid dimensions/clips/pose. No existing files
changed except acceptance doc. Native validation pending.

Developer CMD:

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Engine && salix configure && build_debug.bat SalixEngine_tests && build\Debug\SalixEngine_tests.exe --test-suite=CRI074a,CRI074p,CRI073a,CRI073b,CRI073c,CRI073d,CRI073e,CRI073f,CRI073g,*CameraBatch*,*RealmManager*,*RealmBatch*,Salix::ecs::Realm,Salix::ecs::RealmLifecycleRegression,Salix::ecs::RealmAdditional20261019,CRI068,CRI072a,CRI072b,CRI072c,CRI072d,*IRendererBatch*,*OpenGLRendererBatch*,*OpenGLTextureBatch*
```

Expected 860 cases (850 accepted + ten); native output determines final
assertions. No fresh coverage measurement. No main/tag changes.
SGS-ARCH-003 remains in remediation.

## Native acceptance

5 December 2026, ERIDU Windows x64 Debug: fast-forward
6cfbdddc..b3b5e537 (HEAD test, origin/test), Engine scope, CMake
configure exit 0, PlanarCameraView.test.cpp compiled, test executable
linked. Selected regression 860/860 cases, 3857/3857 assertions,
zero failures, 7640 intentionally filtered, doctest SUCCESS.
Ten new cases and 94 assertions over CRI074p. MSB8028 persists.
No fresh coverage measurement. No backend integration yet.

## CRI074b decision gate (proposal, not implementation approval)

Pinned source review at b3b5e537: common IRenderer exposes
draw_texture(Rect) and draw_sprite(Transform,color,flip). IRenderer3D
extends with matrix submission and camera/depth operations. SDL uses
native geometry with a provisional centered view; its set_viewport
remains a stub. RealmManager currently scopes camera binding only
for explicit spatial selection and otherwise retains legacy dispatch.
Sprite2D runtime still submits its owner Transform, color and flip.
Its existing authored pivot, offset, local rotation, inheritance and
sorting layer need a shared resolver later. The accepted view is
sufficient for an isolated direct planar draw, not runtime migration.

Propose the previously documented one-operation extension:
    virtual void draw_planar_sprite(ITexture* texture,
        const PlanarSprite& sprite, const PlanarRenderView& view) = 0;

PlanarSprite is a resolved centered unit-quad XY affine map into world
units, with tint and SpriteFlip. It is not a new interface, Element,
saved property or renderer-specific type. Define UV origin top-left,
image flips independent of geometry/reflection. Backend takes the
resolved view as-is; no PPU or Camera lookup in the new operation.
Require valid texture/backend and finite representable geometry, no
implicit fallback, preserve native state, no per-sprite viewport
changes, and use planar alpha composition without spatial depth.
Keep existing operations unchanged. First direct parity tests use
explicit logical dimensions matching the actual drawing region; Fit,
SDL viewport/scale reconciliation and clipping beyond that test scope
are separate integration gates, not presumed complete.

Propose explicit engine-owned pass intent, not an inference from
orthographic mode or renderer selection. Spatial cameras remain on
IRenderer3D, including isometric/dimetric/top-down spatial presets.
For a future explicitly selected planar pass with no authored camera,
propose a documented default framing from logical canvas and PPU;
with an explicit missing/invalid/unsupported camera, skip that pass
and report the reason instead of silently using another camera.
Existing projects keep their current dispatch until deliberate
migration; do not add or persist a project mode or fallback setting
without review. User gameplay code need not render manually.

This is a shared vtable change, requiring explicit owner approval
and a rebuild of Engine, Editor, Game, launcher and all test consumers
including mocks. Native asymmetric pixel parity and state restoration
are required before acceptance; no new renderer interface and no
silent default/no-op implementation on the common contract.
SGS-ARCH-003 remains open. No unrelated save system changes; no main/tag
changes. No build necessary for this documentation-only checkpoint.
