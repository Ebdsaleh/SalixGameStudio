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

## Native validation and corrective gate CRI077h3d3a

Native 2026-12-08 at 2553820f: regression build exit 0; focused
3/4 cases (112/113 assertions), broader 111/112 (1348/1349).
Full Engine 8613/29536 pass, Editor 1286/1287 (10382/10383),
Game 24/737 pass; 9923/9924 cases and 40655/40656 assertions,
Editor exit 1, aggregate FAIL. Same failure in all three selections:
Actual File menu creates a new Realm and routes first Save to Save As,
workspace size 1 instead of 2; New rejected: pending edits or active
interaction. Full evidence preserved privately. Manual checklist 15/15
owner-confirmed, screenshots corroborate new/save/switch/close behavior,
including occupied filename rejection and centered exit modal. Two actual
OpenGL Editor transcripts exit 0; no independent saved YAML bytes.

Source diagnosis: StateMenuActionFixture menu-only frames do not perform
startup preview rebuild/event processing. The first full update drains
events then sync_preview_realm dispatches OnMainCameraChangedEvent to the
queue, so requesting activation in that update can hit the existing
quiescence guard. The other successful integration cases warm up two
full frames. The error is generic; the individual failing predicate was
not captured in the native log. Correct first test to warm up two full
frames and assert live startup preview, event/deferred/sync queues empty,
and no rebuild flag. Assert successful creation status and retain all
original menu/validation/Save As/Open/selector assertions. No production
source or guard changes, no retry, test removal or weaker assertion.
Native rerun required; expected full 9924 cases (8613/1287/24), assertion
count will increase as formerly aborted checks execute. Do not start
project-switch work until green. Manual evidence remains applicable to
unchanged production code. No fresh coverage or audit closure.

Corrective h3d3a native acceptance 2026-12-08 at e314d93a: build exit 0,
exact 1/59, focused 4/158, broader 112/1394, full Engine 8613/29536,
Editor 1287/10428, Game 24/737 = 9924/40701, all exits 0, no full skips.
Manual 15/15 evidence carried forward; production unchanged in correction.
