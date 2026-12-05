# CRI075b — Synchronous shared planar Sprite2D pass

Base 9a7164f2 accepted CRI075a. Header-only explicit sprite-only
pass, no existing caller migrated and no new virtual interfaces.
Collect live visible Entities and visible Sprite2D Elements by
existing class-name lookup, verify actual type and matching owner,
resolve authored values once using the renderer density, validate
logical geometry, stable sort ascending layer. Ties retain flat
Realm insertion order then Element insertion order. No recursive
visibility inheritance; matches existing Entity/Realm filtering.
Submit resolved values through IRenderer, without Element render
callbacks or camera selection, clear, viewport or frame management.
Invalid pass input skips all submission; malformed visible sprites
count as rejected, not hidden/purged entries. Counts measure attempted
calls, not proof of native pixels. Geometry validation in the pass
and backend is intentionally redundant for now; performance open.

All jobs are local to the synchronous function, with borrowed texture
pointers valid only under a stable same-renderer AssetManager and
Realm lifetime. No asynchronous queue, reentrant mutation support,
native provenance guarantee or ownership fix. Other RenderableElements
and spatial passes are not migrated. Existing projects remain on
legacy dispatch; no new persistence or project schema. The CRI075a
position-only vs full-inheritance policy remains provisional and
must be reviewed before changing actual callers.

Seven tests: five mock/Realm cases (stable order, visibility,
malformed inputs, refreshed values, invalid/empty pass); two native
cases use identical real Sprite2D/Realm/AssetManager scenarios on
SDL and GL, real orthographic Camera, texture loading, pivot,
rotation, inherited scale, UV flip, overlap, tie order and visibility.
Interior RGB expectations; no framebuffer equivalence claim.
Native validation pending, no ABI change or full coverage run.

Developer CMD:

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Engine && salix configure && build_debug.bat SalixEngine_tests && build\Debug\SalixEngine_tests.exe --test-suite=CRI075b,CRI075a,CRI074c,CRI074b,CRI074a,CRI074p,CRI073a,CRI073b,CRI073c,CRI073d,CRI073e,CRI073f,CRI073g,CRI071,*Sprite2D*,*CameraBatch*,*RealmManager*,*RealmBatch*,Salix::ecs::Realm,Salix::ecs::RealmLifecycleRegression,Salix::ecs::RealmAdditional20261019,CRI068,CRI072a,CRI072b,CRI072c,CRI072d,*IRendererBatch*,*OpenGLRendererBatch*,*OpenGLTextureBatch*
```

Expected 1071 cases. Next: confirm inheritance policy and explicit
pass selection/presentation, migrate callers deliberately. No Ghost
Test or audit closure. Main and tags unchanged.

## Native acceptance

5 December 2026 ERIDU, HEAD test/origin/test 4c4368ea. Engine scope,
CMake configure exit 0; IRenderer.test.cpp, PlanarSpritePass.test.cpp
and OpenGLRenderer.test.cpp compiled and linked. 1071/1071 cases,
5626/5626 assertions, zero failures, 7461 intentionally filtered,
doctest SUCCESS. Seven new tests and 186 additional assertions.
Native authored Realm scenarios passed on both backends in matched
regions. MSB8028 persists. No fresh coverage measurement.
Existing runtime/Editor dispatch unchanged. Inheritance and explicit
pass selection remain decision gates. Proceed to independent Fit
rounding/input foundation (CRI076a) before caller integration.
