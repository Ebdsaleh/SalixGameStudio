# CRI062 — Prevent implicit authored Realm writes during startup

## Scope

First narrow production improvement in the runtime campaign. A missing
starting Realm must cause startup to fail locally, not silently select,
populate and save a different authored Realm. GameState now validates the
selection result (and the manager pointer) and stops on load failure.
Both Realm failure paths shut down and release the session ProjectManager.

Explicit new-project default-content generation remains available in
Project::create_and_save_default_realm; the method is not removed.
This is a deliberate behavior correction, not a coverage-only refactor.

The new regression uses a valid Cereal JSON descriptor in an exclusively
owned temporary fixture, a missing starting Realm name, an existing
Default Realm sentinel, and no project plugin DLL. It checks the specific
selection failure, safe subsequent update/render/exit and preservation
of both files. The missing plugin diagnostic is expected for this
fixture; script initialization failure propagation is separate debt.
No authored repository project is used.

## Remaining limitations

The existing CWD-based Sandbox path and global asset root remain
unchanged in this small tranche. The Launcher selection metadata,
runtime launch contract, plugin failure propagation/ownership,
actual Realm deserialization, failure propagation to Engine state
transitions and exception cleanup still require review.
The existing tests are preserved. No Engine or Editor production files,
public interfaces, coverage filters, or build configuration changed.
The Game line denominator may change because production behavior changed;
report both counts and never present deleted mapped lines as new coverage.

## Acceptance

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Game && salix configure && build_debug.bat Game_tests && salix test nobuild && salix coverage nobuild
```

Expected eight tests, native results pending. Do not treat the existing
success diagnostic as proof that a saved Realm was deserialized.

## Native acceptance (b29c83ca)

ERIDU: Debug build, 8/8 CTest cases (0.14 s), 8/8 doctest cases,
76/76 assertions, no failures or skips. Game.dll 51/64 (79.6875%),
GameFactory.cpp 5/5 and GameState.cpp 46/59. Previous 45/60;
net +6 covered lines and +4 total mapped lines. Archive:
game-baseline-Tue001-12-2026-18-16-25-95-5817-20581.zip.
