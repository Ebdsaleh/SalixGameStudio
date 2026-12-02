# CRI071 — Introduce the spatial renderer contract

Base 78cb20ed, main remains fb4f6552. First transitional ABI step;
native verification pending. The existing UX contract remains in
CRI068 and proposed presentation semantics in CRI070.

IRenderer3D publicly inherits IRenderer. OpenGLRenderer inherits
IRenderer3D and its existing IEventListener; SDLRenderer continues
to inherit only IRenderer. No diamond inheritance. Spatial contract
explicitly requires depth clearing, camera access and matrix sprite
drawing; inherited Transform sprite overload remains visible.
No new renderer instance, resource ownership or per-frame discovery.

Engine's existing OpenGL initialization branch now uses a spatial
interface pointer for initial camera setup, retaining the existing
concrete type selection. Editor's OpenGL requirement is unchanged.

This is deliberately a compatibility step, not the final stripped
IRenderer: old spatial virtual methods remain in IRenderer, including
legacy no-op behavior. Existing callers, tests and mocks are preserved.
New code must not infer spatial support from those legacy methods.
Further migration should resolve the spatial capability at setup,
migrate callers and test probes, then remove legacy methods from the
common interface. Debug geometry, native handles and render targets
need their own consumer/semantics decisions. No framebuffer or PPU
changes; no SDL sprite restoration, batching, Python or descriptor
migration here.

Tests: two CRI071 cases exercise actual concrete types, RTTI capability
discovery, unambiguous common base and camera pointer dispatch without
a GL context. Static assertions protect hierarchy and abstractness.
No old tests changed. These tests do not certify visible pixels.
Shared inheritance changes require rebuilding all DLL consumers.
Windows native compilation and test results are pending.

## Native commands (Developer CMD)

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Engine && salix configure && build_debug.bat SalixEngine_tests && build\Debug\SalixEngine_tests.exe --test-suite=CRI071
```

```cmd
salix set-test Game && salix configure && build_debug.bat Game_tests && salix test nobuild
```

```cmd
build_debug.bat SalixGameStudio
```

Expected CRI071 count 2; Game 14. Launcher build checks Editor and
Game consumer compilation; not a graphical smoke or Editor regression.
Run focused affected Editor tests if compilation succeeds and before
removing compatibility methods. No full baseline coverage rerun.
Main and tags unchanged.

## CRI071 native acceptance

ERIDU console at 93c8a81b (HEAD test, origin/test), 2026-12-02:
Engine configure exit 0, Debug SalixEngine_tests build successful.
Focused CRI071 doctest: 2/2 cases, 8/8 assertions, 8429 intentionally
filtered out, SUCCESS. Previous Game regression 14/14 and launcher
build including Editor were reported successful. No new coverage
measurement or actual graphics validation. MSB8028 shared intermediate
directory warning noted; investigate separately, no clean performed.
