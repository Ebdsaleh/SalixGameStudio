# CRI071c — Explicit spatial viewport test double

Base 50577a40; main remains fb4f6552. CRI071b accepted natively.

HeadlessGuiFixtures RenderProbe now implements IRenderer3D directly,
rather than inheriting SDLRenderer. Preserve its captured matrix draws,
texture loads, wire boxes, lines, camera, PPU query, viewport dimensions,
framebuffer IDs, and render pass counters. Stub unexercised legacy
operations without allocating any native window or graphics resources;
initialize returns false because this is not an actual backend. The
fixture retains its non-OpenGL identity, so existing EditorState
startup rejection continues to test the actual OpenGL requirement.
CRI071b's negative frame test uses a separate SDL-derived probe with
a clear counter and explicit RTTI assertion; no old assertion removed.
Three compile-time checks and one CRI071c test establish spatial identity,
abstract contract completeness and matrix submission capture.

Test-only changes; no production source, ABI, serialization or coverage
filter changes. Shared fixture may affect additional Editor tests;
focused viewport and state suites are the immediate gate. Native
validation pending. Next migrate panel camera/matrix draw callers to
IRenderer3D, then remove legacy common spatial methods after scanning
all consumers. No actual GPU rendering is established by these tests.

## Native validation (Developer CMD)

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Editor && salix configure && build_debug.bat SalixEditor_tests && build\Debug\SalixEditor_tests.exe --test-suite=CRI071b,CRI071c,EditorCRI*_RealmDesignerPanel,EditorCRI*_RealmDesignerToolbar,EditorCRI*_RealmPortalPanel,EditorCRI*_EditorState
```

No full Engine or Game regression or coverage rerun needed.

## Native acceptance

ERIDU console at b0be6b92 (HEAD test, origin/test), fast-forward,
configure SUCCESS, Debug SalixEditor_tests build successful.
Focused CRI071b/CRI071c and RealmDesignerPanel/Toolbar,
RealmPortalPanel and EditorState suites: 257/257 cases,
1425/1425 assertions, 892 filtered out, doctest SUCCESS.
No new coverage or real GPU rendering measurement.
