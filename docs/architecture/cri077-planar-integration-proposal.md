# CRI077 — Integrate the accepted planar rendering path

Status: owner approved proposed changes; implementation pending.
Evidence base: f6bdcb93, native CRI076e accepted. The explicit
Realm-to-window path has matched native pixel evidence on SDL and GL.
Do not add further disconnected rendering foundations unless an
integration defect calls for them. The next goal is normal Game
and Editor use, with legacy compatibility and an authored Ghost Test.

## Decisions proposed

1. Project descriptor explicitly selects rendering intent, independent
   of renderer backend or Camera projection. Recommend a versioned
   rendering settings block in the existing .salixproj, with Legacy,
   Planar2D and Spatial intent (names provisional). Existing descriptors
   without the block remain Legacy. New project creation offers 2D or
   spatial choice, with 2D suggested for the beginner template.
   For new Planar2D settings suggest logical 1280x720, PPU 100,
   Fit presentation; configurable, not global hardcoded constants.
   Unknown/malformed explicit settings must fail validation, not
   silently become Legacy. Do not claim existing coordinate migration
   or implement a global forward-axis flip in this batch.
2. In a new explicit Planar2D pass, use_entity_rotation=false should
   retain world anchor and signed scale but not inherited rotation
   or shear. Recommend axis-wise products of authored local X/Y
   scale through the Transform ancestry, including the owner.
   This is deliberately a scale-only policy, not decomposition of
   the rotated world matrix. Rotated anisotropic parent scale will
   not produce shear or rotated stretching in this mode. Preserve
   local sprite rotation, existing pivot/offset order and independent
   UV flips. When true, retain accepted full signed world XY affine
   basis and reject tilt. Zero/nonfinite scale rejects geometry.
   The exact inheritance proposal needs owner approval and tests;
   leave existing legacy paths and accepted provisional resolver
   behavior untouched until approved. Existing get_world_scale()
   uses glm::decompose; do not assume it preserves authored axis
   signs through reflection and shear.

## Integration findings from pinned source review

- ProjectConfig.h has project_data and build_settings only, with
  required realms and starting_realm. Both load_project and
  load_project_from_file in ProjectManager.cpp deserialize ProjectConfig.
  External project creation reads the default project.json template
  using Cereal. The checked-in template still uses scenes and
  starting_scene. This is a concrete schema mismatch; validate and
  correct with focused creation/load regression in the descriptor
  batch, not by rewriting existing user projects. No native new
  project failure reproduced in this review.
- GameState.cpp owns a separate runtime ProjectManager after
  successful starting Realm instantiation. Engine's manager carries
  launch selection. Dispatch via GameState -> ProjectManager ->
  Project -> RealmManager; do not assume Engine's selection manager
  holds the live runtime Realm. Keep script update semantics and
  single frame ownership. No manual renderer use by gameplay scripts.
- SDL's raw-coordinate opt-in currently lasts until renderer shutdown.
  Editor/Launch/Game state transitions can reuse the renderer.
  Define reversible session acquisition/release, including setup
  failure and resize/input invalidation, before activating this in
  GameState. Do not reuse the previous snapshot after a rejected
  frame, resize, Realm change or session exit. Do not change legacy
  resize behavior globally. Actual event delivery/high DPI remains
  a native gate.
- Entity::render traverses all visible RenderableElements; current
  planar queue handles Sprite2D only. Do not quietly drop non-sprite
  renderables or draw Sprite2D twice. For initial explicit planar
  migration, reject unsupported mixed content with a clear diagnostic
  until a defined composition policy exists. Preserve existing
  spatial and legacy paths. No implicit switch to spatial after
  invalid selected planar Camera.
- RealmPortalPanel currently uses spatial renderer + FBO and its own
  sprite collection/model path. RealmDesigner also has separate
  spatial editing/debug rendering. Use shared planar geometry for
  explicitly planar game preview, preserve spatial editor navigation,
  overlays and picking contracts. Panel input is not main-window input.
  Authored YAML preview and runtime Cereal persistence are distinct;
  existing absence of Editor save remains a Ghost Test limitation.
- Engine runtime readiness (SGS-ARCH-001), native module ownership,
  native artifact trust and unrelated audit gaps remain open. A
  successful planar preparation must not be confused with a committed
  runtime session. No independent SGS-ARCH-003 closure yet.

## Proposed bounded implementation sequence

CRI077a: descriptor/settings compatibility, template correction,
validation and project creation/load tests; no default migration.
CRI077b: approved signed-scale rule with resolver tests and paired
native authored sprites; no changes to legacy rendering.
CRI077c: reversible session window setup and normal runtime dispatch,
snapshot invalidation, readiness checks, no silent unsupported
renderables, Engine/Game regression and native window smoke.
CRI077d: RealmPortal explicit planar preview and RealmDesigner
integration where appropriate, actual Editor regression; no new
renderer interfaces unless separately approved.
Then actual authored Ghost Test on both backends (import, placement,
scale, visibility, camera movement, window resize, input, exit;
save/reopen only when persistence is available), fresh coverage and
independent audit against the tested revision.

The proposal intentionally makes no production changes. Owner
review required for project intent/configuration and scale semantics
before caller migration. No new native build required for this
documentation-only checkpoint.

## Owner decision — 5 December 2026

Owner approved explicit project rendering intent and independent signed
scale inheritance for the new planar Sprite2D path, as proposed above.
Legacy descriptors and rendering remain compatible. Proceed with CRI077a
then CRI077b and the bounded integration sequence. No further approval
is needed for those agreed decisions; scope extensions remain separate.

## Deferred relationship feature — selective parent Transform inheritance

Owner floated optional parent rotation, scale and related inheritance
controls on child Entities, explicitly not for implementation now.
Example: a monster body with individually animated chained fireball limbs
as child Entities. A limb may follow the body's facing direction or
animate independently, then release rotation before detaching/falling
away. Goal: teach relationships visually and reduce animation/scripting
boilerplate, without requiring a bespoke hierarchy per gameplay effect.

Future design considerations (not approved API or serialization):
- Separate parent-child relationship from Transform inheritance policy.
  Preserve ownership/lifecycle semantics independently of pose controls.
- Distinguish rotation of a child's attachment offset (orbit around the
  parent) from rotation of the child's own facing/basis. Independent
  facing while following a rotating attachment point is a useful case.
- Consider translation, rotation and scale controls with existing full
  inheritance as the compatibility default. Define signed scale, shear,
  parent spaces, nested ancestry and noncommuting 3D transforms explicitly.
- Define toggling and reparenting semantics: keep world pose where
  representable, or retain local pose; do not silently promise exact
  preservation when a sheared world matrix cannot be expressed as TRS.
  Detaching a limb does not automatically apply physics, destruction or
  animation; these are separate decisions.
- Visual Scrying Mirror feedback and beginner-readable explanations,
  plus tests for pose continuity, parent motion, negative/zero scale,
  hierarchy changes and persistence, belong in a later ECS design batch.
- Keep this separate from Sprite2D use_entity_rotation (a rendering
  geometry option, not an Entity relationship option).

This note does not authorize new child inheritance flags, schema or
Transform changes during CRI077. Keep the Ghost Test and renderer audit
remediation on the existing course.

CRI077a implements the approved descriptor-only foundation; see
[CRI077a](cri077a-project-rendering-settings.md). Native acceptance pending.

## Editor descriptor/persistence finding — CRI077a native acceptance

Owner clarified that the actual Editor workflow relies on YAML/binary,
with JSON project opening not established. Pinned 4955da1c review:
LaunchState open callback records selected descriptor and directory,
then switches state; EditorState::on_enter retrieves the selected
path but loads fixed Assets/Scenes/default_realm.yaml from the project
directory instead of parsing the descriptor. RealmLoader expects YAML
Entities, not Cereal JSON entities. EditorDataMode is Live/Yaml, not
a descriptor format enum. TestProjectYaml.salixproj uses historical
scenes/starting_scene and lacks project_file. ProjectSettingsPanel
edits in-memory grid settings; Save Changes is still a persistence TODO.
The Engine's JSON path is accepted, but Editor open is not.
Do not imply binary Editor loading from archive unit tests.

Recommended for owner review: one typed project descriptor model,
YAML as canonical editable authoring format (human-readable,
diffable), retain Cereal JSON compatibility with actual tested
Engine descriptors, preserve old binary data and use explicitly
versioned compiled/runtime export if needed. Keep descriptor format
separate from Realm content format and EditorDataMode. Normalize
legacy scene/realm keys only in a deliberate compatibility loader,
reject conflicting aliases, derive project root from selected file
rather than stale absolute saved path. Share validated rendering
settings between Editor and Game; do not duplicate settings per
format. Keep application/window/backend preferences and editor-only
grid/navigation state separate from authored game configuration.
Metadata parsing must not load native game DLLs merely to open settings.
Actual YAML authored Realm to runtime integration and save/reopen
remain separate explicit gates; no implicit conversion or rewriting.
Recommend a bounded shared descriptor loader/Editor selection gate
before normal runtime/Editor dispatch. No format policy approved
or implemented by this note. CRI077b can proceed independently
under existing signed-scale approval.

## Owner approval — 5 December 2026

Owner agreed YAML-first editable authoring, one typed ProjectConfig,
JSON compatibility and eventual explicitly versioned binary deployment.
CRI077b accepted. Implement metadata-only shared reader in CRI077p1;
then connect Editor selection and runtime loading with compatibility
tests. Realm format conversion, save/reopen, binary deployment and
project settings UI are not implemented by this decision.

CRI077p1 accepted at 2b0ebf4c. Split caller integration into CRI077p2a
Editor selection/declared authored Realm and a subsequent runtime
descriptor integration gate. Legacy JSON pointing to an old scene is
metadata-readable but cannot be edited as YAML; choose the historical
YAML descriptor for that project. No hardcoded fallback or conversion.

CRI077p2a native selected Engine and full Editor regressions accepted
(expected be83d48d, console head omitted). CRI077p2b migrates actual
GameState startup to shared reader and selected-root metadata without
converting authored YAML Realm data or changing native DLL resolution.
Legacy ProjectManager callers remain on their existing JSON contract.

## Deferred feature — Save Realm as Draft (owner request, 5 December 2026)

Provide an Editor File > Save Realm as Draft action to export current
authored Realm content as readable YAML. This is separate from saving
project settings (.salixproj) and from generating runtime Realm data.
Useful for student experimentation, Git diff/review, external editing
and AI-assisted authoring. Current .salixproj and Realm content are
already separate data models/files; current authored YAML and Cereal
runtime .realm are not interchangeable. No final extension policy for
.rlm/.realm/.relm is decided here.

Recommended design for later review: export authored archetypes, not
transient simulation objects; preserve stable Entity/Element IDs,
hierarchy, ordering, visibility, camera selection, reflected property
values, unknown authored properties where supported, relative asset
references. Use deterministic, versioned YAML; validate a roundtrip
before offering import. Save a distinct draft copy without replacing
the original, silently changing the starting Realm or clearing its dirty
state. Provide explicit import/preview/diff and apply after validation;
reject invalid IDs, broken hierarchy and unsupported data rather than
silently dropping edits. No automatic script execution or native module
activation. Draft path, extension, version/history policy, merge
semantics and final menu/API names remain undecided. Drafts are not
compiled runtime exports. User asked to record, not implement now.
