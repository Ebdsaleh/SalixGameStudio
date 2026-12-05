# CRI076b — Native offset Fit viewport validation

Base 5269fd81, CRI076a accepted. Implement existing SDLRenderer
set_viewport stub as a guarded native operation: positive contained
rectangle, unit SDL scale, current output dimensions queried.
Invalid/uninitialized/scaled requests leave existing state alone.
No new virtuals or class layout changes. SDL uses top-left and
OpenGL retains its existing bottom-left native convention; callers
must explicitly convert origin using CRI076a. Do not disable logical
size, change clip state or override resize policy inside set_viewport.
This is a bounded step: callers must establish unit scale and own
viewport setup/restore. The new implementation changes prior SDL
no-op behavior only for valid unit-scale rectangles. No production
caller migrated; existing Editor spatial calls unchanged.

Three new native tests exercise Fit with offset pillarbox/letterbox
regions using shared adapted view geometry, oversized asymmetric
sprite clipping (including interior/edge/bar samples), unchanged
native viewport after sprite submission, and input inverse agreement.
SDL adds rejected rectangle/scale checks and clip/scale preservation.
Existing uninitialized SDL viewport no-throw test retained and
renamed to reflect its actual coverage. Both fixture readbacks
explicitly reset the viewport to full output after submission.
No OpenGL production code or previous pixel expectations changed.

Still pending: pass-level native state setup/restoration and bar
clear policy, SDL logical-size/DPI and resize reconciliation, actual
window input delivery, explicit project pass selection and inheritance
review. No user render loop, extra renderer interface, project
schema, or Ghost Test. No claim of full native parity across drivers.
No new ABI or full coverage measurement.

Developer CMD:

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Engine && salix configure && build_debug.bat SalixEngine_tests && build\Debug\SalixEngine_tests.exe --test-suite=CRI076b,CRI076a,CRI075b,CRI075a,CRI074c,CRI074b,CRI074a,CRI074p,CRI073a,CRI073b,CRI073c,CRI073d,CRI073e,CRI073f,CRI073g,CRI071,*Sprite2D*,*CameraBatch*,*RealmManager*,*RealmBatch*,Salix::ecs::Realm,Salix::ecs::RealmLifecycleRegression,Salix::ecs::RealmAdditional20261019,CRI068,CRI072a,CRI072b,CRI072c,CRI072d,*IRendererBatch*,*OpenGLRendererBatch*,*OpenGLTextureBatch*
```

Expected 1082 cases (1079 + three). Native validation pending.

## Native acceptance

5 December 2026 ERIDU, HEAD test/origin/test 6beb46b7.
Engine configure exit 0, SDLRenderer.cpp and affected Engine/test
translation units rebuilt, DLL and test executable linked.
1082/1082 cases, 5988/5988 assertions, zero failures,
7461 intentionally filtered, doctest SUCCESS. Three additional
cases and 266 assertions. MSB8028 persists. Native offset Fit,
bar clipping and tested invalid SDL viewport behavior accepted.
No fresh coverage measurement or automatic caller migration.
