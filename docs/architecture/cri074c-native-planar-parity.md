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
