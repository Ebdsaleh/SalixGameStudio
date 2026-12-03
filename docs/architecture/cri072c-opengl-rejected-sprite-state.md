# CRI072c — OpenGL rejected sprite draw state safety

Base 58e2fbde. Main remains fb4f6552. CRI072b accepted.
Directly addresses the CRI069/070 source-confirmed OpenGL early-return
defect in the ongoing SGS-ARCH-003 rendering workstream. The Transform
sprite overload previously disabled depth writes and bound its shader
before checking whether a camera existed. Move that check ahead of
both GL mutations. Preserve existing diagnostic and successful draw
behavior. The matrix overload already rejects missing camera before
state changes and is not modified.

One new native test resolves GL context entry points using SDL and
checks GL_DEPTH_WRITEMASK and GL_CURRENT_PROGRAM after both overloads
reject a missing camera, with both true and false initial depth masks.
Uses the existing native GL fixture and isolated PPM image. Rename
the obsolete existing test label; its assertions stay intact.
No additional interfaces, shared ABI changes, new rendering policy,
or unrelated audit fixes. This does not establish full GL state
restoration after successful drawing, shader readiness, alpha parity
or shared camera semantics. Those remain separate rendering work.

Native validation pending. Developer CMD:
```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Engine && salix configure && build_debug.bat SalixEngine_tests && build\Debug\SalixEngine_tests.exe --test-suite=CRI072c,*OpenGLRendererBatch*,*OpenGLTextureBatch*
```
No full coverage baseline or Editor/Game regression required for this
localized guard-order change. Keep ISDLRendererAccess provisional.
Next reconcile common sprite placement and screen/world projection,
then validate shared submission and Ghost Test. No audit closure,
merge or tag changes.

## Native acceptance

ERIDU fast-forward to 57e52329 (HEAD test, origin/test), configure and
Debug SalixEngine_tests build successful. CRI072c plus
*OpenGLRendererBatch* and *OpenGLTextureBatch*: 115/115 cases,
265/265 assertions, 8327 intentionally filtered, doctest SUCCESS.
The two rejected sprite overloads preserve both tested initial depth
masks and program zero. Deliberate shader/texture failure-path
diagnostics do not constitute new failures. No coverage rerun.
