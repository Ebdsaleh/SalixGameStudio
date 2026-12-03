# CRI071h — Native graphics access boundary

Base 86d18e21; main remains fb4f6552. CRI071g accepted natively.
Continue owner-approved renderer workstream; SGS-ARCH-003 in remediation.
Remove four native access operations from IRenderer:
get_sdl_window, get_sdl_gl_context, get_native_handle, as_opengl_renderer.
Keep concrete legacy native getters where still useful, but remove
SDLRenderer's null GL-context stub. ISDLRendererAccess is an independent
typed SDL renderer capability for SDL GUI/font integration and genuine
headless SDL backend fixtures. It carries a borrowed SDL_Renderer*.
OpenGL GUI/font integration uses checked OpenGLRenderer and its
SDL_GLContext accessor; no shared void* reinterpretation between
backend types. OpenGL GUI rejects absent native context/window before
ImGui setup. Font manager retains its existing null GL context
continuation behavior for headless tests, but corrects the stored
SDL_GLContext type (not pointer-to-handle). IWindow native access is
unchanged. This does not claim to validate arbitrary foreign windows,
fix GUI backend init rollback, or solve all GUI ownership.

RealmDesigner uses checked concrete OpenGL access for the existing
diagnostic cube; preserves the concrete virtual diagnostic route for
the existing StartupRenderer/DiagnosticRouteRenderer test behavior.
This is transitional, not a new general geometry API. Common
IRenderer still retains transitive header includes for compatibility;
ITexture retains GUI representation. Neither is a completely
backend-independent header/resource contract yet.

Migrate native tests to concrete or typed access, preserve ordinary
common mock independence. New MockSDLRenderer implements the typed
access for GUI tests, not for ordinary gameplay. Three CRI071h cases
verify capability identity and rejection of mismatched/uninitialized
backends before context creation. No backend rendering algorithm
or project formats modified. Indexed consumer search plus pinned
source review; Windows compilation is the final check. No new
coverage or pixel claim.

Native verification (Developer CMD):
```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Engine && salix configure && build_debug.bat SalixEngine_tests && build\Debug\SalixEngine_tests.exe --test-suite=CRI071,CRI071g,CRI071h,CRI068,*IRendererBatch*,*OpenGLRendererBatch*,*EngineBatch7778,*EngineBatch7578,*EngineGuiBatch*,*IWindowBatch7678,*SDLImGuiBatch*,*OpenGLImGuiBatch*,*ImGuiFontManagerBatch*
```
```cmd
build\Debug\SalixEngine_tests.exe "--test-case=batch8378 native SDL renderer*"
```
```cmd
salix set-test Editor && salix configure && build_debug.bat SalixEditor_tests && build\Debug\SalixEditor_tests.exe --test-suite=CRI071b,CRI071c,CRI071d,CRI071g,EditorCRI*_RealmDesignerPanel,EditorCRI*_RealmDesignerToolbar,EditorCRI*_RealmPortalPanel,EditorCRI*_EditorState
```
```cmd
salix set-test Game && salix configure && build_debug.bat Game_tests && salix test nobuild && build_debug.bat SalixGameStudio
```
Editor expected 261, Game 14; Engine expanded selection because GUI
and native access consumers changed. No full baseline rerun. Native
pending. Next restore actual SDL sprite behavior and shared semantics;
remaining GUI texture/resource representation and render-target lifetime
work tracked; do not close audit finding until verified independently.

## CRI071h repair checkpoint (3 December 2026)

ERIDU fast-forwarded to f64abbbc; configuration and SalixEngine.dll
link succeeded, but SalixEngine_tests failed to compile:
ImGuiInputEvent.test.cpp:284 C2039, native_handle is not a member of
MockIRenderer. The Batch7678ImGuiEventBackend fixture was missed during
native access migration. Use the already-existing MockSDLRenderer
and its typed native_renderer field, preserving the real SDL software
renderer, event polling, test assertions and resource lifetime.

The screenshot shows a Windows entry-point error for the old virtual
SDLRenderer::get_sdl_window symbol. The failed build left an older
test executable alongside a newly linked Engine DLL; an ABI mismatch
is the likely explanation, not a proven separate runtime defect.
Do not execute the old binary. Rebuild successfully before running
the selected suites; if a symbol failure persists after rebuild,
investigate intermediate/build output consistency (MSB8028).

Owner reaffirmed IRenderer (common 2D) and IRenderer3D (generic spatial
extension) as the intended renderer hierarchy. ISDLRendererAccess was
introduced without explicit design approval; it remains provisional.
It is an SDL integration-only borrowed-handle interface, not another
renderer tier. Its benefit is typed access for SDL GUI/font code and
software-renderer fixtures without unsafe common void* casts or test
hooks in production SDLRenderer. A direct concrete SDLRenderer route
with native fixtures is an alternative. Retain current implementation
only for this build repair; no further interface expansion or decision
to make the interface permanent is implied. Discuss with owner before
further architecture changes.

This repair changes only the missed fixture and this record. No new
production change, test assertions removed, new audit finding closed,
main change, or coverage run. Native acceptance remains pending.
Include *ImGuiInputEventBatch* in the focused Engine selection; only
run the additional SDL native handle tests after a successful build.

## Native acceptance of CRI071h / CRI071h1

ERIDU subsequent expanded Engine run: 658/658 cases, 1918/1918
assertions, 7778 intentionally filtered, no crash. Rebuilding the
application before running cross-DLL tests supported the stale ABI
hypothesis; no debugger confirmation of the earlier crash cause.
Latest console: 4/4 additional native SDL cases, 18/18 assertions;
261/261 Editor cases, 1451/1451 assertions, 892 filtered; Game CTest
14/14, 0.34 seconds, no failures; Editor, Game and launcher builds
successful. Combined 937 passing cases across the four selected runs.
These logs do not print HEAD; linked to the a65295a1 checkpoint by
the prior workflow. No fresh line coverage or graphical verification.

For future shared virtual ABI changes, rebuild the launcher and all
DLL consumers before running Engine integration tests that dynamically
load Game/Editor. MSB8028 and missing build dependencies are separately
tracked. ISDLRendererAccess remains provisional; no new interface
approval inferred from test acceptance.
