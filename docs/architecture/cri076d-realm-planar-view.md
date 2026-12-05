# CRI076d — Explicit Realm planar Camera presentation

Base 36238c72, CRI076c native acceptance. Connect existing Realm
selection, Camera mathematics, Fit and scoped native presentation.
Only call after explicit Engine-owned planar pass selection. No
automatic dispatch from orthographic mode or backend. No existing
callers migrated. No new virtual interface, persisted mode, or
inheritance change.

RealmPlanarViewResult reports SelectedCamera, DefaultFraming,
InvalidSelection or InvalidView, and holds a value snapshot only.
Resolve selected entity ID fresh, reject missing/noncamera/purged
entity or mismatched owner; selected Camera visibility/active flag
not required, consistent with CRI073c. Invalid view (perspective,
tilt, malformed parameters or invalid pass dimensions/density) skips
presentation. No fallback on invalid explicit selection. No selection
uses existing bottom-left initial framing at explicit PPU. Neither
creates a Camera nor alters authored properties or world positions.
Camera-free PPU affects framing; selected Camera size independent of
PPU. No camera pointer persists. The explicit present_planar_realm
wrapper returns resolution and optional submission result separately;
view is suitable for input math only after successful presentation.
No target clear on invalid selection/view, no implicit spatial
fallback. Existing native restrictions remain.

Six resolver/dispatch cases plus two native cases exercise actual
selected Realm Cameras on both backends, roll, invalid explicit
selection without clear, and default framing. Native fixtures use
the accepted CRI076c authored sprite and target. No existing tests
removed. Native validation pending. No actual OS DPI event delivery,
SDL raw-coordinate resize lifecycle, caller migration or Ghost Test.
Before migration, settle scale inheritance and persisted pass intent
with owner. No coverage rerun or audit closure.

Developer CMD:

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Engine && salix configure && build_debug.bat SalixEngine_tests && build\Debug\SalixEngine_tests.exe --test-suite=CRI076d,CRI076c,CRI076b,CRI076a,CRI075b,CRI075a,CRI074c,CRI074b,CRI074a,CRI074p,CRI073a,CRI073b,CRI073c,CRI073d,CRI073e,CRI073f,CRI073g,CRI071,*Sprite2D*,*CameraBatch*,*RealmManager*,*RealmBatch*,Salix::ecs::Realm,Salix::ecs::RealmLifecycleRegression,Salix::ecs::RealmAdditional20261019,CRI068,CRI072a,CRI072b,CRI072c,CRI072d,*IRendererBatch*,*OpenGLRendererBatch*,*OpenGLTextureBatch*
```

Expected 1095 cases (1087 + eight). No shared vtable change.

## Native acceptance

5 December 2026 ERIDU, HEAD test/origin/test 3bb2f08c. Engine
configure exit 0; PlanarPresentationPass.cpp, RealmPlanarView.test.cpp
and both native renderer test units compiled and linked.
1095/1095 cases, 6440/6440 assertions, zero failures, 7461 filtered,
doctest SUCCESS. Eight additional cases and 235 assertions.
MSB8028 persists. Accept explicit Realm Camera presentation in
tested regions. No fresh coverage measurement or caller migration.
