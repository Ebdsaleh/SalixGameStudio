# CRI073f — Live parented Camera world pose

Base 1e7797e8; main remains fb4f6552. CRI073e accepted.
Camera::get_view_matrix used only the owning Transform's local
position, forward and up. A camera attached to a moving Entity
therefore ignored its ancestor transforms. Resolve a parented
camera's world position through the existing full affine hierarchy
and compose the existing local right/up/negative-forward rotation
bases from immediate parent to root. Do not derive orientation by
decomposing a potentially sheared or mirrored world model matrix.

Policy for this batch: scale affects the local offset in world
space, but neither camera optical orientation nor zoom. Explicit
rotation and projection settings govern those. This includes signed
scale: negative parent scale is not a camera reflection effect.
Unparented Camera view path remains unchanged. Existing Transform
direction/matrix functions, projection formulas, SDL/OpenGL shaders,
Editor navigation implementation, project settings and renderer
interfaces are unchanged. No new interface or ABI change.

Three focused tests cover live parent translation, ordered ancestor
and child rotations, and scaled offsets with scale-independent
orientation/projection. One native GL test uses the accepted quadrant
fixture with a real Camera attached to an Entity rig; moving the rig
moves the observed pixels while sprite world matrix stays fixed.
Tests establish live hierarchy only: hierarchy serialization and
reparenting decomposition correctness remain separate. Finite valid
Transform inputs are assumed. No general invalid-pose or projection
range validation in this batch.

Native validation pending (Developer CMD):

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Engine && salix configure && build_debug.bat SalixEngine_tests && build\Debug\SalixEngine_tests.exe --test-suite=CRI073a,CRI073b,CRI073c,CRI073d,CRI073e,CRI073f,*CameraBatch*,*RealmManager*,*RealmBatch*,Salix::ecs::Realm,Salix::ecs::RealmLifecycleRegression,Salix::ecs::RealmAdditional20261019,CRI068,CRI072a,CRI072b,CRI072c,CRI072d,*IRendererBatch*,*OpenGLRendererBatch*,*OpenGLTextureBatch*
```

Expected 838 cases (834 accepted + four new). No new full coverage
baseline or mandatory all-consumer rebuild. Editor/Game regressions
at integration gate. Next select a minimal shared planar view
submission route, discuss any interface changes before implementing;
projection range validation, mutable reference cache and Fit/DPI
mapping remain open. Preserve actual Ghost Test as integration goal.
SGS-ARCH-003 remains in remediation; other findings queued;
ISDLRendererAccess provisional. No merge/tag or authored file change.

## Native acceptance

ERIDU uploaded console and configure logs: 4 December 2026.
Fast-forward 1e7797e8..16cae8d2, HEAD test/origin/test, Windows
Debug build compiled Camera.cpp, Camera.test.cpp and
OpenGLRenderer.test.cpp; SalixEngine_tests executable linked.
838/838 cases, 3635/3635 assertions, zero failures, 7640 intentionally
filtered, doctest SUCCESS. Separate configure log exit 0.
Four new cases and 72 additional assertions over CRI073e.
MSB8028 remains present. Live hierarchy and native parent movement
pixel evidence accepted; no new coverage or hierarchy serialization
claim.
