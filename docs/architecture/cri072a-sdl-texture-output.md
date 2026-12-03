# CRI072a — SDL texture drawing safety and native pixel evidence

Base a65295a1. main stays fb4f6552. CRI071h/h1 accepted; renderer
workstream continues under owner direction. SGS-ARCH-003 remains open
and in remediation; other audit findings remain queued.

Before restoring draw_sprite, verify the existing common draw_texture
path with actual backbuffer pixels. Previously a non-null foreign
ITexture produced a null dynamic_cast<SDLTexture*> and dereference.
Guard the live SDL renderer, texture wrapper type and raw handle
before issuing SDL_RenderCopy. Keep the existing screen rectangle
meaning and skip invalid arguments. This is not a full texture-owner
provenance system: a live SDL texture from another renderer is still
subject to SDL's own validation; stale/dangling pointers are not
made safe. No extra per-frame logging or new interface introduced.

Two tests in IRenderer.test.cpp, suite CRI072a. The first uses a fresh
uninitialized SDLRenderer. The second uses the existing Windows SDL
Engine fixture and a generated uniform BMP, checks that a foreign
texture leaves the backbuffer black, draws a valid texture, reads a
pixel inside the rectangle and one outside before present. Explicitly
disable logical scaling and set default viewport and unit scale in
the test, so this is a fixed pixel-rectangle test, not a DPI or camera
parity claim. Texture and temporary file are destroyed before Engine
shutdown. Actual Windows results pending; no tests or assertions
removed. Existing Sprite2D and GameState behavior unchanged.

Next restore the planar sprite path, with clear world/screen conversion
and transform semantics from CRI070; retain the existing interfaces
while agreeing any necessary additional design changes. Keep the
provisional ISDLRendererAccess status. The native sprite and integrated
Ghost Test are not completed by this batch.

No shared virtual ABI change; focused SDL tests only.
Developer CMD:
```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Engine && salix configure && build_debug.bat SalixEngine_tests && build\Debug\SalixEngine_tests.exe --test-suite=CRI072a,*IRendererBatch*
```
Native validation pending. No full baseline, Editor or Game regression
required for this localized SDL draw_texture change. No merge or tag.

## Native acceptance

ERIDU console at fdd8fdb8 (HEAD test, origin/test), fast-forward,
configure and Debug SalixEngine_tests build successful. CRI072a plus
*IRendererBatch*: 64/64 cases, 209/209 assertions, 8374 intentionally
filtered out, doctest SUCCESS. The foreign-texture rejection,
inside RGB (40,80,120) and outside/background black pixel checks
passed. This is actual SDL backbuffer evidence for draw_texture,
not yet sprite or cross-backend parity.
