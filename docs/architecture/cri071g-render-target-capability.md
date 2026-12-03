# CRI071g — Optional offscreen rendering capability

Base f3a8257e; main preserved at fb4f6552. CRI071f native acceptance
recorded. The owner authorized continuation of the rendering
workstream before unrelated audit remediations. This change directly
addresses the optional offscreen portion of the existing renderer
contract gap. It does not complete sprite parity.

IRenderTargetProvider is an independent optional interface, not a
subclass of IRenderer or IRenderer3D. OpenGLRenderer implements it
alongside its existing interfaces. SDLRenderer no longer implements
nine unsupported framebuffer/pass methods. Existing viewport,
PPU, native handle and concrete GL escape hatch remain common for now.
The new provider retains existing numeric IDs, GUI texture IDs and
binding semantics (uint64_t/int are the existing alias types).
This is capability separation, not a final backend-neutral resource
representation. No changes to OpenGL framebuffer allocation/binding
algorithms or lifetime/ownership policy; the Editor still requires GL.

Both viewport panels resolve target support before allocation,
GUI update and pass execution. Drawing also requires the spatial
interface. Keep the existing separate context roles, viewport size,
camera, sort order and draw logic. No per-Entity capability discovery.
Panel target provenance and teardown remain to be reviewed separately;
do not imply arbitrary renderer replacement while a target is live.

Ordinary MockIRenderer and MockSpatialRenderer do not expose offscreen
operations. MockTargetRenderer supports offscreen without spatial
geometry. Headless Editor RenderProbe implements both. Existing
nonspatial pass rejection tests now use target-only probes; new tests
verify spatial-only rejection and restoration of supported passes.
Eight old SDL framebuffer no-op expectations are replaced in place
by capability, target-dispatch or common texture assertions; existing
supported target tests migrate to the appropriate interface. Two
new Engine capability cases and two Editor cases, six static asserts.
Native build is final verification; indexed search and pinned consumer
review do not establish exhaustive compilation. No rendered output
or new coverage claim.

## Native validation (Developer CMD)

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Engine && salix configure && build_debug.bat SalixEngine_tests && build\Debug\SalixEngine_tests.exe --test-suite=CRI071,CRI071g,CRI068,*IRendererBatch*,*OpenGLRendererBatch*,*EngineBatch7778
```

```cmd
salix set-test Editor && salix configure && build_debug.bat SalixEditor_tests && build\Debug\SalixEditor_tests.exe --test-suite=CRI071b,CRI071c,CRI071d,CRI071g,EditorCRI*_RealmDesignerPanel,EditorCRI*_RealmDesignerToolbar,EditorCRI*_RealmPortalPanel,EditorCRI*_EditorState
```

```cmd
salix set-test Game && salix configure && build_debug.bat Game_tests && salix test nobuild && build_debug.bat SalixGameStudio
```

Expected 182 Engine, 261 Editor, 14 Game; native validation pending.
No full coverage baseline rerun or main/tag changes. Next: native
handle boundary and functional common 2D sprite behavior. Runtime
readiness, script trust and ownership remain separate approved-future
work, not part of this batch.

## Native acceptance

ERIDU at 86d18e21 (HEAD test, origin/test), 3 December 2026:
fast-forward and all four Debug builds successful. Focused Engine
182/182 cases, 489/489 assertions, 8251 filtered; focused Editor
261/261 cases, 1451/1451 assertions, 892 filtered; Game CTest 14/14,
zero failures, 0.34 s, exit 0. Game configure exit 0. MSB8028 persists.
No new coverage or rendered-pixel measurement. SGS-ARCH-003 remains
in remediation; no other audit finding implemented.
