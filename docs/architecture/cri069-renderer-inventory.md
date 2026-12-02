# CRI069 — Renderer interface inventory and migration boundaries

Source snapshot: 618c5198 (CRI068). main remains fb4f6552.
Review only: no production or test code changes. This is a complete
declaration-level inventory of the existing IRenderer header, with
confirmed primary consumers and a targeted test dependency review.
It is not an exhaustive reference search across every translation unit.
Before moving each method, search all source and test consumers and
compile every DLL consumer against the changed interface.

## Method inventory

All 36 non-destructor virtual operations are classified below; the
virtual destructor stays in the common interface. The destinations are
proposals, not a finalized ABI. Abbreviations: RD = RealmDesignerPanel,
RP = RealmPortalPanel, ES = EditorState, GL = OpenGLRenderer.

| Existing operation(s) | Candidate responsibility | Confirmed consumer / note |
| --- | --- | --- |
| initialize, shutdown | Common lifecycle | Engine creates/owns concrete renderer; backend lifecycle |
| begin_frame, end_frame | Common frame lifecycle | Engine::render |
| clear, get_clear_color | Common output | RD/RP and ES clear; color query remains useful |
| get_window, on_window_resize | Common window/resize | Engine, InitContext, ES; preserve IWindow ownership |
| load_texture | Common resource creation | AssetManager::get_texture uses backend; preserve texture provenance |
| draw_texture | Common 2D | SDL uses RenderCopy; GL delegates to transform-based draw_sprite; semantics not equivalent yet |
| draw_sprite(texture, Transform*, Color, SpriteFlip) | Common 2D intent, signature to review | Sprite2D::render; SDL no-op; GL world transform/camera/PPU |
| set_pixels_per_unit, get_pixels_per_unit | Shared world-unit policy or common 2D context | GL sprite path; RD/RP final matrices; ES; SDL ignores setting and reports 1 |
| set_viewport | Shared output/viewport policy | RD/RP; SDL no-op, not intrinsically 3D |
| set_active_camera, get_active_camera | Spatial view capability; 2D camera semantics separately required | GL, ES, RD/RP; Engine sets DummyCamera on GL; SDL no-op/null |
| clear_depth_buffer | Spatial/depth capability | ES uses; GL implements, SDL no-op |
| draw_sprite(texture, mat4, Color) | Spatial submission or shared resolved sprite command | RD/RP; GL uses view/projection and final model matrix; default no-op in base |
| draw_wire_box, draw_line, draw_sphere | Spatial/debug drawing | RD gizmos/grid/colliders use wire box and line; sphere default no-op; GL implements |
| get_line_width, set_line_width | Debug drawing style | GL implements; base fixed/no-op, direct tests; verify any additional consumers |
| create_framebuffer, delete_framebuffer | Render-target lifetime | RD/RP; SDL returns 0/no-op |
| bind_framebuffer, unbind_framebuffer | Render-target binding | GL pass implementation; mock and contract tests; SDL no-op |
| get_current_framebuffer_binding, restore_framebuffer_binding | Backend state restoration | Exposes GLint; GL binding state, contract tests; not portable public handle |
| begin_render_pass, end_render_pass | Render-target/pass scope | RD/RP; GL saves/restores FBO binding; SDL no-op |
| get_framebuffer_texture_id | GUI texture bridge | RD/RP ImGui image presentation; currently ImTextureID |
| get_sdl_window | Platform integration | Backend window access; avoid forcing SDL into future graphics-independent contract |
| get_sdl_gl_context | GL platform context | SDL returns null; GL-specific integration |
| get_native_handle | Backend-specific GUI bridge | SDLImGui casts to SDL_Renderer*, OpenGLImGui casts to SDL_GLContext; untyped handle is not a uniform semantic |
| as_opengl_renderer | Concrete backend escape hatch | RD draws camera/debug cube; GL returns this; base null |

Do not assume methods with no confirmed production caller in this
targeted review are unused. Existing test callers count as consumers.

## Important findings

1. Engine controls frame begin/end, selected state rendering and GUI.
   AssetManager loads textures via IRenderer. Sprite2D passes texture,
   Transform, tint and flip to IRenderer. Neither ordinary gameplay nor
   the Python-facing API needs graphics API handles.
2. SDLRenderer creates an accelerated SDL_Renderer and uses RenderCopy
   for draw_texture, but draw_sprite is deliberately a no-op. PPU and
   viewport setters are ineffective, camera and framebuffer operations
   are unsupported. SDL2 platform services remain useful with OpenGL.
3. GL draw_texture delegates to draw_sprite with a temporary Transform.
   The Transform overload requires a camera and uses texture size/PPU,
   Z rotation, scale/flip and parent model matrix. The matrix overload
   accepts a resolved model and still uses active view/projection.
   Thus the existing Rect API is not yet guaranteed screen-pixel
   equivalent across backends. Define the semantics before migration.
4. RD and RP already independently collect visible Sprite2D RenderJobs,
   sort by layer, calculate matrices and call the matrix overload in
   offscreen passes. This is not proof of GPU batching. Runtime and
   Editor currently have different submission paths.
5. ES checks specifically for OpenGLRenderer in initialization, installs
   its camera, clears depth and resets a purged active camera. Merely
   replacing the interface hierarchy will not make the Editor SDL-
   compatible. Preserve the current OpenGL Editor while repairing SDL
   standalone rendering.
6. Native GUI integration depends on matching backend types. Keep that
   validation and move native access toward an explicit adapter rather
   than expose OpenGL/SDL handles in all gameplay-facing interfaces.
7. GL draw_sprite(Transform*) disables depth writes before checking for
   an active camera, so the early return can leave changed GL state.
   Record for a dedicated fix; do not mix it into this documentation
   batch. Also review sprite overload differences in blend/depth state
   and render-pass restoration, not just the virtual method names.
8. SDL draw_texture uses dynamic_cast<SDLTexture*> and dereferences the
   result without a null check. Foreign texture provenance requires a
   deliberate validation policy; do not claim all backend textures are
   interchangeable.
9. RenderableElement3D already exists as an abstract Element base.
   A future concrete model Element should express visual data rather
   than require scripts to manage GPU execution.

## Contract to establish before editing ABI

- Define logical screen-space coordinates independently of world-space
  units and physical window/drawable size. Establish origin, Y axis,
  pivot, rotation convention, scale, PPU, tint/alpha, flip, ordering,
  parent transforms, camera selection and resize/aspect policy.
- Common IRenderer must promise working basic 2D operations. A 3D
  extension inherits common functionality; do not require arbitrary
  3D transforms to be supported by a basic 2D backend.
- Orthographic is a projection, not a synonym for 2D. OpenGL needs
  both projections and both screen/world presentation.
- A render target is not inherently 3D. Keep offscreen/GUI interop
  separate in concept; introduce an additional interface only where
  justified by consumers. Prefer engine-neutral resource handles.
- No per-Entity capability discovery; validate the selected backend
  and resolve borrowed capability references at an appropriate setup
  boundary. Maintain automatic Engine-driven update/render separation.
- No new global renderer or manual gameplay draw requirement. Preserve
  explicit internal dependencies and beginner-friendly Python APIs.

## Test migration inventory

Confirmed shared mock: src/tests/SalixEngine/mocking/rendering/
MockIRenderer.h implements the monolithic interface (including mock
framebuffer, camera, PPU, depth and debug behavior). GameStartup tests
derive from it. Preserve the assertions for supported behavior as
methods move; distinguish common and spatial test doubles when useful.

Confirmed direct contract tests: SalixEngine/rendering/IRenderer.test.cpp
(includes SDLRenderer and mock), rendering/opengl/OpenGLRenderer.test.cpp.
The Editor's RealmDesignerPanel, RealmPortalPanel and EditorState tests
assert framebuffer lifecycle, render passes, viewport/camera changes
and use backend probes. Existing OpenGL tests also characterize
guard/no-op behavior. Such tests are not proof of visible pixels.

Before editing: search the rest of Engine/Editor/Game tests and shared
fixtures for inherited overrides and base-typed calls, including
AssetManager, Sprite2D, Engine, ImGui backends and input/window paths.
Compile all three DLL consumers together for virtual ABI changes.
Run focused affected suites after each change; actual Ghost Test
requires real rendering, not just mock draw counters.

## Next stage

CRI070: agree on shared screen/world sprite semantics and output
resolution/viewport behavior from the developer perspective, including
default camera behavior. Then choose minimal interface extraction
boundaries and plan each migration. Do not yet claim renderer
capabilities or implement Python, batching or a new game loop.
Runtime readiness/InitContext work from CRI067 remains outstanding.

No rebuild required for CRI069; no new coverage claim. Main and tags
remain untouched.
