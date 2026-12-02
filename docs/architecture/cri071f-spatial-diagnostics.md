# CRI071f — Extract spatial diagnostic geometry

Base 9b4f00f3; main preserved at fb4f6552. CRI071e acceptance recorded.
Move five operations from IRenderer to IRenderer3D: draw_wire_box,
draw_line (vec3 endpoints), draw_sphere, get_line_width, set_line_width.
All are now explicit pure virtual requirements of the spatial interface.
They describe existing world-space geometry, not future screen-space
2D drawing. A separate debug capability can be considered if actual
future consumers require it. Remove SDL's wire-box and line stubs
and its inherited sphere/style no-ops. OpenGL implementation unchanged.
Render targets, native handles, viewport and PPU remain transitional.

Primary consumer RealmDesigner already uses IRenderer3D. Indexed
default-branch searches for operation/counter names, plus inspection
of changed consumers at the pinned test revision, found the remaining
dependencies in tests. Native compilation is the final check, not
a claim that indexed search is exhaustive.

Shared MockSpatialRenderer owns the spatial draw counters and captures
wire-box matrix, line endpoints, sphere center/radius/segments, style
and color. Common MockIRenderer no longer simulates these operations.
Headless Editor RenderProbe implements the remaining pure virtual
methods explicitly. Seven legacy SDL tests (one combined line/box
case and six default style/sphere cases) are replaced in place with
capability or spatial submission assertions. Existing supported style
tests use MockSpatialRenderer; the Designer nonspatial rejection
test now checks no begin-frame dispatch instead of a removed line
counter. Six additional static assertions enforce the split.
No runtime test count reduction intended. Old no-op expectations
are intentionally retired, not silently preserved. No actual graphics
output or new coverage measurement.

Shared virtual ABI change: rebuild all DLL consumers. Native pending.

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Engine && salix configure && build_debug.bat SalixEngine_tests && build\Debug\SalixEngine_tests.exe --test-suite=CRI071,CRI068,*IRendererBatch*,*OpenGLRendererBatch*,*EngineBatch7778
```

```cmd
salix set-test Editor && salix configure && build_debug.bat SalixEditor_tests && build\Debug\SalixEditor_tests.exe --test-suite=CRI071b,CRI071c,CRI071d,EditorCRI*_RealmDesignerPanel,EditorCRI*_RealmDesignerToolbar,EditorCRI*_RealmPortalPanel,EditorCRI*_EditorState
```

```cmd
salix set-test Game && salix configure && build_debug.bat Game_tests && salix test nobuild && build_debug.bat SalixGameStudio
```

Expected counts unchanged: Engine 180, Editor 259, Game 14.
No coverage baseline reruns, tags or main changes. Next review
render-target and native GUI handle boundaries; avoid imposing
OpenGL-specific operations on all renderers. SDL sprite restoration
remains outstanding.

## Native acceptance

ERIDU console at f3a8257e (HEAD test, origin/test): Engine focused
180/180 cases, 485/485 assertions, 8251 filtered; Editor focused
259/259 cases, 1441/1441 assertions, 892 filtered; Game CTest
14/14, zero failures, 0.35 seconds, exit 0. Launcher build reported
successful. No new coverage or rendered pixel measurement.
