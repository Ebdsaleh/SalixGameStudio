# CRI071b — Migrate EditorState spatial calls

Base 93c8a81b. Main remains fb4f6552. CRI071 native acceptance
recorded in cri071-spatial-renderer-contract.md.

EditorState entry retains its concrete OpenGL requirement for the
existing GUI/viewport infrastructure, but reuses the checked spatial
interface for camera installation. Frame rendering resolves IRenderer3D
once at the frame boundary and clears depth through it. A null or
nonspatial frame renderer now skips the entire Editor render phase,
rather than dispatching legacy unsupported depth operations. Entity
purge handling queries and clears a camera through the spatial
interface, not the common contract. No new persistent renderer pointer
or per-Entity capability lookup.

Existing EditorState tests for startup, camera selection/purge, balanced
render passes and GUI rendering remain unchanged. Added CRI071b
regression checks rejection of the nonspatial SDL-derived RenderProbe
and recovery with the legitimate spatial renderer. The RenderProbe in
HeadlessGuiFixtures.h supplies fake framebuffer, camera and spatial
operations despite inheriting SDLRenderer. This dependency must be
addressed before migrating panel callers or removing the old virtual
methods. Do not change it here: existing non-OpenGL startup rejection
and direct panel fixture behavior remain intentional.

No Engine, Game or shared virtual ABI change in this batch.
No IRenderer method removed yet; panel matrix submissions, camera
and render targets still use legacy IRenderer. No graphical output,
coverage or broader renderer functionality is claimed.

## Native verification (Developer CMD)

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Editor && salix configure && build_debug.bat SalixEditor_tests && build\Debug\SalixEditor_tests.exe --test-suite=CRI071b,EditorCRI007_EditorState,EditorCRI009_EditorState,EditorCRI026_EditorState
```

Focused Editor regression, including the new test and existing affected
suites. No full Engine/Game rerun needed for this Editor-only change.
No production tests executed here; native validation pending.

## Native acceptance

ERIDU at 50577a40 (HEAD test, origin/test), 2026-12-02:
CMake configure exit 0; SalixEditor_tests Debug build successful.
Focused CRI071b, EditorCRI007_EditorState, EditorCRI009_EditorState,
EditorCRI026_EditorState: 22/22 cases, 102/102 assertions, 1126
intentionally filtered out; doctest SUCCESS. Headless fixture camera
input-manager diagnostics did not fail tests. No coverage measurement.
