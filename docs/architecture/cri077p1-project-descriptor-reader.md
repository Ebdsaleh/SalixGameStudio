# CRI077p1 — Shared project descriptor reader

Owner approved YAML-first authoring with JSON compatibility and future
versioned binary deployment. Base be660239 CRI077b accepted.
New exported nonvirtual read_project_descriptor reads metadata only,
into existing ProjectConfig; no new settings storage, project activation,
native code loading, filesystem writes or cwd/global-root changes.
Failure leaves caller output unchanged and returns diagnostic.

Canonical block YAML and strict JSON (Cereal value0 wrapper or direct
root) supported. JSON syntax selected by leading object brace; no
fallback on failure. JSON normalized through vendored RapidJSON and
existing Cereal typed reader; YAML uses existing yaml-cpp and same
ProjectRenderingSettings validation. Optional descriptor format_version
must be 1 if present. Missing rendering block defaults Legacy; present
block must be complete. Both formats normalize historical scenes and
starting_scene aliases; simultaneous old/new keys rejected even if
equal. Duplicate keys in consumed mappings rejected. Root/file derived
from actual selected descriptor, not stored location. Realm paths kept
relative; rooted paths and any '..' component rejected. Realm names
nonempty and unique; starting realm must reference listed name (empty
only for empty realm list). Empty game DLL name allowed for metadata;
no existence or trust validation of DLLs or realm files. Unknown fields
ignored in v1; no rewrite. Single YAML document; UTF-8 BOM allowed;
1 MiB maximum, embedded NUL rejected. These are bounded metadata
reader policies, not yet a filesystem trust boundary or general YAML
resource-hardening claim.

Seven tests include real repository Sandbox descriptors (both historical
formats), JSON/YAML equivalence, direct JSON, malformed values, aliases,
path checks and no side effects. Existing manager/Editor callers and
creation paths unchanged until next gate. JSON template still in use;
no new YAML writer, binary loader, Realm format conversion or actual
Editor project opening yet. Existing legacy managers still have their
old validation and readiness semantics. MSB8028 persists; no fresh
coverage or audit closure.

Developer CMD:

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Engine && salix configure && build_debug.bat SalixEngine_tests && build\Debug\SalixEngine_tests.exe --test-suite=CRI077p1,CRI077b,CRI077a,CRI076e,CRI076d,CRI076c,CRI076b,CRI076a,CRI075b,CRI075a,CRI074c,CRI074b,CRI074a,CRI074p,CRI073a,CRI073b,CRI073c,CRI073d,CRI073e,CRI073f,CRI073g,CRI071,*ProjectConfig*,*ProjectManager*,*ProjectBatch*,*Sprite2D*,*CameraBatch*,*RealmManager*,*RealmBatch*,Salix::ecs::Realm,Salix::ecs::RealmLifecycleRegression,Salix::ecs::RealmAdditional20261019,CRI068,CRI072a,CRI072b,CRI072c,CRI072d,*IRendererBatch*,*OpenGLRendererBatch*,*OpenGLTextureBatch*
```

Expected 1493 cases (1486 + seven). Native execution pending.
