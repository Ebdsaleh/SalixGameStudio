# CRI077p2a — Editor project selection and declared authored Realm

Base 2b0ebf4c, accepted CRI077p1. Use shared metadata reader in
Launcher Open Project and Editor entry. A bounded authoring preflight
requires a named starting Realm in the descriptor, regular file and
YAML mapping with Entities sequence. It checks document shape only;
existing RealmLoader retains its existing per-Entity validation and
partial recovery. No new Realm content format or conversion.
Preflight reads the authored file before existing load (and rechecks
on Editor entry); not atomic against external file changes. No claim
of malicious-file hardening. Errors logged, no new error UI.

Launcher Open derives directory and filename from validated descriptor,
not dialog's folder metadata, commits selection/global root only after
successful preflight, then requests Editor transition. Missing manager
or invalid selection does not transition or overwrite previous selection.
Editor revalidates selected descriptor before allocating panels or
setting mode; retains typed ProjectConfig by value in EditorContext,
uses declared Realm path instead of fixed Assets/Scenes/default_realm.yaml,
sets existing global asset root from descriptor. No Project::initialize
or native game DLL activation in this path. Existing root lifetime
policy remains; no general Editor reentry/teardown or readiness fix.
New Project dialog remains an unfinished workflow, not implemented here.
Run Project / GameState / ProjectManager runtime loaders unchanged until
next gate (avoid widening legacy native artifact loading before review).

Existing historical TestProjectYaml.salixproj points to editable YAML
and is compatible. Historical TestProject.salixproj points to old .scene;
metadata parses but Editor preflight rejects unsupported shape instead
of silently loading unrelated YAML. Use TestProjectYaml.salixproj.
CRI077a JSON default template points at a runtime Cereal Realm and is
not yet an editable project template. No user files rewritten. New
YAML authoring template/writer and runtime conversion still required.

Three new Engine Launcher cases, four new Editor cases. Four previous
Launcher success fixtures now create real descriptors/Realm files,
preserving transition/selection assertions. Shared Editor startup
fixture now creates descriptor and non-default authored path, so
existing Editor startup/frame regression actually exercises new path.
EditorContext value layout grows; rebuild application and both suites.
No new virtual interface, no rendering dispatch changes.
Native Windows validation pending, no fresh coverage.

## Native validation — 5 December 2026

Owner supplied Windows x64 Debug console tail: Engine selected regression
1556/1556 cases, 8234/8234 assertions, 7027 filtered, SUCCESS.
Entire Editor suite 1163/1163 cases, 6341/6341 assertions, no filtered
cases, SUCCESS. Combined 2719 cases / 14575 assertions, zero failures.
Editor configure 17:02:54.32–17:02:55.72 exit 0; Editor test TUs
including EditorState.test.cpp rebuilt and linked. Log begins mid-Engine
run; HEAD and initial application build not visible, but new Launcher
and Editor acceptance/rejection output observed. Accept CRI077p2a
regression at expected be83d48d, not a manual GUI smoke or fresh coverage.
