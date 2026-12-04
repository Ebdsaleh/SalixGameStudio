# CRI073d — Authored Camera persistence

Base 43a86d00, main fb4f6552 unchanged. CRI073c accepted.
Camera lacked its own Cereal serializer and registration. Add
Camera to the existing Element polymorphic registration pattern
and persist projection mode, field of view, orthographic size,
near and far clip along with the existing Element base identity.
Pose remains the owning Entity's existing Transform. No changes
to any previously supported camera-free Realm fields or project
descriptor schema. This extends the supported Element types.
Reject unknown saved projection enums and nonfinite numeric
settings when loading; complete physical projection range
validation remains separate. Do not interpret this as arbitrary
invalid clipping settings being safe.

Cached view/projection matrices, last viewport/aspect, active flag
and the currently inert is_2D_project flag are runtime state, not
serialized settings. Reset those on deserialization; restore the
selected camera from the saved main-camera Entity ID after on_load
has rebuilt owner links. Missing/noncamera IDs remain recorded,
with null active pointer; do not synthesize or save a replacement.
No change to generic Realm::on_load or existing renderer math.
Existing orthographic and perspective defaults/formulas unchanged.

Four new JSON Realm tests reuse isolated temporary-file fixture:
two cameras with distinct settings, identity/owner/pose and main
selection restoration; unselected camera remains inactive; unresolved
ID in camera-free file remains metadata; invalid saved enum rejects
load. Explicit JSON and binary archive instantiations follow Transform
pattern, but this gate verifies the actual JSON Realm path only.
No YAML Editor format migration, hierarchy serialization, advanced
camera effects, world-convention migration, runtime presentation or
actual Ghost Test claim. Existing saved camera-free files are not
rewritten. No new virtual interfaces or shared vtable layout changes.
Because the registration header is shared, rebuild all consumers
before any cross-DLL integration tests.

Developer CMD:

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Engine && salix configure && build_debug.bat SalixEngine_tests && build_debug.bat SalixGameStudio && build\Debug\SalixEngine_tests.exe --test-suite=CRI073a,CRI073b,CRI073c,CRI073d,*CameraBatch*,*RealmManager*,*RealmBatch*,Salix::ecs::Realm,Salix::ecs::RealmLifecycleRegression,Salix::ecs::RealmAdditional20261019,CRI068
```

```cmd
salix set-test Editor && salix configure && build_debug.bat SalixEditor_tests && build\Debug\SalixEditor_tests.exe --test-suite=CRI071b,CRI071c,CRI071d,CRI071g,EditorCRI*_RealmDesignerPanel,EditorCRI*_RealmDesignerToolbar,EditorCRI*_RealmPortalPanel,EditorCRI*_EditorState
```

```cmd
salix set-test Game && salix configure && build_debug.bat Game_tests && salix test nobuild
```

Expected four additional Engine cases plus existing camera suites,
261 Editor cases and 14 Game cases. Native validation pending.
No fresh full coverage baseline. Next: actual camera/view integration,
including invalid dimensions, world pose, SDL planar projection and
Fit presentation. Preserve working shaders, internal -Z forward and
Editor navigation. ISDLRendererAccess provisional. SGS-ARCH-003 in
remediation; other audit findings queued. No merge or tag.

## Native acceptance

ERIDU console at 0ec3962c (HEAD test, origin/test), 4 December 2026.
Engine tests, application/launcher, Editor tests and Game tests
built successfully. Focused Engine 646/646 cases, 2453/2453
assertions, 7825 filtered. Editor 261/261, 1451/1451 assertions,
892 filtered. Game CTest 14/14, 0.34 seconds, exit 0. Combined
921 passing cases; separate configure exit 0. Invalid saved camera
mode rejection diagnostic expected. MSB8028 persists. JSON Camera
persistence accepted; no fresh coverage or binary/YAML parity claim.
