# CRI068 — Rendering UX contract and runtime visibility

Baseline: fb4f6552, merged to main; all refactoring on test.
This begins the renderer review/refactor, not another full coverage campaign.
CRI067 runtime readiness review remains open; deterministic InitContext
initialization and plugin lifecycle work are deferred, not abandoned.

## Developer-facing contract

Salix is UX-facing-first. Ordinary gameplay scripts express intention,
not graphics API mechanics. Python is the intended default scripting
language; native C++ is an advanced option. The Engine owns timing,
updates, rendering and presentation. Ordinary gameplay does not require
a render callback, a renderer argument, or a manual Entity render call.
Entity->render() in discussion was a conceptual example of simplicity,
not a proposed Python or public API signature. Preserve internal explicit
dependencies where useful. Optional custom drawing may later expose an
accessible drawing context, without forcing it into ordinary scripts.

Do not silently give displacement APIs time-dependent semantics.
Provide time-aware movement conveniences and explicit timing access.
A 30–60 minute first playable level tutorial is a future UX goal,
not a measured current result.

## Visibility

Runtime rendering eligibility requires a live, unpurged Entity,
Entity visibility AND individual Renderable Element visibility.
Hiding the Entity must not change its Elements' flags. Hiding an
Entity or Element does not stop its gameplay update. Purge remains
separate. Camera culling is distinct from authored visibility.
Parent-child visibility inheritance, active/inactive lifecycle,
and persistent visibility formats require separate review.

Source review: Realm::render already checks Entity visibility/purge,
but Entity::render previously only checked purge. RealmDesignerPanel
and RealmPortalPanel already check Entity and Sprite2D visibility,
collect RenderJobs and submit matrix-based draws. Their code is not
changed here. The runtime correction enforces both visibility checks
at Entity::render, also covering direct internal calls. Three focused
tests verify render counters, updates, toggling and purge; no renderer
or GPU required. No change to serialization, public signatures,
Element flags, Engine loop or Editor source.

## Renderer refactor direction

Preferred starting hierarchy: IRenderer (common lifecycle and functional
2D contract), IRenderer3D : IRenderer (spatial extension), SDLRenderer :
IRenderer, OpenGLRenderer : IRenderer3D plus its existing event listener.
This is a design direction, not a finalized ABI. Render targets and
debug drawing are not intrinsically 3D. Avoid introducing optional
interfaces until consumer inventory justifies them. Distinguish SDL2
platform services from SDL_Renderer. Avoid backend-specific GL/ImGui
types in the eventual common interface. Resolve capabilities outside
per-Entity hot paths.

Next: inventory every IRenderer operation and production/test consumer,
including native handles, GUI, camera, viewport, PPU, depth, sprite
overloads, debug drawing, render targets, frame lifecycle. Specify
screen-space vs world-space sprite semantics (units, origin, pivot,
scale, rotation, tint, flip, camera and ordering) before changing
interfaces. Preserve existing hybrid 2D/3D projection functionality.
Review existing Editor RenderJob queues as evidence for reusable
submission infrastructure; a sorted queue is not necessarily GPU
batching. Do not add a second game loop.

SDLRenderer::draw_sprite currently does nothing. Restore actual 2D
sprite rendering as a dedicated behavior change with real pixel/output
verification. The Ghost Test should exercise the same supported 2D
content on SDL and OpenGL, then native scripting and eventual Python.
No claim that SDL rendering or full runtime startup works today.

## Acceptance

Focused Engine regression only at this step, plus existing Game tests.
No full Engine/Editor baseline rerun. Native build/tests pending.
Shared virtual interface changes in later batches require rebuilding
all DLL consumers together. Keep main and existing tags unchanged.

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Engine && salix configure && build_debug.bat SalixEngine_tests && build\Debug\SalixEngine_tests.exe --test-suite=CRI068
```

```cmd
salix set-test Game && salix configure && build_debug.bat Game_tests && salix test nobuild
```

Expected focused Engine count: 3; existing Game count: 14.
No coverage exclusions, existing test changes or authored asset writes.

## Native acceptance

CRI068 focused Engine suite previously reported 3/3 cases and 43
assertions passing. Subsequent ERIDU logs dated 2026-12-02 confirm
Game scope CMake configure exit 0, successful Game_tests Debug build
(including SalixEngine.dll and Game.dll targets), and CTest 14/14,
zero failures, 0.35 seconds, exit 0. The Game CTest log does not report
assertion counts or coverage; no fresh assertion total or coverage
measurement is claimed. Its command did not print HEAD; acceptance
is linked to CRI068 by the preceding workflow, not a fresh revision
stamp in the Game log. No full module baseline rerun.
