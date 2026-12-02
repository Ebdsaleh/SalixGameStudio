# CRI071e — Remove legacy camera, depth and matrix submission from IRenderer

Base 0b8284a1; main preserved at fb4f6552. CRI071d accepted natively.
Four operations now belong solely to IRenderer3D:
clear_depth_buffer, set_active_camera, get_active_camera, and
draw_sprite(ITexture*, const glm::mat4&, const Color&).
The Transform sprite overload remains in IRenderer. SDL's camera/depth
no-ops and inherited matrix no-op are removed; OpenGL implementations
and runtime Sprite2D code remain unchanged. Render targets, native
handles, debug drawing, viewport and PPU remain transitional.

Search: default-branch code searches for the four operation names plus
active_camera and clear_depth_calls, checked affected files at the
pinned test revision and compared test with main to identify new or
changed consumers. Search is index-based, not a compiler or guaranteed
complete textual scan; native build is the remaining verification.

Shared test mock common implementation is factored into a template
with distinct common and spatial concrete probes. The ordinary mock
does not advertise IRenderer3D. Game and AssetManager retain their
ordinary 2D probe. Spatial mock records camera, depth and matrix draws.
Five obsolete SDL no-op test cases are deliberately replaced in place:
two depth/camera cases and three matrix cases now check absent spatial
capability or actual spatial mock submission. Existing supported
camera/depth assertions move to the spatial mock; Engine test resolves
spatial interface; viewport rejection tests check capability absence
instead of an impossible legacy camera call. No test count reduction.
Five additional static assertions check API availability in common,
spatial and SDL classes. Tests are not a visible-pixel verification.

Shared virtual ABI change: rebuild all consumers together. Native
validation pending, no coverage run required. Use Developer CMD:

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Engine && salix configure && build_debug.bat SalixEngine_tests && build\Debug\SalixEngine_tests.exe --test-suite=CRI071,CRI068,*IRendererBatch*,*OpenGLRendererBatch*
```

```cmd
salix set-test Editor && salix configure && build_debug.bat SalixEditor_tests && build\Debug\SalixEditor_tests.exe --test-suite=CRI071b,CRI071c,CRI071d,EditorCRI*_RealmDesignerPanel,EditorCRI*_RealmDesignerToolbar,EditorCRI*_RealmPortalPanel,EditorCRI*_EditorState
```

```cmd
salix set-test Game && salix configure && build_debug.bat Game_tests && salix test nobuild && build_debug.bat SalixGameStudio
```

Engine suite includes renderer contract and native GL guards; the
Engine camera test is in the Batch7778 suite (run specific case
separately). Expected Editor 259 and Game 14. No release tags changed.
Next extract remaining genuinely spatial debug operations after
consumer review; fix sprite behavior and screen/world semantics
before claiming a functional common contract.

## Native acceptance

Previous Engine validation at 9b4f00f3: 180/180 cases, 482/482
assertions, 8251 intentionally filtered out. Subsequent ERIDU console
and Game/configure logs: Editor Debug build successful, focused
Editor suites 259/259 cases, 1441/1441 assertions, 892 filtered out;
Game Debug build successful, CTest 14/14, 0 failures, 0.39 s, exit 0;
launcher Debug build successful, all three DLL targets present.
The latter console does not print HEAD; linked to CRI071e by the
preceding workflow, not a new revision stamp. No new coverage claim.
