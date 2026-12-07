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


## CRI077k1 — Automatic reporting ZIP

Native k acceptance at 674e14ba: Windows CMD exit 0, quiet summary,
complete combined and six individual reports, Engine 8612/29515,
Editor 1247/9374, Game 24/737, total 9883/39626. Owner's manually
zipped evidence was read and CRC-checked. Native failed-suite
reporter path remains unobserved; intermittent incident stays open.

Same invocation: run_regression.bat. After all suites finish, including
failed or missing executables, package the complete timestamped run
directory using the existing CMake -E tar ZIP support. The ZIP is
placed directly on %USERPROFILE%/Desktop, even with a custom log root;
if Desktop is absent use the log root. Print its exact location.
Keep the original directory and every previous ZIP. A cooperative
lock reserves a unique archive/stage name; collisions get a random
suffix. Create in private stage, extract the generated archive there,
compare complete file lists and SHA256 hashes, then publish. CMake
3.21+ uses NO_REPLACE rename; older supported CMake uses the lock,
existence check and -E rename (not hostile concurrent writer proof).
Only the reserved temporary stage is removed on success. Packaging
failure leaves original logs, may retain private stage and returns
nonzero independently of suite results. A fatal logging failure or
interrupt before packaging cannot guarantee an archive. No automatic
retry, no new dependency, no changes to tests or coverage.

Linux CMake 3.31.6 smoke checks: failed assertion plus later passing
suites produces ZIP and nonzero; same-second green rerun creates a
distinct ZIP; prior hashes unchanged; packaging same run again uses
suffix; absent Engine still packages after Editor and Game; absent
Desktop falls back to custom log root; occupied archive workspace
fails without overwriting sentinel or original evidence. Also repacked
all seven actual owner-native log files and verified exact member
bytes. Native Windows packaging and older CMake fallback unexecuted.

Native k1 acceptance at cda3c39b: automatic Desktop ZIP, seven readable
members and valid CRC, matching combined and separate doctest reports.
Engine 8612/29515, Editor 1247/9374, Game 24/737; all process exits 0,
zero failed/skipped; total 9883/39626. Native failure path remains
unobserved. No fresh coverage or intermittent incident closure.

## CRI077h3b1a — avoid stale executables after a failed build

Use explicit `call build_debug.bat regression` in VS Developer CMD before
focused or full regression after a source change. This mode invalidates
only the three generated Debug test EXEs before configuration, checks they
are absent, then invokes CMake for all four consumers together. No test
execution is implicit. Stop on any build error; partial fresh outputs may
remain but old test EXEs are absent if invalidation completed. This is not
a binary provenance manifest or protection against other build entry points,
concurrent builds, locked files or manually copied binaries. Existing single
target and no-argument modes are unchanged. For changed shared layouts or
an interrupted/failed build, explicitly clean Debug targets first. Always
check focused test count (zero executed is not acceptance), then run
run_regression.bat as before. No change to the regression logging contract.
