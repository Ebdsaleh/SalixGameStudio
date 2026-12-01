# CRI065 — Transactional GameState startup and project-root lifetime

GameState now constructs a pending project-root lease and pending
ProjectManager locally, publishing them only after Realm instantiation.
Failure returns or exception unwinding destroy the pending project before
restoring the previous global asset root. Normal exit explicitly shuts
down the manager; the local destruction order also restores the root if
shutdown throws. Destruction without exit still releases owned objects
and the root. A new enter releases the prior session before validating
the new launch request; an invalid reentry leaves the state inactive.

The global root lease is a compatibility mechanism for one active
session at a time, not a solution for concurrent sessions or unrelated
writers to the global. No Engine API or production source changed.
Engine-owned AssetManager caches are not rolled back or destroyed.
The current ProjectManager destructor destroys its owned project/Realm
objects; full script shutdown, module unloading, callback teardown and
startup-result propagation remain separate work. The existing ignored
native plugin failure means Realm instantiation still does not certify
complete session readiness. No changes to scripting or Python support.

Two new Game tests use the existing renderer mock and serialized
Sprite2D entities. The second texture request throws a standard or
non-standard exception after the first texture loads; tests check both
diagnostics, no committed renderable session, restored root and unchanged
authored files. Successful instantiation renders both mock sprites and
checks explicit exit, invalid reentry and destruction. The previous
malformed-descriptor test now asserts root restoration, retaining proof
of selected descriptor loading through its diagnostic.

Native validation pending. Expected 14 Game cases, including subcases.
No existing tests deleted, no coverage filters changed. Denominator
may change; report exact counts and do not treat removed lines as gains.

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Game && salix configure && build_debug.bat Game_tests && salix test nobuild && salix coverage nobuild
```

## Native acceptance (0d20e922)

ERIDU: fast-forward, configuration and Windows x64 Debug build successful.
CTest 14/14 cases, 0.34 seconds. Direct doctest coverage execution:
14/14 cases and 247/247 assertions, zero failures or skipped cases.
OpenCppCoverage 0.9.9.0, scoped to Game.dll:
game-baseline-Wed002-12-2026-09-35-38-87-12989-12800.zip.

| Source | Covered | Total |
| --- | ---: | ---: |
| GameFactory.cpp | 5 | 5 |
| GameState.cpp | 75 | 75 |
| GameState.h | 2 | 2 |
| Game.dll | 82 | 82 |

100% mapped native line coverage, independently checked against HTML
coverage markings. Compared with CRI064 (65/69), net +17 covered lines,
+13 mapped lines, +2 cases and +102 assertions. No branch coverage,
performance or complete runtime-readiness claim.

## Three-DLL coverage milestone

| Module | Accepted measured revision | Covered / total | Tests | Assertions |
| --- | --- | ---: | ---: | ---: |
| SalixEngine.dll | 49ad8006 (CRI064) | 7647/7647 | 8426 | 24834 |
| SalixEditor.dll | e11fe924 (CRI057) | 4266/4266 | 1147 | 6062 |
| Game.dll | 0d20e922 (CRI065) | 82/82 | 14 | 247 |
| Historical aggregate | Separately measured | 11995/11995 | 9587 | 31143 |

These are separate accepted module baselines, not a simultaneous run
at one revision. Existing release tag v0.1.0-rc.1 is unchanged.
No new tag or merge is authorized or performed by this record.

## Next review phase

The initial coverage campaign is complete for all three modules.
Continue REVIEW and IMPROVE rather than pursuing an already achieved
percentage. Prioritize explicit runtime readiness/failure propagation,
native plugin ownership and shutdown, project-relative plugin resolution,
Editor-authored Realm format compatibility, and actual standalone
application smoke testing. Python remains the intended first-class
beginner-facing scripting language; integration is not yet validated.

Use focused regression tests for changes to supporting Engine/Editor
code rather than repeatedly rerunning the completed baseline campaigns.
Run full affected-module regression at substantial architectural gates
and full three-module native regression/coverage at a future release
candidate, after the release scope is agreed. Keep authored projects
safe and use isolated fixtures. Preserve original baseline archives.

This acceptance record changes documentation only. No rebuild or
coverage rerun is required for the record itself.
