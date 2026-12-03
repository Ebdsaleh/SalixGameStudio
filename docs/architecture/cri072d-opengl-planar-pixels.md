# CRI072d — OpenGL planar sprite pixel verification

Base 57e52329. Main stays fb4f6552. CRI072c accepted natively.
Continue the existing renderer workstream and SGS-ARCH-003 remediation.
No production changes, new interfaces, ABI changes, or unrelated fixes.

Establish the OpenGL side of the common planar sprite pixel contract
before migrating shared sprite submission or finalizing camera policy.
Use actual GL 4.5 context and a 96x64 single-sample offscreen RGB
framebuffer, an isolated generated 8x8 PPM with the same four quadrants
as CRI072b's SDL BMP, and a known identity-view orthographic projection
at PPU 10. Use matching top-left sample locations (invert GL readback
Y). Explicit black color/depth clear is test setup, not a change to
Engine clear semantics. Test only interior pixel colors with small
rounding tolerance; do not compare filtering at edges.

Three new cases exercise Transform overload translation/scale, four
flip modes, positive Z rotation, tint/alpha and unchanged background;
matrix overload equivalent resolved geometry; Transform overload
planar parent translation. Native results pending. This compares
expected sample colors, not whole-frame equivalence. The camera mock
supplies a deterministic projection, not a production game camera.
Do not infer actual Editor or standalone Ghost Test parity or claim
successful-draw GL state restoration. FBO/texture ownership follows
existing native test lifetime patterns. ISDLRendererAccess provisional.

Developer CMD:
```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Engine && salix configure && build_debug.bat SalixEngine_tests && build\Debug\SalixEngine_tests.exe --test-suite=CRI072a,CRI072b,CRI072c,CRI072d,*IRendererBatch*,*OpenGLRendererBatch*,*OpenGLTextureBatch*
```
Expected 185 cases (67 SDL selection + 115 GL selection + 3 new).
No full baseline, Editor/Game rerun or merge/tag. If pixel tests
fail, investigate real output before changing the expectation or
implementation. Next review shared camera/presentation and authored
sprite semantics with owner before changing their contract.
