# CRI060 — Runtime startup, initial behavioral gate

Status: test-first tranche, Windows Debug acceptance pending.

The current Game DLL exports create_game_state(AppStateType), returning an
IAppState owned by the caller. GameState owns a ProjectManager, but the Engine
also owns a ProjectManager and supplies it via InitContext. Run Project
currently does not forward the selected path, and GameState uses a fixed
Sandbox location. These are source-review findings, not newly reproduced
runtime failures.

This tranche adds Game_tests, using the actual exported factory and virtual
lifecycle interface. It exercises factory ownership/rejection, inactive
update/render/exit, and missing Engine/AssetManager startup guards. It does
not enter the valid-context startup path, create a project, open SDL, or
measure coverage. The existing guard diagnostics are characterization
assertions, not a final public error API.

Native validation from repository root in VS2022 x64 Developer CMD:

```cmd
git pull --ff-only && git log -1 --oneline && build_debug.bat Game_tests && ctest --test-dir build -C Debug -R "^Game_tests$" --output-on-failure && build\Debug\Game_tests.exe
```

Next design gate after acceptance: decide explicit selected-project launch
request, distinguish Engine-owned services from session-owned state, and
define a startup success/failure contract that prevents partial simulation.
Use isolated temporary fixtures for valid-context and failure paths. Do not
exercise the existing create-and-save fallback against authored projects.
Keep existing Engine/Editor coverage registration unchanged; add dedicated
Game DLL coverage in a later tranche. No production source or public
interfaces changed here.

## Native acceptance and development workflow

ERIDU accepted the initial gate at 7a40fe56: Debug build successful,
CTest 1/1 executable passed, direct doctest 5/5 cases and 34/34
assertions, zero failures/skips. No coverage percentage was measured.

CRI060 follow-up switches the Game suite to the existing doctest discovery
convention and recursive test-source discovery. This is required by the
external `salix.bat` scope selector, which consumes registered
`Game_tests_include-*.cmake` and corresponding discovered test files.
No production hooks or Engine/Editor test registration changes are needed.
The original single-executable CTest name is superseded by individual cases.

With the existing ERIDU development environment prepared:

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Game && salix configure && build_debug.bat Game_tests && salix test nobuild && salix coverage nobuild
```

Use the existing external script's Desktop logs and timestamp-preserving,
Game.dll / src/Game scoped OpenCppCoverage report. The five-case discovery
and coverage run at the follow-up revision still require native acceptance.
Coverage here is an observational baseline, not a target or proof of
runtime readiness. The external development scripts remain unchanged.

The supplied FileManager cross-drive patch was checked against 7a40fe56:
both the empty-relative-path fallback and strengthened Windows regression
assertion are already present. Do not apply that patch again. Importing
external absolute paths and enforcing relative internal project references
are separate responsibilities for later runtime path-policy review.

## First measured Game.dll baseline (ea5c31e5)

ERIDU native acceptance: 5/5 discovered CTest cases (0.09 s), 5/5
doctest cases, 34/34 assertions, no failures/skips. OpenCppCoverage
0.9.9.0 HTML archive contains only Game.dll and two compiled sources.
Counted covered/uncovered line spans, rather than relying on rounded
report percentages:

| Source | Covered | Total | Uncovered |
| --- | ---: | ---: | ---: |
| GameFactory.cpp | 5 | 5 | 0 |
| GameState.cpp | 18 | 55 | 37 |
| Game.dll | 23 | 60 | 37 |

Initial exact coverage 38.3333%; report displays 38%. No branch
coverage or current combined Engine/Editor rerun is claimed. Keep
this archive as the initial observational baseline.
