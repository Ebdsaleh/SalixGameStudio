# CRI071d — Spatial viewport consumers

Base b0be6b92. Main remains fb4f6552. CRI071c native acceptance recorded.
RealmDesignerPanel and RealmPortalPanel resolve IRenderer3D once per
render pass. Nonspatial renderers are rejected before beginning a pass,
setting a camera or issuing draw commands. Existing visibility and
camera selection rules, sorting, matrices, render target lifecycle and
GUI texture presentation remain unchanged. Designer private draw helpers
and Portal draw_realm receive the same resolved spatial pointer; no
per-sprite RTTI or extra renderer ownership. Debug drawing still uses
inherited legacy operations; concrete diagnostic cube route preserved.

Two CRI071d tests exercise a nonspatial shared MockIRenderer and subsequent
successful rendering with the existing spatial probe. Existing tests
are unchanged. No Engine/Game source or virtual ABI change. No actual
SDL sprite restoration, GPU validation or new coverage claim. Native
validation pending. Next scan all consumers and migrate common-interface
contract tests before removing legacy camera/depth/matrix methods.

## Native validation (Developer CMD)

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Editor && salix configure && build_debug.bat SalixEditor_tests && build\Debug\SalixEditor_tests.exe --test-suite=CRI071b,CRI071c,CRI071d,EditorCRI*_RealmDesignerPanel,EditorCRI*_RealmDesignerToolbar,EditorCRI*_RealmPortalPanel,EditorCRI*_EditorState
```

Expected 259 cases if prior focused selection unchanged. No full
Engine/Game regression or coverage rerun needed.

## Native acceptance

ERIDU at 0b8284a1 (HEAD test, origin/test), 2026-12-02:
fast-forward, CMake configure exit 0, SalixEditor_tests Debug build
successful. Focused viewport and EditorState suite selection including
CRI071b/c/d: 259/259 cases, 1441/1441 assertions, 892 filtered out,
doctest SUCCESS. No new line coverage or GPU output claim.
