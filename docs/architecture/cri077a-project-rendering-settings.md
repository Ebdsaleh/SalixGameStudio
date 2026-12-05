# CRI077a — Project rendering settings and descriptor compatibility

Owner approved CRI077 intent and independent scale inheritance at
2c91f71b. This batch changes descriptor metadata only, not render dispatch.
Version-one optional JSON rendering_settings block contains intent
(Legacy, Planar2D, Spatial), logical_width/height, pixels_per_unit and
presentation (Fit). Missing block means Legacy with default dimensions
1280x720/100 PPU. Explicit block requires all fields, known version/mode,
positive dimensions, finite positive density and Fit. No backend selection
or world-axis migration. JSON loader uses exact missing-NVP detection
at the vendored Cereal startNode boundary; malformed explicit blocks
are rejected, not silently mapped to Legacy. Existing binary ProjectConfig
layout is preserved for legacy defaults; explicit nondefault settings
require JSON and binary writing rejects them rather than discarding them.
The separate historical Project archive is unchanged; .salixproj uses
ProjectConfig. Both manager load paths populate validated Project Pimpl
settings, and deserialize before shutting down previous project. This is
not a transaction for later initialization/plugin failures.

Correct root template realms/starting_realm, use actual lowercase sprite
directory, add missing current-format empty Default.realm. Preserve
historical Assets/Scenes/Default.scene, do not convert its pixel positions
or old serialization. New external project template suggests Planar2D;
explicit overload accepts validated settings including Spatial, existing
two-argument callers still work and use template defaults. No UI chooser
yet; old simple text creation path is untouched. Existing files never
rewritten by loading, no automatic upgrade of old scene-key descriptors.
Current runtime still dispatches legacy rendering even for explicit
settings until CRI077c; do not claim a playable new planar project yet.

Eight new tests cover missing, roundtrip, malformed/reordered JSON,
binary compatibility, Project setter, both manager loaders, actual
checked-in template creation and empty Realm deserialization. The
new test uses isolated temp projects and restores cwd/global root.
Existing manager readiness and native artifact trust remain open.
No class layout/vtable change to Project or ProjectManager (Pimpl);
ProjectConfig value layout grows, consumers should rebuild.
Native Windows validation pending; no fresh coverage measurement.

Developer CMD:

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Engine && salix configure && build_debug.bat SalixGameStudio && build_debug.bat SalixEngine_tests && build\Debug\SalixEngine_tests.exe --test-suite=CRI077a,CRI076e,CRI076d,CRI076c,CRI076b,CRI076a,CRI075b,CRI075a,CRI074c,CRI074b,CRI074a,CRI074p,CRI073a,CRI073b,CRI073c,CRI073d,CRI073e,CRI073f,CRI073g,CRI071,*ProjectConfig*,*ProjectManager*,*ProjectBatch*,*Sprite2D*,*CameraBatch*,*RealmManager*,*RealmBatch*,Salix::ecs::Realm,Salix::ecs::RealmLifecycleRegression,Salix::ecs::RealmAdditional20261019,CRI068,CRI072a,CRI072b,CRI072c,CRI072d,*IRendererBatch*,*OpenGLRendererBatch*,*OpenGLTextureBatch*
```

At least 1107 cases plus expanded existing project suites. Next
CRI077b approved signed-scale behavior; selective parent inheritance
remains deferred.

## Native acceptance

5 December 2026 ERIDU Windows x64 Debug, HEAD test/origin/test
4955da1c. Configure exit 0, application/Engine/Editor/Game DLLs and
Engine tests rebuilt successfully. 1481/1481 selected Engine cases,
7746/7746 assertions, zero failures, 7087 intentionally filtered,
doctest SUCCESS. Eight new cases, 374 existing project-related cases
added to selection, 1205 additional passing assertions. Both actual
external template creation scenarios and empty Realm deserialization
passed. MSB8028 persists. Expected missing DLL diagnostics in
metadata fixtures do not establish runtime readiness. No Editor
project-opening test or fresh coverage measurement.
