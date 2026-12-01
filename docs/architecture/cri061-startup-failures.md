# CRI061 — Isolated startup failure characterization

This is a test-only preparation for the runtime launch contract, following
the accepted 23/60 Game.dll line baseline at ea5c31e5.

## Native tests

Two new cases enter the real GameState with an EngineInterface stub and
a real empty AssetManager. Missing and malformed descriptor paths are
exercised before successful project deserialization, plugin loading,
realm creation or graphics initialization. Each case owns a unique
temporary directory. The existing CWD-derived Sandbox path is redirected
inside that directory; RAII restores CWD and the Engine's global project
root. These are temporary characterization fixtures, not a recommendation
to use CWD as the launch contract. A failed restoration leaves the fixture
rather than deleting a directory the process is still using.

The tests check failure diagnostics, safe subsequent update/render/exit
and no created or overwritten project data in the fixture. Existing
tests and production source are unchanged. Exact coverage gain is not
predicted; the manager may exist after a failed startup but contains no
active project in these fresh-state cases. This is not proof that a
previously active game can safely restart or that all failures are safe.

## Next design gate

Keep the selected descriptor explicit and absolute at the session boundary;
derive the authoring root from the selected descriptor's parent. Paths in
the project are relative to that root. Reuse the existing Launcher
selection mechanism where suitable rather than creating parallel global
state. Choose an explicit success/failure contract and session ownership
before editing shared Engine public interfaces. Eliminate implicit authored
realm writes on startup failure. No automatic legacy migration until the
format contract is agreed and tested. Python is the intended first-class
gameplay language but its integration is not part of this test batch.

The existing global project-root dependency in AssetManager must be
considered in session ownership and future Editor Play/Stop isolation.

## Acceptance

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Game && salix configure && build_debug.bat Game_tests && salix test nobuild && salix coverage nobuild
```

Expected seven cases; compare the generated DLL-scoped report with the
initial 23/60 baseline. Native compilation and execution are pending.
No production changes, new tags or merges in this batch.

## Native acceptance (d69fd59d)

ERIDU: Debug build successful, 7/7 CTest cases (0.12 s),
7/7 doctest cases, 57/57 assertions, zero failures/skips.
OpenCppCoverage 0.9.9.0 scoped to Game.dll: GameFactory.cpp 5/5,
GameState.cpp 40/55, total 45/60 (75%). Gain: 22 covered lines,
unchanged denominator. Archive:
game-baseline-Tue001-12-2026-18-07-13-79-14826-29560.zip.
