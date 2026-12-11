# CRI078b3 - Protected in-Editor New Project
Reuse the existing starter writer and checked post-presentation Launcher
continuation. Independent Editor save-mode picker defaults to Projects.
Picker callback only queues a selection; no authored creation on cancel.
Existing dedicated empty folder required; collection root rejected.
Resolve current configuration using explicit Save Project, then the existing
retained-Realm Save All / Discard / Cancel consent. Creation occurs only
after authorization. Creation failures retain the current Editor and any
successful earlier saves; late opening failure retains the created project
on disk, never silently deletes it. No new runtime activation mechanism.
Existing source validation and naming limits are unchanged.
One new menu test and strengthened existing native switch case in canonical
EditorState.test.cpp. Expected 9994 full cases. Native validation pending.
