# CRI070 — Rendering semantics and screen presentation

Status: proposed contract for review, not implementation or an approved
project file schema. Source reviewed at 9e660320. CRI069 synchronized
on ERIDU, test, fast-forward; imgui.ini and application log preserved.

## UX goal

A developer imports an image, adds a Sprite2D to an Entity, positions
it in a Realm and presses Play. Salix automatically supplies the frame
loop, camera, presentation and graphics calls. Python is the intended
default gameplay language; ordinary scripts do not call render or
supply graphics arguments. Advanced features are opt-in. Keep a common
Engine-controlled rendering pipeline for SDL and OpenGL, not separate
gameplay loops. The first playable level tutorial goal is 30–60 minutes.

## Confirmed source conventions

- Transform stores local XYZ positions, Euler rotation in degrees, and
  dimensionless scale (default 1,1,1); unrotated direction helpers use
  +X right, +Y up, -Z forward. Parent transforms are supported, though
  their edge cases and persisted links require separate review.
- Sprite2D defaults to centered normalized pivot (0.5,0.5), white tint,
  no flips, local rotation zero, sorting layer zero, and
  use_entity_rotation false. The pivot comment defines (0,0) top-left.
- Camera defaults to perspective, aspect 16:9, 45 degree FOV, ortho
  height 10, near 0.1 and far 1000. Camera and EditorCamera use GLM
  view/projection matrices and full vertical orthographic size.
  DummyCamera supplies identity matrices; it is not a validated
  game-view fallback.
- WindowConfig is title/width/height, default 1280x720. ApplicationConfig
  defaults SDL, Launch, ImGui, SDL timer, 60 FPS; these are struct
  defaults, not evidence of actual launcher configuration. SDLWindow
  creates a resizable high-DPI OpenGL-capable window. No common logical
  game resolution or aspect-fit policy is established by these defaults.
- OpenGL's default PPU is 100; SDL's accessor returns 1 and setter is
  ineffective. Runtime Sprite2D uses the Transform overload; the Editor
  computes its own final sprite matrices, using local offset, rotation,
  pivot, flip and sorting layer. With use_entity_rotation false the
  Editor uses world translation only (not full world scale/rotation);
  the comment says billboarding but does not prove camera-facing
  orientation for arbitrary view rotations.
- RealmDesigner and RealmPortal are separate offscreen views; Portal
  selects an active game camera or its failsafe. The standalone Game
  path does not yet establish an equivalent complete camera contract.

## Proposed coordinate and presentation contract

Keep existing world XYZ conventions, do not change stored coordinates.
In an XY 2D Realm positive X moves right and positive Y moves up.
Positive Z rotation is counterclockwise viewed from +Z; local angles
are degrees. 3D uses the same world axes. Screen/UI coordinates are
logical pixels from top-left, X right, Y down. A sprite pivot is
normalized from texture top-left, independent of world-axis direction.
Conversions belong to rendering orchestration, not gameplay scripts.

Separate these quantities:

- World position/size: world units, unaffected by monitor dimensions.
- Texture dimensions: asset pixels.
- PPU: asset pixel density, texture width / PPU = world width at unit
  scale. Recommend 100 as initial compatibility default for existing
  OpenGL content, configurable per project after schema review.
- Logical game resolution: intended canvas dimensions/aspect for the
  game's view and HUD. Recommend 1280x720 for new projects as a
  suggested default, not a hardcoded runtime fallback or requirement.
- Window dimensions: logical OS window size; fullscreen/windowed mode
  independent of logical game resolution.
- Drawable dimensions: physical framebuffer pixels; account for DPI.
- Viewport: portion of the actual output that presents the game.

Proposed default presentation: Fit (preserve aspect, show complete
canvas, bars where needed). Optional Stretch (distort), Fill (crop),
integer scaling for pixel art where appropriate, and adaptive/expand
view (deliberately alter visible world extent) are distinct policies,
not automatic consequences of resizing. Do not make an offscreen
framebuffer mandatory for simple SDL games merely to implement Fit.
Logical resolution need not equal internal GPU render resolution.
No resolution change should modify authored Transform or PPU.

Example: 640x480 logical canvas in 1920x1080 drawable, Fit scale 2.25,
viewport 1440x1080 at (240,0). Fullscreen does not imply stretching.
Map pointer coordinates through DPI and the inverse presentation
transform; input in bars is outside the game, not a valid edge click
unless explicitly requested. For integer-pixel viewports specify
rounding and handle zero/minimized dimensions without division by zero.
This is a proposed default, not an explicit user approval.

## Cameras

A new 2D project should display ordinary sprites immediately without
the developer configuring camera matrices. Recommend a template-created
ordinary orthographic Camera, centered on the initial content (e.g.
world origin), looking along -Z with valid near/far distance. No
implicit serialized asset creation as runtime recovery. If a script-free
2D runtime fallback is chosen, make it transient, explicit and
deterministic. A 3D project should use an authored spatial camera or
diagnose a missing required camera. Do not claim identity DummyCamera
is sufficient for either. Preserve an authored main camera; editor
navigation camera is independent and must not silently replace it.
Orthographic and perspective are projections, not different game types.

The relationship between logical canvas and orthographic height is a
design choice: recommend a new 2D template starts with logical height
/ PPU world units (one asset pixel per logical pixel at scale 1),
while existing authored camera height stays authoritative. Camera zoom
changes visible extent, not asset density. Resize Fit changes output
scale without changing the logical camera aspect. The editor navigation
viewport may independently expand or zoom; game preview should use the
chosen game presentation policy.

## Shared sprite semantics

Define the simple common 2D subset as planar translation, Z rotation,
scale, texture tint/alpha, normalized pivot, offset, flip, and stable
sorting layer. Center pivot is default. In world units, a 100x50
texture at PPU 100 has size 1x0.5 at unit scale; scale 2,3 gives 2x1.5.
Preserve parent transform effects where representable. Do not silently
discard a user's scale because rotation inheritance is disabled.
Define the meaning of use_entity_rotation and any true billboarding
separately; existing assets must not be silently reinterpreted.

Recommend higher layers render later in a 2D pass, stable insertion
order for equal layers. Keep transparency ordering correct before
batching. SDL_RenderCopyEx-style rectangle drawing alone cannot
represent arbitrary shear or perspective. Review SDL_RenderGeometry
availability/version if needed for affine quads; explicitly constrain
or reject unsupported spatial features instead of silently no-op.
GPU draw batching is a future optimization, not required to establish
semantic parity. HUD/screen-space is separate from world-space sprite
submission; it should not accidentally inherit the gameplay camera.

## Migration gate and acceptance vectors

1. Keep CRI068 visibility contract; hidden does not mean inactive.
2. Resolve project presentation and sprite semantics before moving ABI.
3. Introduce a backend-neutral resolved 2D command or equivalent
   minimal signature only after inspecting all consumers; use pure
   math helpers shared by runtime and Editor where justified.
4. Test Fit (including example above), matching aspect, odd dimensions,
   DPI input mapping and zero-sized/minimized windows.
5. Test centered and top-left pivots, scale, positive rotation,
   flip/tint, stable equal-layer order, parent transforms and missing
   texture/invalid PPU. Compare SDL and GL logical output for common
   subset; test actual pixels in Ghost Test, not only mock counters.
6. Separate 3D-only capabilities incrementally, preserve Editor
   OpenGL behavior and GUI adapters; rebuild all DLL consumers when
   shared virtual interfaces change. Fix SDL foreign-texture guard and
   GL early-return state issue in focused changes.
7. No mandatory renderer pointer, delta-time argument or manual
   drawing call in ordinary future Python gameplay. Do not implement
   Python or add a new game loop in this phase.

Proposed decisions require review: presentation policy, default canvas
and PPU, camera template/fallback, sprite rotation inheritance and
unsupported feature diagnostics. No project descriptor migration,
production change, tests, coverage run or release tag in CRI070.
Main remains the pre-refactor milestone. No build required for this
document.
