# CRI078b2 - Personal default layout storage
Use the explicitly injected Documents Preferences path for EditorLayout.v1.
Retain the existing human-readable V1 format, not a new YAML schema.
The old resolved LocalAppData/SalixGameStudio/EditorLayout.v1 remains intact.
On first personal restore (after project-specific layout priority), migrate
validated exact bytes only when the destination is absent, with exclusive
same-volume staging, no-replace publication and exact readback. Failure
may restore the valid legacy layout read-only. A present invalid Documents
file is preserved and reported; no automatic replacement. Explicit Save
Default can establish a new file if there is no Documents file and legacy
is invalid; it never writes the legacy file. External changes against the
entry snapshot block personal saves until restart. No distributed CAS.
Unconfigured managers do not access real user layout files. Existing
explicit isolated test override remains available. Project layout format,
workspace, descriptor, Realm and navigation behavior remain independent.
No changes to window decorations, public naming or Console.
Ten direct cases in canonical EditorLayout.test.cpp and one integration
case in existing EditorState.test.cpp; native pending. Expected full 9993
(8654 Engine,1315 Editor,24 Game).
