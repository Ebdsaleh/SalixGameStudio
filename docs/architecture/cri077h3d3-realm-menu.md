# CRI077h3d3 — Native Realm authoring interface

Base 37810c17 accepted (9920/40543), owner manual exit checklist 8/8.
Expose existing verified frame operations through File > New Realm,
Open Realm, Save Realm, Save Realm As, Save All Realms and Close Realm.
Separate draft/export remain unchanged. Realms menu lists session IDs,
names, filenames and dirty asterisks; active name appears in menu bar.
New/Open/Save As use a centered modal; Open lists up to 100 immediate
authored-suffix files (scans up to 1000), accepts typed nested paths
relative to Assets/Realms, strict backend checks content and containment.
Save As create-only .yaml/.yml, existing source Save; unsaved Save opens
Save As. Ctrl+S and Ctrl+Shift+S when no active text/widget/popup/gizmo.
Realm Operations status window reports success/failure, partial Save All.
Save All still uses existing saved destinations, no invented filenames;
activate failed/unnamed docs individually and Save As. No new filesystem
race guarantees. No project descriptor mutation or runtime conversion.

Close active clean document directly; dirty/conflicted document opens
Save/Discard/Cancel. Save and Close routes missing/changed/unsaved to
Save As, otherwise existing Save; close request only after successful
publication, checks ID and ordinary safe-close predicate. Discard
captures exact authored model stamp at presentation and rechecks on
submission and at frame close. Last bound Realm still cannot close;
use File Exit. Forms pin active ID and do not execute file/ownership
changes in UI draw. Existing quiescence and built-in preview restrictions
remain. Exit confirmation centered and wrapped for long source paths.
No project switch or external file association. Existing shutdown
guard only handles ordinary stop, not forced teardown or power loss.

Four new Editor cases exercise actual menu and selector routing, modal
rendering and Cancel button, and shared form
submission/close handlers (not native typing/mouse interaction), first
save, open, partial Save All, cancel, occupied Save As and Close rejection,
successful Save As and Close, late edit after
discard consent and retry. Expected full 9924 (8613/1287/24).
Native build, GUI smoke and regression pending. Next refine UI as needed
then guarded project transition and external Realm launch. 
