# CRI074 — Shared planar submission proposal (owner review)

Source checkpoint 6097c009 (CRI073g native acceptance). This is a
documentation-only design gate; no interface change approved yet.
Owner direction: IRenderer is the generic 2D/common renderer;
IRenderer3D adds spatial capabilities. Do not introduce another
public renderer interface. Preserve current internal right-handed
math and working OpenGL, editor navigation and authored content.
New-project public coordinate default is Salix Standard (+Z forward)
but coordinate migration is not yet implemented.

## Current evidence and gap

SDL draw_sprite(Transform) builds XY corners using texture dimensions,
PPU and the full entity matrix, then maps through a centered Y-up
viewport. It ignores selected Camera position/zoom/roll. OpenGL's
Transform overload calculates local Z rotation, texture scale and
parent matrix and uses the active spatial camera. The matrix overload
uses the supplied model matrix and the active spatial camera.
Runtime Sprite2D passes its owner's Transform, tint and flips;
Editor has separate matrix queues, with inconsistent pivot/offset/
rotation-inheritance semantics. RealmManager binds a selected
Camera for the spatial pass only. CRI073b continuous Fit mapping,
real unparented and parented GL Camera pixel cases are accepted.
Neither common view presentation nor shared sprite submission is
implemented. Orthographic alone does not imply a planar game:
spatial orthographic cameras may observe arbitrary 3D geometry.

## Proposed minimal common operation (not approved API)

Prefer one explicit planar sprite operation on existing IRenderer,
illustrative signature:

    virtual void draw_planar_sprite(
        ITexture* texture,
        const PlanarSprite& sprite,
        const PlanarRenderView& view) = 0;

Names and layouts are provisional; these are ordinary value data,
not new interfaces. A resolved sprite carries an XY affine map from
a centered unit quad into world space, tint and explicit image flip.
Resolve dimensions/PPU, owner hierarchy and authored pivot/offset/
local rotation/inheritance before submission. A resolved view carries
a world-XY-to-logical affine map and logical canvas extent; it is
computed once for a supported planar render pass and passed by const
reference to every draw. It can represent camera pan, zoom, roll and
reflections without borrowing a Camera pointer. Keep Fit viewport
and native rounding in pass setup using the existing viewport contract
after its semantics are reconciled. Do not add per-sprite viewport
changes. No double SDL scaling or double Y inversion.

Both backends consume the same resolved sprite and view. SDL maps
quad corners and UVs into logical vertices. GL can map the same affine
quad using existing texture shader with appropriate screen projection;
no shader rewrite required by design, but native tests must verify
this route and state restoration. Existing Transform/matrix overloads
remain during migration. Spatial rendering retains IRenderer3D
camera/depth/matrix capabilities, including spatial sprite occlusion;
pure planar ordering is stable layer/traversal with alpha composition,
not an implicit 3D depth test. Keep draw_texture(Rect) as a separate
logical screen operation; reconcile its current GL semantics later.

This proposal avoids a new renderer interface, per-draw camera lookup,
global camera state, SDL-as-spatial, and a mandatory user render loop.
Alternative: shared set/clear-view operations plus existing draw_sprite
would need scope restoration and would still leave inconsistent
Transform-only sprite submission. Backend-specific casts would avoid
a common ABI change but duplicate orchestration and undermine the
generic 2D contract. The proposed operation changes a shared vtable,
so owner approval and all-consumer rebuild are required.

## Decisions and acceptance sequence

- Owner review of the one-operation approach before editing headers.
  No automatic selection based only on Camera::Orthographic.
- First establish a validated affine view resolver from real Camera
  and logical canvas, including supported XY plane, pan, zoom, roll,
  inverse input and rejection of perspective/nonplanar/invalid view
  for planar-only rendering. Do not silently replace an authored
  camera or reinterpret existing scenes. Explicit planar/spatial
  pass selection and camera-free policy must be settled; existing
  legacy dispatch stays until migration.
- Then introduce the agreed operation with native SDL/GL matched
  asymmetric pixels, preserving prior methods and tests. Resolve
  successful draw state and clipping at relevant boundaries.
- Share sprite resolution between runtime and Editor with stable
  ordering, actual alpha/pivot/flip cases. Reconcile logical canvas,
  window/drawable DPI, native rounding and Fit. No new setting schema
  without review.
- Integrate an isolated authored Ghost Test, no required user
  render calls; check actual Realm load and camera, asset visibility,
  movement, shutdown. Report project format or startup blockers.
  Independent SGS-ARCH-003 verification after evidence.

All unrelated audit findings queued. ISDLRendererAccess provisional.
No main/tag changes. No native build required for this record.
