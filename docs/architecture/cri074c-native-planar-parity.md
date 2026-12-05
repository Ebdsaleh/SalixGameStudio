# CRI074c — Extended native planar pixel parity

Base 24493b8e. CRI074b selected ABI regression accepted. This batch
adds tests only; no new renderer interface, shader, production
implementation, project schema or dispatch changes.

Ten native test cases (five SDL, five OpenGL) reuse existing real
backend fixtures. Four paired scenarios share one test-only helper:
overlap in both submission orders, actual RGBA texture alpha from
identical generated TGA bytes, opposite-facing real Camera reflection
with vertical/both image flips, and partially/fully off-canvas
geometry. Sample interior RGB rather than comparing whole buffers
across different rasterizers, using 0-2 channel tolerance. Alpha
is verified by compositing onto blue, not by inspecting destination
alpha (the existing GL offscreen target is RGB). SDL uses its
native drawing region, GL its existing 96x64 offscreen target;
expectations are expressed relative to the region.

Extra SDL case checks rejection of non-unit scale and preservation
of texture modulation/blend settings. Extra GL case checks restoration
of active legacy texture shader matrices/tint, scissor, blend
equations and polygon mode on a successful draw. Existing CRI074b
tests cover basic depth, bindings and viewport restoration. Native
validation pending. Not a comprehensive arbitrary GL state or
texture ownership guarantee. Fit, DPI, nonzero viewport origin,
filtering parity, performance and runtime/editor migration remain
separate. No save feature or audit closure.

Developer CMD:

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Engine && salix configure && build_debug.bat SalixEngine_tests && build\Debug\SalixEngine_tests.exe --test-suite=CRI074c,CRI074b,CRI074a,CRI074p,CRI073a,CRI073b,CRI073c,CRI073d,CRI073e,CRI073f,CRI073g,CRI071,*CameraBatch*,*RealmManager*,*RealmBatch*,Salix::ecs::Realm,Salix::ecs::RealmLifecycleRegression,Salix::ecs::RealmAdditional20261019,CRI068,CRI072a,CRI072b,CRI072c,CRI072d,*IRendererBatch*,*OpenGLRendererBatch*,*OpenGLTextureBatch*
```

Expected 878 cases (868 accepted + ten). No shared ABI change;
no repeat all-consumer build required. No new coverage measurement.
SGS-ARCH-003 remains in remediation.

## Native failure and corrective batch

5 December 2026, ERIDU Windows x64 Debug, 3fa8c4a1:
configure exit 0, both test translation units compiled and linked.
878 selected cases, 876 passed, two failed, 7638 filtered;
4492 assertions, 4487 passed, five failed. All eight paired
overlap/texture-alpha/reflection/clipping scenarios passed.
SDL modulation was reset to 255,255,255,255 instead of
31,63,127,91 after a valid planar draw. OpenGL polygon query
first value matched LINE; second zero-initialized slot remained
zero. Other state checks passed. MSB8028 persists.

Fix SDL planar path only: capture and restore color/alpha modulation
as well as blend around SDL_RenderGeometry, including draw failure.
SDL2 geometry uses per-vertex modulation (SDL2 wiki SDL_RenderGeometry);
the observed native implementation mutates the texture's copy state.
Retain explicit vertex tint and existing invalid input rejection.
Strengthen the existing test with pre-draw, rejected draw, successful
draw and post-readback state checks, and a native RenderCopy RGB probe.
No tolerance changes to previous pixel expectations.

OpenGL 4.5 core spec section 14.6.4 and table 23.10 describe a
single polygon mode for both faces. Test confirms core profile and
LINE before the draw, retains two-slot storage for drivers returning
a pair, and verifies the same query results after the draw. A sentinel
distinguishes an unwritten second slot from a returned value. Existing
OpenGL restoration already uses the first slot with FRONT_AND_BACK;
no GL production change. Other uniform/scissor/equation/pixel assertions
are unchanged. No removed tests. This correction has not yet been
natively executed. Repeat the original 878-case regression; the
assertion count will increase. No virtual ABI change. Engine DLL is
modified so rebuild via the existing Engine test target. No new
coverage measurement or audit closure.

## Corrected native acceptance

5 December 2026 ERIDU, HEAD test/origin/test 6c2acbc8.
CMake configure exit 0, SDLRenderer.cpp and both renderer test
translation units compiled, Engine DLL and test executable linked.
878/878 selected tests, 4535/4535 assertions, zero failures,
7638 intentionally filtered, doctest SUCCESS. Both previous failures
resolved, including strengthened modulation and RenderCopy checks.
43 additional assertions vs first CRI074c attempt, 416 more than
CRI074b. MSB8028 persists. This accepts isolated matched-region
native RGB parity and the tested state restoration, not full runtime
integration, filtering/performance or every native state. No fresh
coverage measurement. Proceed to shared Sprite2D geometry.
