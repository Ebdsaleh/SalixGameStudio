# CRI074p — Camera preset foundations (owner-approved feature)

Base a77ff673. The owner requested the proposed editable Camera presets.
Keep CRI074 shared planar rendering on course; this is a small separate
foundation batch. No new Camera class, projection enum value, virtual
interface, saved schema, shader or existing camera behavior change.

Add CameraPresets.h: eight one-shot choices and a Custom/no-op option.
Existing canonical local Transform angles are in degrees, -Z forward.
Perspective and First Person use straight perspective; Third Person
uses a modest -15 degree pitch. These do not install a controller,
follow target or position the camera. Orthographic and Side Scrolling
use straight orthographic; Top Down uses -90 degree pitch. Isometric
uses -35.2643897 pitch and 45 yaw; Dimetric 2:1 uses -30 pitch and 45 yaw.
The latter projects ground axes with slopes of magnitude 1/2 on a
matching-aspect canvas. All have zero local roll.

Applying a preset explicitly changes projection and local rotation only.
Position, scale, FOV, orthographic size, clipping, selection/activation
and other cameras are preserved. Parent rigs still affect world pose;
named world views assume an unrotated rig. Developers may edit settings
after application. Custom and invalid/ownerless requests change nothing.
No preset identity is persisted; existing authored settings are enough.
No public +Z convention migration or implicit 2D/spatial pass selection.

Eight tests exercise real Camera/Entity/Transform behavior, projected
axis lengths/slopes, top-down view, ordinary and perspective presets,
preserved settings, later edits, independence and no-op cases.
Native validation pending. Scrying Mirror UI is not yet wired: the
Editor operates on YAML archetypes and property events, not just live
Camera objects. A subsequent small Editor batch must update both
authored rotation and projection through the existing property pathway,
avoid stale selection, and test saving/preview/dirty tracking.
No claim of finished UI, controller, tile-map tooling, or native pixels.

Developer CMD:

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Engine && salix configure && build_debug.bat SalixEngine_tests && build\Debug\SalixEngine_tests.exe --test-suite=CRI074p,CRI073a,CRI073b,CRI073c,CRI073d,CRI073e,CRI073f,CRI073g,*CameraBatch*,*RealmManager*,*RealmBatch*,Salix::ecs::Realm,Salix::ecs::RealmLifecycleRegression,Salix::ecs::RealmAdditional20261019,CRI068,CRI072a,CRI072b,CRI072c,CRI072d,*IRendererBatch*,*OpenGLRendererBatch*,*OpenGLTextureBatch*
```

Expected 850 cases (842 recorded CRI073g + eight). No new full coverage
measurement. Existing renderer ABI untouched; main/tag unchanged.
After native acceptance, add the Editor preset selector as a bounded
follow-up and return to CRI074a validated planar view resolution.
SGS-ARCH-003 remains in remediation; unrelated findings queued.

## Native acceptance

ERIDU console and configure logs, 5 December 2026: fast-forward
a77ff673..531c3c2a (HEAD test, origin/test), Engine scope, CMake
configure exit 0, CameraPresets.test.cpp compiled, Debug test executable
linked. Combined focused regression 850/850 cases, 3763/3763 assertions,
zero failures, 7640 intentionally filtered, doctest SUCCESS. Eight new
cases and 98 assertions over CRI073g. MSB8028 persists. No fresh coverage
measurement. Proceed to Scrying Mirror integration.
