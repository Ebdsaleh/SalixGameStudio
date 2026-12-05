# CRI077c2 — Explicit runtime planar rendering dispatch

Base 613362c0, CRI077c1 native accepted. GameState acquires a
PlanarWindowSession only for explicit Planar2D intent, after shared
descriptor/runtime preflight and project creation but before Realm
instantiation/on_load. Uses descriptor PPU and logical canvas Fit.
Legacy/Spatial use prior ProjectManager::render unchanged, including
their existing density policy. No additional virtual interface or
schema. Project and root lifetime remain ordered before release of
renderer policy. Failed planar setup stops engine running flag because
native rollback is not guaranteed; no committed runtime project.
Invalid initial Camera or visible non-Sprite2D renderable rejects
before commit. Other Elements allowed. Incompatible frame after
commit skips whole-Realm dispatch for invalid Camera/unsupported
renderables/renderer mismatch. Per-sprite rejection may result in
partial drawing; rate-limited diagnostic, no fallback. Engine owns
frame begin/end, GUI and swap. No input routing yet.

Whole-Realm helper rejects visible RenderableElement types other than
concrete Sprite2D, including custom subclasses; intentionally scoped
low-level sprite subset pass unchanged. No combined 2D/3D pass yet.
GameState exit restores renderer policy after project shutdown, retains
failed lease and throws on restoration failure. Engine switch_state
catches exit failure, logs, stops running and does not create next
state. Destructor best-effort release while renderer alive (Engine
shutdown already destroys current state before renderer). Exceptions
during planar entry stop engine; legacy startup behavior otherwise
unchanged. Exceptional native restoration not fault-injected here.
Not full session readiness or native trust; existing missing plugin
tolerance remains. No new persistence changes or authored conversion.

One Engine case for whole-Realm content guard; three Game cases for
unsupported renderer, SDL native saved sprites, GL native saved sprites.
Native tests use actual Game factory, two camera modes plus perspective
rejection, solid green texture and black bars, PPU/root restoration,
wrong-renderer isolation, unchanged source files. Previously accepted
YAML mock submission case now explicitly Legacy/Spatial, retaining
the metadata/legacy draw checks; Planar2D no longer silently uses mocks
or legacy rendering. Tests use real Windows SDL/GL contexts and
isolated temporary project directory, copy shader assets for GL.
Expected Engine 1560 selected, Game 20 full cases. Native validation
pending. No coverage rerun. Next Editor presentation and authored
Realm conversion before actual Ghost Test. Audit findings open.

## Native acceptance

5 December 2026, ERIDU Windows x64 Debug, revision 412d91b9.
Application and Engine tests rebuilt successfully; configure exit 0.
Engine targeted: 1560/1560 cases, 8320/8320 assertions, 7027 filtered.
Full Game: 20/20 cases, 549/549 assertions, zero skipped.
Zero failures in both runs. Native SDL and GL gameplay test cases passed.
Game log follows the pinned Engine run but does not independently print HEAD.
MSB8028 persists in the Engine build. No fresh coverage; audit findings open.
