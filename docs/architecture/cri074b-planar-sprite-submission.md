# CRI074b — Explicit common planar sprite submission

Owner authorized continuation after the CRI074a gate at 7897c53f.
Extend the existing IRenderer with one pure virtual operation, not
another renderer interface. Keep existing Transform/matrix/texture
draws and all runtime/editor dispatch unchanged. SpriteFlip moved to
the value header without changing its namespace or enum values.
PlanarSprite describes centered unit-quad to world XY affine geometry,
color and explicit image flips. PlanarRenderView is the CRI074a value.
No texture PPU, active camera, sprite pivot or entity traversal inside
the new backend operation. Shared preparation validates finite,
nondegenerate resolved geometry and tint, clamps tint and resolves
logical corners. No automatic pass selection or schema.

SDL uses native geometry and restores texture blend mode. OpenGL
uses the existing texture shader/quad with clip-space affine model
and identity view/projection; unit-coordinate sign changes implement
image flips, not authored world changes. Straight alpha composition
in submission order, depth testing/writes and culling disabled for
the GL draw. Restore touched program/uniforms, VAO, texture unit and
binding, sampler zero, draw-buffer-zero blend factors/equation/enable,
depth state and polygon mode. Leave caller viewport, framebuffer,
scissor, stencil and color write masks alone. Caller must provide an
ordinary compatible draw pass and valid same-backend/context texture.
Native texture provenance across independent contexts remains open;
type and live-name checks are not ownership verification.

This isolated draw gate requires logical extent equal to current
drawing region dimensions (SDL unit scale). No viewport changes or
implicit scale fallback. Native viewport/Fit/DPI and pass selection
are not integrated. No legacy behavior changes, no save system or
new project setting. No main/tag changes.

Test doubles implement the required method. Six new cases cover
virtual dispatch, shared geometry validation, matched asymmetric SDL/GL pixels from a real rolled
camera with flips/tint, invalid input and touched state restoration.
These are native tests, not yet run. Further parity cases for overlap,
reflection, full clipping and state combinations follow CRI074c.
No claim of comprehensive GL state preservation outside touched
state, native resource ownership, or integrated Ghost Test.

Shared virtual ABI changed: rebuild ALL DLL consumers before testing.
From Developer CMD:

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Engine && salix configure && build_debug.bat SalixGameStudio && build_debug.bat SalixEngine_tests && build_debug.bat SalixEditor_tests && build_debug.bat Game_tests && build\Debug\SalixEngine_tests.exe --test-suite=CRI074b,CRI074a,CRI074p,CRI073a,CRI073b,CRI073c,CRI073d,CRI073e,CRI073f,CRI073g,CRI071,*CameraBatch*,*RealmManager*,*RealmBatch*,Salix::ecs::Realm,Salix::ecs::RealmLifecycleRegression,Salix::ecs::RealmAdditional20261019,CRI068,CRI072a,CRI072b,CRI072c,CRI072d,*IRendererBatch*,*OpenGLRendererBatch*,*OpenGLTextureBatch*
```

Engine expected 868 cases (860 prior + six, plus two CRI071).
Then run Editor and Game tests on rebuilt binaries before ABI
acceptance. No fresh coverage measurement. SGS-ARCH-003 remains open.

## Native Engine and all-consumer build acceptance

5 December 2026, ERIDU Windows x64 Debug, HEAD test/origin/test
6026f1c9. CMake configure exit 0. SalixGameStudio target rebuilt
Engine (including SDLRenderer.cpp and OpenGLRenderer.cpp), Editor,
Game and launcher; Engine, Editor and Game test targets all compiled
and linked successfully. Engine focused regression 868/868 cases,
4119/4119 assertions, zero failures, 7638 intentionally filtered,
doctest SUCCESS. Six new CRI074b tests plus two CRI071 interface
tests; 262 more passing assertions than CRI074a. MSB8028 remains.
This accepts the selected Engine native pixels and tested state
restoration, not complete rendering parity or performance.

Editor and Game test binaries built, not yet executed in this log.
Keep the same binaries and complete the ABI consumer regression
before CRI074c. From repository-root Developer CMD:

```cmd
git log -1 --oneline && build\Debug\SalixEditor_tests.exe --test-suite=EditorCRI*_ScryingMirrorPanel,EditorCRI*_WorldTreePanel,EditorCRI*_RealmDesignerPanel,EditorCRI*_RealmPortalPanel,EditorCRI*_RealmSnapshot,EditorCRI*_ArchetypeInstantiator,EditorCRI*_EditorState && build\Debug\Game_tests.exe
```

No additional build or scope switch necessary for direct execution
of these already rebuilt test binaries. Editor selected count to be
confirmed from output; Game currently has fourteen cases. No new
production changes or coverage run. Full ABI gate remains pending.

## ABI consumer regression acceptance

5 December 2026, ERIDU: documentation-only fast-forward
6026f1c9..24493b8e (HEAD test/origin/test); executed the previously
rebuilt binaries directly. Editor selected 554/554 cases and
3391/3391 assertions, zero failures, 605 intentionally filtered.
Game full suite 14/14 cases and 247/247 assertions, zero failures,
zero skipped. Both doctest SUCCESS. Together with the accepted
Engine regression at 6026f1c9, 1436 selected cases and 7757 assertions
passed across the three modules. Required selected ABI consumer
gate accepted. No fresh coverage measurement or post-change launcher
visual smoke established. Existing MSB8028 and unrelated audit
findings remain open. Proceed to CRI074c.
