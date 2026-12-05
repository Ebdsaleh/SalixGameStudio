# CRI077 — Integrate the accepted planar rendering path

Status: proposal for owner review, not implemented.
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
