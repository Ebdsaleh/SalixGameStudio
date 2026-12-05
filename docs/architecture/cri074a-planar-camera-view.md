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
