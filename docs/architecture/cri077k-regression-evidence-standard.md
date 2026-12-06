# CRI077k — Permanent full-regression evidence standard

At base 8bee2aef, owner-native Debug h1 full green baseline: Engine
8612/29515, Editor 1247/9374, Game 24/737 = 9883/39626. Focused Editor
158/1206. All four builds succeeded; a later unredirected Engine
execution reported one failed case/assertion without individual
diagnostics in the supplied capture. Two redirected full executions
passed. This does not close the intermittent failure investigation.
No evidence yet identifies ChronoTimer, SDLTimer or another cause.

## Standard invocation (VS2022 Developer CMD)

    run_regression.bat

Debug by default; optional Release or Debug and absolute log directory.
No implicit build, clean, retry, test filters, coverage or PowerShell.
Use after the existing build workflow, preserving the repository-root
working directory and Engine -> Editor -> Game order. Existing direct
executables and CTest discovery remain available for targeted runs.
The repository does not contain the external salix.bat dispatcher.
If its full-regression command is used, delegate that existing branch
to run_regression.bat and propagate its exit code; do not change the
command name, focused-test dispatch or coverage runner. Local external
dispatcher integration cannot be verified here.

Every invocation reserves a new UTC timestamp plus random suffix under
%USERPROFILE%\Desktop\SalixRegressionLogs (or the user profile if
Desktop is absent). An absolute alternative log directory is supported.
The lock protects cooperative directory reservation, not concurrent
test execution. Do not run regressions concurrently in one checkout:
tests may use shared assets and configuration. No automatic deletion
or replacement of previous records.

The timestamped combined text log contains checkout commit, tracked
working-tree status, selected configuration, command/order, timestamps,
executable SHA256 when readable, raw stdout/stderr, doctest console
reporter (case, location, assertion expressions/values and summary),
each process result and aggregate verdict. Dedicated per-suite raw and
reporter files also remain in the run directory. The separate reporter
stream avoids depending on stdout redirection inside test fixtures.
No promise of complete diagnostics if a process crashes before buffers
flush. Console shows only run location and concise suite summaries.
A failed suite or launch does not prevent later suites from being
attempted. A nonzero process result, absent/unsuccessful doctest
summary, failed assertions, skipped cases or missing Git provenance
makes the overall execution fail. A successful Game run cannot mask
an earlier failure. An infrastructure failure that prevents logging
itself is fatal, rather than running without evidence.

The logged Git revision identifies the checkout, not necessarily the
revision compiled into the binaries. Keep the build transcript from
the same checkout alongside the log; hashes identify tested executable
bytes, not every transitive DLL. Logs may include local paths and
fixture diagnostics; share only as appropriate.

## Intermittent failures (mandatory CRI procedure)

1. Preserve the original failed run directory and combined log;
   never replace it with a subsequent successful run.
2. Record an open incident with revision/configuration, executable
   identities, suite/case, failed assertion/observed values, source
   location and environmental context. If no case is emitted, keep
   the incident open and record missing evidence rather than guess.
3. Isolate the precise case with the existing doctest filters.
   Reproduce both alone and in the original suite/order as appropriate;
   preserve each distinct attempt. Investigate timing, shared state,
   initialization, scheduling, fixture cleanup and dependencies based
   on evidence. Do not automatically retry failures or widen tolerances
   merely to obtain a pass.
4. Correct the demonstrated root cause, add or strengthen targeted
   regression evidence, run focused tests, then all three full suites
   using the logged runner. A green rerun alone does not resolve an
   earlier incident. Close only with explicit evidence of the fix and
   verification; otherwise keep the incident open.
5. Record this evidence in the private handoff, including unresolved
   failures and scope limitations. Do not equate test passes with
   fresh line coverage or independent audit closure.

## Validation scope

The CMake driver was smoke-tested with disposable stand-in executables
on Linux/CMake 3.31: an Engine failure with reporter assertion text
still ran Editor and Game and returned nonzero; a second same-second
green execution retained the original failed log byte-for-byte; an
absent Engine executable still attempted both later suites and failed.
Real Windows CMD wrapper, native doctest reporter behaviour and full
native runner acceptance are pending. No changes to production code,
test counts, test assertions or timer tolerances. Existing h2 draft UI
work remains next after this diagnostic tooling gate.
