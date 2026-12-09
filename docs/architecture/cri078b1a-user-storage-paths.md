# CRI078b1a - Windows user storage path foundation

Owner approved Documents-first storage and deferred SGS-FEAT-CONSOLE-001.
Accepted parent bc48165d: 9950 cases / 41382 assertions, manual 11/11.
This gate only resolves paths and injects policy; no filesystem mutation.

Current Windows Known Folders (Documents, LocalAppData) are resolved using
SHGetKnownFolderPath with KF_FLAG_DEFAULT, not the original default path.
Balance COM initialization, including S_FALSE; a pre-existing different
apartment is left owned by its caller. Release returned memory with
CoTaskMemFree. Independent root diagnostics; no environment guessing,
CWD changes, creation, or hidden fallback. Network/OneDrive resolution
can fail or block; path resolution is not proof of subsequent writability.

Derive Documents/Salix Game Studio/{Preferences,Projects} and
LocalAppData/SalixGameStudio/Cache. The explicit Cache child does not
classify its parent (which still has legacy layout preferences) as disposable.
Native wide filesystem paths are preserved; diagnostic text uses UTF-8,
not a promise of full downstream Unicode or long-path support.

Launcher explicitly resolves policy for Launch/Editor startup; default
Engine and ProjectManager construction remains disabled/memory-only.
Engine Pimpl and ProjectManager Pimpl retain copies; no new virtual methods,
public object layout changes or InitContext layout changes.
No changes to browser behavior, descriptor, Realm, workspace, layout,
bootstrap config, cache persistence or standalone Game startup. Next gate
CRI078b1b adds versioned YAML navigation, lazy creation and default Projects;
CRI078b1c adds discoverability. No migration before separate review.

Seven pure/isolated tests and one native Engine injection case; actual
Known Folder lookup is owner manual validation, not a regression dependency.
Expected full total 9958 (8631 Engine, 1303 Editor, 24 Game). Stop on RED.
