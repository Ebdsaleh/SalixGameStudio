# CRI077b — Independent signed Sprite2D scale inheritance

Base 4955da1c native CRI077a accepted. Implement owner-approved
policy in explicit planar resolver only. Full signed world XY affine
basis and tilt rejection unchanged when use_entity_rotation=true.
When false: world anchor from existing full model, sprite basis
diagonal of products of authored local X and Y scale through
Transform ancestry, including owner. No inherited rotation or
shear, no matrix decomposition. The offset uses this basis before
sprite-local rotation; normalized pivot and independent UV flips
unchanged. Reject zero/nonfinite XY scale and degenerate or
unrepresentable resolved geometry; Z scale is not planar geometry
when rotation disabled, but world model must be finite. Existing
Transform hierarchy and cycle prevention assumed; no new relationship
flags, serialization fields, interfaces or legacy caller changes.

Supersede one provisional CRI075a test explicitly, retain all
other existing tests. Five additional cases: scale/offset/local
rotation/pivot with UV independence, nested signed scale and update,
degenerate/nonfinite scale, identical native SDL/GL authored Realm
reflection/cancellation/resize pixel checks. Native validation pending.

Owner raised actual Editor YAML/binary workflow; separate review
recorded in cri077-planar-integration-proposal.md. No format changes
or project migration in this batch. Before caller integration,
settle shared descriptor loading and actual authored Realm path.
MSB8028, runtime readiness, persistence and independent audit remain
open. No coverage rerun.

Developer CMD:

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Engine && salix configure && build_debug.bat SalixEngine_tests && build\Debug\SalixEngine_tests.exe --test-suite=CRI077b,CRI077a,CRI076e,CRI076d,CRI076c,CRI076b,CRI076a,CRI075b,CRI075a,CRI074c,CRI074b,CRI074a,CRI074p,CRI073a,CRI073b,CRI073c,CRI073d,CRI073e,CRI073f,CRI073g,CRI071,*ProjectConfig*,*ProjectManager*,*ProjectBatch*,*Sprite2D*,*CameraBatch*,*RealmManager*,*RealmBatch*,Salix::ecs::Realm,Salix::ecs::RealmLifecycleRegression,Salix::ecs::RealmAdditional20261019,CRI068,CRI072a,CRI072b,CRI072c,CRI072d,*IRendererBatch*,*OpenGLRendererBatch*,*OpenGLTextureBatch*
```

Expected 1486 cases (1481 + five).

## Native acceptance

5 December 2026 ERIDU Windows x64 Debug, HEAD be660239.
Configure exit 0, Engine and affected test TUs rebuilt successfully.
1486/1486 selected cases, 7908/7908 assertions, zero failures,
7087 intentionally filtered, doctest SUCCESS. Five new cases and
162 additional assertions relative to CRI077a. Accept signed scale
including native SDL/OpenGL pixel regressions. MSB8028 persists.
No fresh coverage or actual caller migration.
