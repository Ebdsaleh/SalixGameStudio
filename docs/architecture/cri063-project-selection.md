# CRI063 — Explicit selected-project launch boundary

The Launcher Run Project callback now forwards an absolute descriptor
path through the existing Engine-owned ProjectManager selection metadata.
GameState requires that metadata, derives the global asset root from the
descriptor parent and passes the selected descriptor to its own session
manager. No implicit Sandbox fallback remains. Empty, relative or missing
selection-manager input is rejected. No public interfaces are changed.

Existing Game failure fixtures now explicitly select a differently named
project outside the legacy Sandbox layout. They retain the original
missing/malformed/Realm protection checks. Three existing Launcher tests
that accepted an empty dialog result now supply a valid absolute path;
the separate empty-selection test retains its metadata preservation
assertion and additionally rejects transition. Two Game tests cover
invalid selection and reading the explicit descriptor. The native tests
still isolate CWD because the existing plugin loader uses it.

This is not a complete launch result API. Global asset-root restoration,
persisted project root, script DLL path/lifetime, descriptor format and
actual Realm deserialization remain open. The Engine can still be in Game
mode after a failed on_enter. Standalone launch callers must eventually
supply selection metadata. No Sandbox assets or coverage filters changed.

## Native acceptance (pending)

First Game, then Engine regression and DLL coverage, using ERIDU's CMD
environment. Expected Game count: 10. Launcher tests are part of Engine
regression. Historical Engine tag remains unchanged. Compare mapped
denominators and investigate newly uncovered lines; do not weaken tests.

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Game && salix configure && build_debug.bat Game_tests && salix test nobuild && salix coverage nobuild
```

```cmd
salix set-test Engine && salix configure && build_debug.bat SalixEngine_tests && salix test nobuild && salix coverage nobuild
```

Editor regression is also required before a combined release milestone.
