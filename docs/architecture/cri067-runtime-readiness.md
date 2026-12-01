# CRI067 — Runtime readiness and failure propagation review

Status: design gate, no production modifications. Source reviewed at a75968b1.

## Accepted foundation

All three DLLs have individually achieved 100% native Debug line coverage.
See cri065-session-transaction.md for exact revision-specific results.
The coverage phase is complete; this review is about correct behavior,
not reaching another percentage.

GameState already validates explicit project selection, instantiates a
saved Cereal JSON Realm, and commits owned runtime objects only after
instantiation. The project-root lease restores the prior root on failure
and exit. This does not yet establish complete game readiness.

## Source-confirmed gaps

1. IAppState::on_enter returns void. Engine::switch_state exits the
   previous state, changes mode, installs the new state and calls
   on_enter without receiving a startup result. Failed GameState startup
   leaves an inactive GameState but the Engine can remain in Game mode.
2. Project::initialize returns void. It creates Realm shells and calls
   ScriptLoader::load_script_library with a CWD-derived DLL path. On
   failure it logs an error and returns. ProjectManager::load_project_from_file
   still logs success and returns the Project. A successfully instantiated
   Realm therefore does not imply that required scripts initialized.
3. The descriptor has build_settings.game_dll_name, but the pointer
   loader constructs Project using name and persisted root; Project
   derives the DLL name from the name. It does not apply the supplied
   build settings there. The selected descriptor parent should be the
   authoritative root for runtime path resolution.
4. ScriptLoader retains a process-global IPlugin pointer but no module
   handle; registration, startup and shutdown callbacks have no explicit
   registration rollback contract. ScriptFactory stores creator callables
   in a singleton. Unloading the DLL while creators, Cereal registrations,
   live objects or callbacks still refer to its code is unsafe.
5. Engine::shutdown resets the state after GUI and event services have
   been destroyed, without explicitly invoking on_exit there. The Engine
   destructor follows a different destruction order. Both paths need
   review before introducing session-owned native plugin teardown.
6. Engine::make_context uses default initialization of InitContext.
   Some pointer fields lack default initializers and the function
   does not assign event_poller; the Game branch does not assign theme,
   font or icon pointers. Audit and establish deterministic defaults
   before expanding the runtime service contract.
7. LaunchState requests transitions from its own update/callback path.
   A state may be destroyed while its own member function is still
   returning. Do not attempt synchronous recursive fallback by calling
   switch_state from GameState::on_enter. Review a safe transition
   boundary in the Engine loop.

These are source-review findings. No new native reproduction,
performance measurement or coverage measurement is claimed.

## Proposed startup contract

The Engine owns the application loop and transition decision. GameState
owns a game-session transaction. A failed session must not receive
gameplay update/render dispatch. Keep application-running status distinct
from session-readiness status; an interactive launcher must not be
forced to quit just because a selected game fails.

A runtime launch request should identify the chosen descriptor and
resolved project root, required script backends, build configuration
and entry Realm. Retain the existing fixed authoring directory
conventions. Prefer explicit paths and a single owner for each resource.
No implicit TestProject fallback and no implicit authoring-file saves.

Startup stages, in dependency order:

- Validate selected descriptor and deterministic Engine services.
- Read project metadata and validate the declared script requirements.
- Resolve required script resources. Register native types before
  deserializing any Realm that needs them.
- Instantiate the selected Realm into owned runtime objects, establish
  links and initialize the required scripts/assets. Exact ordering
  within this stage must account for entity and script dependencies.
- Commit session and communicate the result to the Engine. Only then
  dispatch gameplay updates. Retain a useful diagnostic on failure.

Use a structured startup result with a stable status/stage and human
readable diagnostic. The exact API is not selected in this document.
Prefer synchronous result propagation at the startup boundary over a
per-frame virtual readiness check or an interpreter in Game.dll. If
the shared IAppState ABI changes, rebuild all DLL consumers together.
Do not add a parallel global flag or misuse Engine::is_running.

Proposed recovery policy: an interactive Run Project failure returns to
a usable Launcher with a diagnostic; a standalone failure exits
unsuccessfully. A future Editor Play failure preserves the authored
Realm and leaves editing available. The Engine should perform recovery
at a safe transition boundary, not by a nested state switch from the
state currently entering. Error presentation and process exit-code
plumbing still require design.

## Native and Python script policy

A project that uses only built-in Elements, or only Python scripts when
supported, should not require a project-specific native DLL. A project
that explicitly requires native code must fail startup if the required
DLL cannot be loaded or initialized. Do not infer that native code is
optional merely because its DLL is missing. Do not infer requirements
solely from a filename extension. Define explicit descriptor metadata
and a tested legacy compatibility policy first.

Python remains the intended first-class beginner-facing gameplay
language. Native C++ remains available for advanced use. Both should
share the Engine-controlled lifecycle, not independent game loops.
This is a proposed contract, not implementation of Python.

## Safe implementation sequence

- CRI068: deterministic InitContext initialization and focused context
  regression; separate project metadata/requirements from native
  plugin startup, retaining existing APIs until migration is agreed.
  Begin with the context prerequisite as a small independently tested
  change.
- Following batches: resolve script requirements and paths, propagate
  native loading results, define registration and teardown ownership.
  Exercise missing DLL, missing factory, null plugin, registration/
  startup failures and script-free cases. Do not add FreeLibrary until
  all references into the plugin are demonstrably retired; if safe
  unloading cannot yet be guaranteed, document a deliberate process-
  lifetime pinning policy rather than claiming hot reload.
- Establish explicit GameState startup result and safe Engine transition
  handling, with interactive/standalone recovery tests.
- Reconcile actual Editor-authored Realm and project formats, hierarchy
  restoration, camera selection, and real rendering smoke tests.
- Stage Python API/lifecycle only after native and script-free startup
  contracts are sound.

These batch boundaries and recovery policies are recommendations, not
an approved ABI or descriptor schema. Do not alter historical tags,
merge, migrate user projects or remove features during this review.

## Validation policy

Use focused affected-module regression tests for small supporting
changes. Full Engine and Editor baseline campaigns are not reopened.
Full affected-module regression belongs at substantial integration
gates; all-module release validation requires an agreed release scope.
No production files, tests, templates or coverage filters changed in
CRI067. No rebuild or coverage rerun is needed for this document.
