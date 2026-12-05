# CRI075a — Shared authored planar Sprite2D resolution

Base 6c2acbc8, CRI074c native acceptance. Add header-only resolver
from actual loaded Sprite2D texture dimensions, explicit Transform
and PPU to the accepted PlanarSprite value. No existing render
path, shader, vtable, persistence or project mode changed.

Provisional compatibility policy for review before migration:
use_entity_rotation=true inherits the full signed world XY basis
(parent scale, shear and rotation) and world anchor; reject a tilted
XY basis instead of silently flattening. False preserves current
Editor position-only behavior, not a true spatial billboard:
world anchor inherited, rotation AND scale ignored. This is not
equivalent to current runtime Transform sprite behavior. Review
whether scale should instead always apply before changing dispatch.
Offset is local world units (+Y up), applied before local rotation.
Local rotation is CCW degrees. Pivot uses the documented normalized
top-left convention, converted to centered Y-up quad coordinates;
flip is UV-only and does not move the geometric anchor. This
deliberately corrects current Editor pivot Y and flip-dependent
placement in the proposed planar path only. Out-of-range pivots
rejected rather than clamped. No new authored property or migration.
Texture dimensions read from actual loaded texture, not cached size.
Tint forwarded, clamped by accepted submission prep. Nonfinite
pose/properties, invalid density, texture size, degeneracy and
unrepresentable geometry rejected. Z is not planar ordering.

Nine tests cover texture size/density, pivot corners, offset/rotation,
flips/tint, inherited signed shear, position-only, invalid inputs and
snapshot/virtual dispatch. Tests use actual Sprite2D/AssetManager
with a deterministic texture mock; existing native submission tests
remain the pixel gate. No change to visibility or lifetime policy,
sorting, automatic pass selection or missing-camera policy.
Next review the semantics before migration, then build shared queue
with stable layer/traversal order and real native Sprite2D parity.
No audit closure or fresh line coverage.

Developer CMD:

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Engine && salix configure && build_debug.bat SalixEngine_tests && build\Debug\SalixEngine_tests.exe --test-suite=CRI075a,CRI074c,CRI074b,CRI074a,CRI074p,CRI073a,CRI073b,CRI073c,CRI073d,CRI073e,CRI073f,CRI073g,CRI071,*Sprite2D*,*CameraBatch*,*RealmManager*,*RealmBatch*,Salix::ecs::Realm,Salix::ecs::RealmLifecycleRegression,Salix::ecs::RealmAdditional20261019,CRI068,CRI072a,CRI072b,CRI072c,CRI072d,*IRendererBatch*,*OpenGLRendererBatch*,*OpenGLTextureBatch*
```

At least 887 cases (878 + nine; additionally selected existing
Sprite2D suites). Actual count from native output. No ABI rebuild
required for this isolated helper. Native validation pending.

## Native acceptance

5 December 2026 ERIDU, HEAD test/origin/test 9a7164f2. Engine scope,
CMake configure exit 0, PlanarSpriteResolver.test.cpp compiled,
test executable linked. 1064/1064 cases, 5440/5440 assertions,
zero failures, 7461 intentionally filtered, doctest SUCCESS.
Nine new tests and 177 additional existing Sprite2D tests selected
relative to CRI074c; 905 additional passing assertions. MSB8028
persists. Accept isolated resolver; no fresh coverage measurement.
Inheritance choice remains provisional until dispatch migration.

## Approved policy supersession (CRI077b)

The historical position-only test/policy above was provisional.
Owner approved independent signed XY scale inheritance at 2c91f71b.
CRI077b retains full inheritance when true; when false, keep world
anchor and multiply authored XY scales across the Transform hierarchy,
ignoring rotation and shear in the sprite basis. Legacy Editor/runtime
callers remain unchanged. See cri077b-signed-scale.md.
