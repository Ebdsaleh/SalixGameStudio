# CRI073 — Shared rendering contract design gate

Source and native checkpoint: 8a1d4fc6 (CRI072d accepted).
Owner direction: finish the renderer workstream and overlapping
SGS-ARCH-003 before unrelated audit remediation. Preserve common
IRenderer and generic spatial IRenderer3D. ISDLRendererAccess remains
provisional; no new interface or schema is approved here.

## Evidence and remaining gaps

- SDL and GL independently pass matched planar interior pixel tests.
  SDL currently uses a centered viewport and PPU; GL uses a supplied
  camera projection. Matching test projection is not a runtime camera.
- GameState commits the runtime session after Realm instantiation and
  delegates render to ProjectManager. It does not itself establish
  the authored Realm camera. Realm::render traverses visible,
  nonpurged entities. Realm has a raw active camera and persisted
  main-camera entity ID. Reconcile camera selection, restoration and
  lifetime at the Realm/session boundary; do not use Editor navigation
  camera or an identity DummyCamera as a game camera by accident.
- Camera defaults to perspective; orthographic size is full vertical
  world extent. Camera::get_view_matrix uses local transform position
  and direction; parented camera pose needs review. set_viewport_size
  checks only zero height; invalid dimensions and projection inputs
  need deterministic treatment. set_2D_mode only stores a boolean.
- Runtime Sprite2D forwards its owning Transform, tint and flips.
  RealmPortal (and earlier reviewed RealmDesigner) compute separate
  matrices using local rotation, offset, pivot and layer. Portal
  drops world scale as well as rotation when use_entity_rotation is
  false, and sorts with std::sort (no stable tie-order guarantee).
  Its pivot correction uses (0.5-pivot.y) in a Y-up quad; verify
  top-left and bottom-right anchoring and flip behavior with actual
  asymmetric pixel cases before correcting authored output.
- Successful GL draw state management differs between overloads;
  CRI072c only fixes missing-camera rejection. SDL set_viewport remains
  a no-op, resize changes logical size. GL draw_texture(Rect) still
  interprets the rectangle through a world Transform. Neither is a
  finalized screen-space/presentation contract.

## Recommended decisions (awaiting owner agreement)

1. Keep world X right, Y up, degrees, Z rotation counterclockwise;
   screen/HUD coordinates are logical pixels, origin top-left, Y down.
   PPU 100 remains compatibility default, not a forced project setting.
2. Use the existing Camera element, not a separate mandatory 2D camera
   class. New 2D template: orthographic, centered on initial content,
   valid near/far, authored height initially logical height / PPU.
   Preserve existing camera values. A camera-free simple 2D game may
   use an explicit transient centered view; never create or save an
   authored asset as recovery. Missing required spatial camera should
   be diagnosed. Define how the existing common renderer obtains a
   resolved planar view before selecting an API.
3. Fit is recommended default presentation; distinguish logical canvas,
   window, drawable, viewport and world dimensions. New template
   logical 1280x720 is a suggestion only. Camera zoom changes view
   extent, not PPU. Do not make SDL use an offscreen target solely
   for Fit. Do not modify existing project descriptors at this gate.
4. Sprite pivot normalized from top-left, center default; local
   rotation and offset apply consistently. Preserve world scale when
   entity rotation is disabled. Define rotation inheritance and true
   camera-facing billboarding separately; do not silently change
   existing assets. Flips mirror image around its authored anchor
   according to a single documented rule. Higher 2D layers later,
   stable traversal order for ties. Keep visibility independent of
   update. No ordinary user render() call.

## Bounded migration after approval

A. Pure math acceptance vectors for world-to-view, Fit viewport,
   inverse pointer mapping, invalid/minimized dimensions, pivot/offset,
   scale and rotation/flip. Preserve current APIs initially; do not
   introduce an abstraction for its own sake.
B. Resolve real Camera selection, lifetime and projection at render
   orchestration boundary, once per pass. No unrelated startup-result
   or native-plugin redesign. Add authored camera and transient view
   tests, including missing/purged camera and resize. Preserve editor
   navigation view.
C. Share resolved sprite data/math among runtime and Editor, one
   consistent planar path for SDL and GL. A minimal nonvirtual helper
   is preferable where sufficient; any common ABI change requires
   explicit design review and all-consumer rebuild before integration
   tests. Keep spatial rendering capability separate. Stable layer
   ordering and actual multi-sprite alpha output; avoid introducing a
   second game loop or optimizing GPU batching before correctness.
D. Reconcile screen-space draw_texture, SDL viewport and resize
   behavior, GL successful-draw state and presentation as needed for
   the shared contract. Test real camera projection, aspect fit,
   resize, input and pixel output rather than mock counters alone.
E. Integrated Ghost Test: same isolated authored content and asset
   pipeline in both renderers, automatic Entity/Element render and
   update, valid camera and visible ninja ghost, clean shutdown.
   Use C++ gameplay smoke only once its prerequisites are sound.
   Record limitations if project format/startup blocks the smoke;
   seek approval before opening unrelated audit work. Refer
   SGS-ARCH-003 to auditor after applicable evidence is complete.

No implementation or additional virtual interface introduced here.
The exact 2D submission shape, camera fallback, project metadata and
rotation/flip compatibility policy are decisions for review, not
approved behavior. No tests needed for documentation-only commit.
Main and historical release tag unchanged. Full native regression at
substantial integration gate; no repeated baseline coverage campaign.

## Owner decision — 3 December 2026 (supersedes coordinate proposal above)

The owner explicitly selected Unity-style world coordinates as the
default for new Salix projects, consistent with the motivation for
creating Salix as an alternative to Unity. Call the proposed public
preset Salix Standard: +X right, +Y up, +Z forward (left-handed).
Jump increases Y; fall decreases Y; forward increases Z. Negative
coordinates remain valid. The earlier -Z-forward convention is the
existing implementation, not the new-project public design default.

The preceding discussion also established the owner's preference for
an initially bottom-left 2D world view, selectable conventions for
porting gameplay logic, and independent camera orientation/perception
effects. Retain a fixed world origin while moving the camera; never
tie authored world positions to a changing window or viewport size.
Top-left/Y-down remains the GUI and logical screen convention.
Project convention and per-camera view effects must be independent:
rolling or reflecting one camera must not change physics, other
cameras, entity transforms or the world's coordinate convention.

Implementation recommendation, not a completed migration: keep the
existing right-handed internal math and translate at well-defined
public coordinate boundaries. Existing projects without explicit
metadata retain their legacy semantics; no automatic reinterpretation
or mass coordinate migration. A future Traditional 2D Y-down option
and legacy preset are planned, not required in the first batch.
The precise metadata schema, API names, Euler rotation order/signs,
full transform conversion, script/physics boundaries and conversion
of already-authored content remain design and test obligations.
Matching axis directions alone is not full Unity API or rotation
compatibility. Imported assets must use the actual source format's
axis, handedness and unit conventions, not a hardcoded Blender
assumption. Reflections require correct winding, normals, tangents,
hierarchy and animation treatment where applicable.

CRI073a should first establish pure, tested coordinate conversion
and view/presentation math without changing renderer virtual
interfaces or existing Transform behavior. For the proposed Z
reflection S = diag(1,1,-1), convert points and directions by S,
and equivalent affine transforms by homogeneous S*M*S (including
translation). Rotation conversion is not a blanket negation of all
Euler angles. Test round trips, directional semantics, parent-child
composition and preservation of legacy values; separately test
camera framing and inverse input mapping. Integrate project settings
and gameplay consumers incrementally after these foundations pass.
Per-camera roll, reflection, zoom and advanced perception effects
are future work; do not implement post-processing at this gate.

This decision record changes documentation only. The accepted
CRI072d pixel milestone remains valid for its tested old internal
convention. No runtime defaults, project descriptors, tests, public
interfaces or production code changed. No new native validation
required. ISDLRendererAccess remains provisional; SGS-ARCH-003
remains in remediation, all other audit findings queued. No main
or release-tag changes.
