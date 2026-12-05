# CRI076c — Scoped native planar presentation

Base 6beb46b7, CRI076b accepted. Add one nonvirtual Engine-owned
operation present_planar_sprites, not a new renderer interface
or vtable change. It consumes a validated Fit snapshot and logical
view, validates target dimensions, adapts the view, clears current
color output opaque black (including bars), and submits the existing
stable sprite queue. It does not change the target, swap, bind a
camera, run GUI or select the pass. Clear is explicit and destructive;
this is for a dedicated sprite pass before overlays, not a general
overlay on already rendered scene content.

Native dispatch is confined to an Engine CPP; concrete SDL and GL
types are not exposed by this function's signature. SDL requires a
window target, unit scale and disabled native logical size. Reject
other configurations before clearing; do not temporarily change SDL
logical size because that affects event-coordinate transforms and
restoring scaled native viewport geometry can be lossy. Preserve
viewport, clip and draw color with scoped restoration, including
early exit and exception; report SDL restoration errors. GL requires
current owned context, ordinary single-color window/FBO pass;
validate drawable or color-attachment dimensions and viewport limits.
No foreign target ownership claim. Clear color buffer zero only;
preserve indexed viewport, scissor enable and color mask. Leave
clear color, framebuffer, depth/stencil contents and active camera
alone. Reject enabled stencil, color logic op or rasterizer discard.
Ordinary compatible pass state and stable textures/Realm required.
Submission counts are calls, not proof of successful rasterization.

Five new cases: native SDL/GL authored Realm Fit, black bars from
magenta sentinel, restoration of touched state, rejection before
clear (SDL scale/logical size, GL wrong dimensions/view), unsupported
renderer and malformed Fit. No existing production caller changed.
No new schema or inheritance choice. Actual SDL raw drawable
window/resize/input lifecycle remains pending; actual high-DPI event
delivery not established. GL nonstandard attachment combinations and
arbitrary native state not promised. No audit closure, Ghost Test
or fresh coverage measurement.

Developer CMD:

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Engine && salix configure && build_debug.bat SalixEngine_tests && build\Debug\SalixEngine_tests.exe --test-suite=CRI076c,CRI076b,CRI076a,CRI075b,CRI075a,CRI074c,CRI074b,CRI074a,CRI074p,CRI073a,CRI073b,CRI073c,CRI073d,CRI073e,CRI073f,CRI073g,CRI071,*Sprite2D*,*CameraBatch*,*RealmManager*,*RealmBatch*,Salix::ecs::Realm,Salix::ecs::RealmLifecycleRegression,Salix::ecs::RealmAdditional20261019,CRI068,CRI072a,CRI072b,CRI072c,CRI072d,*IRendererBatch*,*OpenGLRendererBatch*,*OpenGLTextureBatch*
```

Expected 1087 cases (1082 + five). Native validation pending.

## Native acceptance

5 December 2026 ERIDU Windows x64 Debug, HEAD test/origin/test
36238c72. Engine configure exit 0, PlanarPresentationPass.cpp and
both native renderer test translation units compiled, Engine DLL and
test executable linked. 1087/1087 selected cases, 6205/6205 assertions,
zero failures, 7461 intentionally filtered, doctest SUCCESS.
Five new cases, 217 additional assertions. MSB8028 persists.
Accept scoped presentation and tested restoration, not arbitrary
native state or automatic runtime/Editor integration. No fresh
coverage measurement. Next: explicit Realm Camera selection.
