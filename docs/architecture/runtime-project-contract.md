# Salix Runtime Architecture and Project Filesystem Contract

**CRI059 — design baseline, 1 December 2026**  
**Reviewed source:** `90637b3` on `test`  
**Status:** architectural direction; not an implementation or runtime acceptance report.

## 1. Purpose and identity

SalixGameStudio is an educationally accessible, general-purpose game engine with native-performance ambitions. Its magical vocabulary is intentional: Realms, Entities, Elements, Realm Designer, World Tree and Scrying Mirror are part of the product identity. Realms is the canonical term for game worlds and levels, replacing the older Scenes terminology.

The goal is a development environment approachable by a child learning to program, while preserving the control an experienced engine programmer needs. A learner should be able to attach a Sprite2D and a script to an Entity, edit a line of code, and observe the resulting behavior. Python is the intended first-class beginner-facing gameplay language; native C++ remains an advanced extension path. Neither performance parity with established engines nor Python runtime completion is claimed by this document.

Design principles:
- Correctness and predictable ownership before optimization; performance demonstrated by repeatable measurement.
- One authoritative Engine-controlled game loop; no duplicate game loop or unnecessary per-instruction dispatcher in Game.dll.
- Simple workflows by default, advanced capabilities available when needed.
- Filesystem conventions teach organization without imposing arbitrary project size limits.
- Editor-only intelligence must not impose costs or dependencies on shipped games.

## 2. Module boundaries

| Module | Intended responsibility |
| --- | --- |
| SalixEngine.dll | Shared timing, input, ECS, assets, rendering, events, scripting infrastructure and platform services. |
| SalixEditor.dll | Authoring, project management UI, realm editing, preview, reflection-driven property inspection and future script workspace. |
| Game.dll | Generic runtime session coordination: select and validate a project, instantiate its runtime realm, delegate update/render, and shut down safely. |
| Project-specific script DLL | Native game logic and registration through Engine interfaces; not the generic Game.dll. |
| Python gameplay scripts | First-class gameplay behavior through a bounded, documented Engine API; integration, ownership and distribution still require design and validation. |
| Launcher / standalone executable | Application entry and launch configuration; no independent simulation loop. |

The Engine currently calls GameState::update, which delegates through ProjectManager, Project, RealmManager, Realm and Entity to Element::update. Native scripts can call Engine services directly. The existing chain is a useful foundation, not proof of a functioning end-to-end runtime.

The intended frame lifecycle is Engine timing/input, game update and simulation, then render/present. Exact input sampling, fixed-step physics, event ordering and scripting phases require explicit review. Python should use the same lifecycle and Engine services, not a separate simulation loop. Do not introduce new abstractions or cross-module dispatch unless justified by a concrete requirement.

## 3. Project filesystem contract

The user chooses the project root. The selected .salixproj descriptor identifies the project. Within that root the standard authoring directories are:

```text
MyGame/
  MyGame.salixproj
  Assets/
    Realms/
    Images/
    Audio/
    Models/
    Scripts/
  Generated/
  build/
```

Assets and its five named categories are the intended standard project layout. Project creation should scaffold them automatically; empty categories need not contain dummy assets. Nested directories within categories must be supported. Generated and build are tooling-managed locations, not authoring categories; they are created when needed. Additional categories or package mechanisms can be introduced through explicit contract extensions rather than ad hoc changes.

Internal references should be relative to the selected project root, not a developer's machine, repository checkout or current working directory. Resolve and validate paths with a common policy, including nested files, missing resources and path escapes. The implementation of symlink handling, case sensitivity, asset identities and packaging is deferred for explicit design and tests. Never silently move, delete or rewrite authored assets to enforce a convention.

The authoring layout does not prescribe the physical layout of a shipped asset pack. Packaging may use an optimized representation as long as logical asset identities and runtime resolution remain correct.

### Legacy compatibility

The tracked Sandbox/TestProject uses Assets/Scenes and older descriptor keys scenes and starting_scene; current ProjectConfig uses realms and starting_realm and ProjectManager scaffolds Assets/Realms. The non-YAML TestProject.salixproj is Cereal JSON, not binary; descriptor and realm serialization formats are separate decisions.

Realms is canonical going forward. Legacy project detection, migration and any backward-compatibility policy must be explicit and tested before moving files or changing descriptors. Keep Sandbox/TestProject as a useful development fixture; its old hardcoded paths were intentional proof-of-concept conveniences, not the future runtime contract.

## 4. Runtime launch and data ownership

The target is one reusable game-session implementation for Launcher Run Project, future Editor Play/Stop, and packaged standalone launch. These entry points supply the selected project and runtime configuration; they need not use identical UI or process arrangements. Define an explicit launch contract and a single authoritative owner for each runtime resource before changing public interfaces.

Startup must validate configuration and required capabilities, load project metadata and required script types, deserialize/instantiate the starting realm, establish ownership and initialize entities/scripts, then declare the session ready. Confirm the precise dependency order through tests. Failure must not be silently treated as success, start a partially initialized simulation, or create/save a replacement authored realm as an implicit recovery action.

Authored data and mutable runtime state are separate. Play/Stop must preserve authored data unless the user explicitly requests a supported transfer of changes. Runtime saves, if implemented, belong to an explicit save-game workflow. Shutdown must stop updates and destroy live script objects and callbacks before releasing their code modules or required Engine services. Define plugin handle ownership, registration lifetime and error propagation before promising project switching or hot reload.

## 5. Rendering and performance

Gameplay should not depend unnecessarily on a specific graphics API. SDL platform/window/input services are distinct from SDL_Renderer. Basic 2D standalone games should be a supported target for the SDL rendering backend; advanced graphics and Editor capabilities can require a more capable backend. SDL rendering may itself be hardware accelerated. Review IRenderer capabilities and actual implementations before changing them; unsupported capabilities must be reported clearly.

The user reports the pure SDL game-rendering path is currently broken and Editor operation requires suitable accelerated modes. These are review inputs, not independently reproduced findings.

Measure startup, frame-time distributions, entity/script update throughput, allocations and rendering costs in representative Release configurations. Avoid premature threading, blanket abstraction or speculative optimization. A native hot path and an accessible Python API can coexist, but binding overhead, interpreter lifecycle, error handling and performance must be measured. No benchmark target or claim of Unreal/CryEngine parity is established here.

## 6. Future script workspace (not a dependency of this campaign)

A separately organized, dockable text-editor module hosted by SalixEditor should allow users to open a script from its associated Element and edit it within SalixGameStudio. Tracker_HUD is an independent Neovim proof of concept for cursor-aware semantic understanding and accessible presentations. Its eventual integration or port is not yet selected.

Keep source-inferred facts, reflection metadata and observed runtime values distinct. The future workspace should help learners connect a source line with an on-screen effect, while preserving expert detail and honest uncertainty. Source analysis and educational presentation must remain outside the shipped game's required runtime and update loop.

## 7. Review findings and implementation sequence

Source findings at the reviewed revision (not native reproductions):
- GameState::on_enter selects the hardcoded Sandbox project; LaunchState's Run Project callback does not forward the selected path.
- ProjectManager's JSON reader and legacy descriptors disagree on realm keys; persisted absolute paths reduce portability.
- Project::initialize creates realm shells; RealmManager::load_active_realm calls on_load without itself deserializing a file.
- ScriptLoader uses a single plugin pointer and does not retain module handles for coordinated unloading. Script path resolution and initialization failure propagation need review.
- The generated Sandbox launcher references an older Engine initialization API and a context field absent from the current InitContext.
- Sandbox script discovery uses a non-recursive glob; nested script builds require an explicit discovery/build policy.
- GameState failure handling and the default-realm creation/save fallback need review before running non-disposable projects.

Proposed sequence:
1. CRI060: trace runtime launch and ownership; define launch success/failure and path contract, with focused tests before production changes.
2. CRI061: project descriptor and realm loading, canonical Realms naming, authored/runtime separation.
3. CRI062: native plugin and Python lifecycle boundaries; verify native execution first, then stage Python integration without claiming it already exists.
4. CRI063: renderer capability review, standalone and Editor launch paths.
5. CRI064: complete Game_tests and DLL-scoped native coverage reporting; introduce focused test infrastructure earlier wherever needed for safe changes.
6. CRI065+: incremental approved fixes, integration and performance validation.

Batch numbering is planning guidance; adjust it when prerequisites demand. Do not defer regression tests until the coverage phase.

## 8. Acceptance and preservation rules

- Work on test; do not merge or retag existing milestones without explicit approval.
- Preserve measured Windows x64 Debug line-coverage baselines: SalixEngine.dll 7,622/7,622 at frozen v0.1.0-rc.1; SalixEditor.dll 4,266/4,266 at e11fe924. These are historical measurements, not fresh measurements at this documentation revision.
- No exclusions, weakened tests or deletion of functionality to meet coverage. Track denominator changes. Game.dll has no accepted native coverage baseline yet.
- Establish behavioral tests using isolated temporary projects; native build, integration smoke test and relevant regression/coverage gates for each implementation batch. Keep existing authored projects safe.
- Verify project selection from a different directory, nested asset/script paths, valid and invalid descriptors, nonempty realm instantiation, script update with controlled delta time, failure recovery without authored-file modification, and ordered shutdown.
- Keep CRI058 Editor findings (NaN after duplication, docking-dependent interaction, framebuffer/event logging and runtime format verification) separate from confirmed new runtime regressions.

This document captures design direction only. No production implementation, public API, tests, project files, build configuration or coverage configuration are changed in CRI059. Open design decisions include legacy migration policy, runtime descriptor/realm formats, resource ownership, launch API, Python embedding/bindings, and packaging.
