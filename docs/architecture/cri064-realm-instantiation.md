# CRI064 — Instantiate the selected authored Realm

GameState previously selected a lightweight Realm shell and called its
on_load lifecycle. This did not read the saved file. Add a separate
RealmManager::instantiate_active_realm operation; the existing in-memory
load_active_realm and stem-based load_realm methods are unchanged.

The new operation resolves the selected shell's relative path against the
absolute descriptor parent, rejects rooted and lexically escaping paths,
deserializes via the existing Cereal JSON Realm::load_from_file factory
(which already invokes on_load), and replaces the selected shell only
after successful loading. Registered name and normalized relative path
take precedence over stale serialized metadata. The runtime Realm retains
the initialization context. No second on_load call or implicit save.

This is lexical validation, not a complete symlink/reparse-point or
asset-path security policy. The canonical Assets/Realms category is used
in fixtures, but legacy category migration is not implemented here.

Three Engine tests exercise the new operation with isolated temp files,
including persisted GUID/Transform values, runtime-vs-authored
independence, context/selection/path guards, missing and malformed files.
Two Game test cases exercise the actual launch path, including missing
and malformed Realm files and a valid nested file despite stale project
root metadata. No native plugin is supplied in these Game fixtures:
Project::initialize still does not propagate plugin failure. The success
diagnostic now specifically describes Realm instantiation rather than
whole-session readiness. Do not interpret this as completed game startup
or Python support.

The Cereal JSON realm reader is reused, not a YAML implementation.
Editor realm format compatibility, hierarchy/camera restoration, script
registration and lifecycle, global root restoration and explicit startup
result propagation remain open. No migration or writes to actual Sandbox
projects. No Engine/Editor tests weakened; no coverage filters changed.

## Native acceptance (pending)

First run Game and the focused new Engine suite, then full Engine
regression and DLL coverage once the focused checks pass.

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Game && salix configure && build_debug.bat Game_tests && salix test nobuild && salix coverage nobuild
```

```cmd
salix set-test Engine && salix configure && build_debug.bat SalixEngine_tests && build\Debug\SalixEngine_tests.exe --test-suite=CRI064
```

Expected Game cases: 12. Focused Engine cases: 3. Then use the normal
Engine test and coverage commands. Both executable denominators may
change; measure rather than predict. Native compilation is not verified
until ERIDU returns its results.

## Native acceptance (49ad8006)

ERIDU Game: 12/12 cases, 145/145 assertions, zero failures/skips;
Game.dll 65/69 lines (94.2029%), GameFactory.cpp 5/5, GameState.cpp 60/64.
Full Engine regression: 8,426/8,426 cases, 24,834/24,834 assertions,
zero failures/skips; CTest 2686.94 seconds.
Verified OpenCppCoverage 0.9.9.0 archive:
engine-baseline-Wed002-12-2026-09-13-46-80-30735-25365.zip.
SalixEngine.dll 7,647/7,647 lines, all 114 files fully covered,
RealmManager.cpp 90/90. Net +18 mapped and covered lines over CRI063.
Historical Editor baseline unchanged, not rerun.
