# CRI078b6 - Optional automatic workspace remembering
Shared Launcher/Editor Preferences offers Remember and restore workspace
automatically. Separate WorkspacePreferences.yaml V1 in Documents Preferences;
existing ProjectNavigation.yaml schema/bytes are unchanged. Default enabled
preserves prior behaviour; invalid policy disables automatic writes/restores.
Explicit toggles use existing bounded, staged, conflict-checked publication.
When off, startup uses the declared starting Realm and authorized exit/close
does not overwrite the saved workspace. Explicit Save Workspace remains
independent, as do Save Project and Editor layout. Reenabling takes effect
for subsequent opens and authorized exits; no live document switching.
Four new cases in existing canonical test files and expanded Launcher
checkbox case. Expected 10004 full tests; native pending.
