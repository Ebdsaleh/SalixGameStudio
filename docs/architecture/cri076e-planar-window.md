# CRI076e — Explicit planar window setup and measured input snapshot

Base 3bb2f08c, CRI076d accepted. Add explicit Engine startup helper
prepare_planar_window, measured window/drawable snapshot, window
presentation and inverse mapping using that frame's returned view.
No persisted settings, no automatic dispatch or new virtual interface.
SDL concrete nonvirtual method and private Pimpl flag opt into raw
window coordinates until shutdown. Setup disables native logical size,
sets scale one, resets full viewport and clip. Only call at an explicit
session boundary before polling input; failure requires caller to abort
setup, not assume rollback. Legacy resize policy unchanged when not
opted in. In raw mode resize notifications reset the full viewport
rather than reinstate logical scaling. No target change. Native SDL
resize notifications may also update viewport; this is not an event
subscription or modification to the poller. GL setup validates owned
current context and default draw target; no GL state mutation.

Measurement uses SDL_GetRendererOutputSize for SDL and
SDL_GL_GetDrawableSize for GL, SDL_GetWindowSize for window coordinates.
Reject invalid dimensions, minimized windows, SDL logical scaling,
non-unit scale and bound offscreen targets. Recompute Fit on each
explicit window presentation. Input uses the same logical view and
measured ratios after valid submission; reject bars, failed frames,
nonfinite results. Caller owns snapshot invalidation after resize,
Realm switch or failed frame; main-window coordinates only, not
ImGui/panel coordinates. No claim of actual high-DPI event delivery.

Four new tests: raw SDL resize callbacks and window pixel/input
mapping; opt-in isolation and unsupported/fresh renderers; GL native
default-window presentation and mapping; rejection of bound FBO.
SDL resize callback exercised with synthetic notification dimensions,
not an OS-driven resize test. Native validation pending. No vtable
or class layout change. Existing callers, project appearance and
inheritance remain unchanged. Before actual migration, owner review
of explicit project pass intent and scale policy is still required.
No fresh coverage measurement or audit closure.

Developer CMD:

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Engine && salix configure && build_debug.bat SalixEngine_tests && build\Debug\SalixEngine_tests.exe --test-suite=CRI076e,CRI076d,CRI076c,CRI076b,CRI076a,CRI075b,CRI075a,CRI074c,CRI074b,CRI074a,CRI074p,CRI073a,CRI073b,CRI073c,CRI073d,CRI073e,CRI073f,CRI073g,CRI071,*Sprite2D*,*CameraBatch*,*RealmManager*,*RealmBatch*,Salix::ecs::Realm,Salix::ecs::RealmLifecycleRegression,Salix::ecs::RealmAdditional20261019,CRI068,CRI072a,CRI072b,CRI072c,CRI072d,*IRendererBatch*,*OpenGLRendererBatch*,*OpenGLTextureBatch*
```

Expected 1099 cases (1095 + four).

## Native acceptance

5 December 2026 ERIDU Windows x64 Debug, HEAD test/origin/test
f6bdcb93. Engine configure exit 0; SDLRenderer.cpp,
PlanarPresentationPass.cpp and affected Engine/test translation
units rebuilt; DLL and test executable linked successfully.
1099/1099 selected cases, 6541/6541 assertions, zero failures,
7461 intentionally filtered, doctest SUCCESS. Four new cases and
101 additional assertions. MSB8028 persists. Accept explicit native
window setup, synthetic resize callback behavior and measured
window/drawable input mapping in tested configurations. No actual
OS-driven resize or high-DPI event delivery acceptance. No new
coverage measurement. Proceed to CRI077 integration decision gate;
do not silently migrate existing callers.

## Session policy supersession — CRI077c1

Raw window setup now has an explicit release operation and a scoped
PlanarWindowSession for ordinary window state and density restoration.
A resize notification while active records the logical size the legacy
callback would have set. See cri077c1-planar-session.md. No automatic
caller activation yet.
