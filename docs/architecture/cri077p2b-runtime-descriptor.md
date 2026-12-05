# CRI077p2b — Runtime project descriptor integration

Base be83d48d. Normal GameState startup calls concrete ProjectManager::
load_runtime_project_from_file. Use same typed descriptor reader as
Editor (YAML, wrapped/unwrapped JSON, historical aliases). Validate
metadata/manifest, derive root from selected file, preflight declared
starting Realm as regular file with strict JSON runtime envelope
(value0 object, name/path strings, entities array). Parse document
shape before Project initialization; do not deserialize Entities or
run lifecycle twice. This is not full Cereal validation, native trust,
resource-hardening or session readiness. Actual Cereal loading and
on_load remain in GameState/RealmManager with existing root lease.
Authored YAML, missing or malformed document shape reject before
Project initialization. Internal entity data may still fail at load;
external changes between preflight and loading are not excluded.

Legacy public load_project/load_project_from_file JSON behavior
preserved. Extract activation tail from old pointer loader and reuse
in new validated route. No new vtable or class layout change.
Project retains rendering settings; render dispatch unchanged.

Existing Project still derives DLL basename from project name and
resolves CWD/build. Reject obvious path separators, Windows forbidden
filename characters, ASCII controls and dot/dot-dot names on new route.
No new use of descriptor game_dll_name, no trust claim or native plugin
ownership changes. Missing plugin still tolerated by existing Project
behavior. Other Project metadata (engine version, file name, DLL name)
retain legacy derived/default behavior. SGS-ARCH-001/002 and
SGS-SEC-001 remain open. Do not run untrusted projects/plugins.
Strict metadata validation can reject previously accepted invalid
manifests in GameState; legacy API unchanged.

Three new Game cases: typed settings/root/invalid replacement; actual
Cereal sprites through YAML descriptor with legacy mock submission
and root restoration; authored YAML/JSON or malformed runtime envelope
rejection before native activation. Two historical diagnostic
expectations updated because invalid selection now fails earlier.
Expected Game full suite 17 cases (14 + 3), native validation pending.
No fresh coverage measurement. Next: runtime planar session integration
and authored Realm conversion gate. Save Realm as Draft recorded
separately as future feature; no authoring or persistence writes added.
