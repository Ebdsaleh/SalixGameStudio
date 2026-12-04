# CRI073e — Valid Camera viewport and real-camera pixel evidence

Base 0ec3962c, main stays fb4f6552. CRI073d accepted. Continue the
renderer workstream, preserve existing -Z forward math and shaders.

Only production change: Camera::set_viewport_size ignores all
nonpositive dimensions, retaining the last valid aspect. Previously
only zero height was rejected; zero width could produce a degenerate
projection and negative sizes could mirror it accidentally. Three
obsolete test expectations are corrected, not deleted. New pure
Camera test exercises invalid dimensions and recovery in both
projection modes. This is not full projection-range validation or
a fix for mutable reference edits bypassing projection dirty flags.

Two new native GL tests reuse the CRI072d 96x64 FBO/quadrant fixture,
but replace the mock camera with a real unparented Camera Element.
Initialize a bottom-left-framed view using CRI073b math at PPU 10,
set real orthographic height and camera pose, check expected pixels
at (20,44) and after camera panning to (10,44). Check world sprite
position unchanged. Separate camera roll test validates 180-degree
view rotation without modifying the sprite matrix. Test owner
outlives fixture; no persistent renderer pointer to temporary Camera.
No production changes to projection formulas, shaders, camera
orientation, project defaults, EditorCamera, or SDL. Actual tests
pending. Not a complete gameplay pass, Fit or SDL camera integration.
Parent-camera world pose, validation of authored projection ranges,
logical viewport rounding/DPI, project metadata, shared planar
submission and sprite orchestration remain open. Roll uses existing
Transform behavior; no new perception-effect API.

## Native validation (Developer CMD)

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Engine && salix configure && build_debug.bat SalixEngine_tests && build\Debug\SalixEngine_tests.exe --test-suite=CRI073a,CRI073b,CRI073c,CRI073d,CRI073e,*CameraBatch*,*RealmManager*,*RealmBatch*,Salix::ecs::Realm,Salix::ecs::RealmLifecycleRegression,Salix::ecs::RealmAdditional20261019,CRI068,CRI072a,CRI072b,CRI072c,CRI072d,*IRendererBatch*,*OpenGLRendererBatch*,*OpenGLTextureBatch*
```

Expected 834 cases (646 accepted previous Engine selection + 185
renderer cases + 3 new). No shared ABI changes or cross-DLL
integration suite in command. No full coverage baseline rerun.
Editor/Game already accepted CRI073d; repeat at shared integration
gate. SGS-ARCH-003 remains in remediation, other findings queued.
ISDLRendererAccess remains provisional. No merge or tag.

## Native acceptance

ERIDU console confirms fast-forward to 1e7797e8 (HEAD test, origin/test)
on 4 December 2026, Windows x64 Debug build successful including
Camera.cpp, Camera.test.cpp and OpenGLRenderer.test.cpp. Combined
focused regression: 834/834 cases, 3563/3563 assertions, zero failures,
7640 intentionally filtered, doctest SUCCESS. Separate configure log
exit 0. Real unparented Camera bottom-left framing, pan and 180-degree
roll pixel cases accepted alongside previous SDL/GL pixel checks.
MSB8028 remains outstanding. No new line coverage measurement.
