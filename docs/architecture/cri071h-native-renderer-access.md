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
