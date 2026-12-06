# CRI077f1 — Explicit Editor export of saved authored Realm

Base 0a7ffab5 accepted for continuation, 9852/38793 native full
regressions, exact build provenance incomplete. Owner requested next
pull. File > Export Saved Realm to Runtime... opens an explicit
nonmodal export window in the existing Editor ImGui workflow.
Only explicit valid Planar2D sessions are supported. The source is
the authored starting Realm selected at Editor entry, not a new
launcher selection, preview pointer or arbitrary disk file. Root
and rendering settings are session-pinned. The operator enters an
unused filename (no required extension) under existing Assets/Realms.
The e5c create-only publication gate retains destination validation,
independent runtime reload, no replacement and cleanup warnings.

Queue at most one export request; execute after deferred commands,
events, preview maintenance and rebuild on the renderer thread.
Reject known unsaved changes using EditorRealmManager::is_dirty
and remaining deferred/sync queues, not the preview rebuild flag.
No implicit save, snapshot reset, descriptor rewrite, active Realm
switch or gameplay launch. The window explicitly says saved disk
input: external edits since entry are not detected and are subject
to strict conversion preflight. The dirty check is not a proof of
all authoring state equivalence. No new public interface or format;
test-only hooks drive the same queued request and status path.
Reset export state on entry/exit; no background work.
Synchronous decode/verification can block the UI for large Realms.
Existing editor lifecycle limitations remain outside this batch.

Four Editor cases: queued successful publication with independent
runtime read and session/source/descriptor preservation, same-frame
deferred edit rejection, unavailable session/nonplanar/path rejection,
invalid saved source. Tests use camera and transform-only authored
input to avoid requiring a real GL context in the EditorState probe;
native texture publication was established in e5c. Actual menu clicks
and full application export on ERIDU remain unverified. Expected
Engine 8598, Editor 1238, Game 20. No timer changes or coverage claims.
Next: explicit runtime artifact selection and launch integration,
without repurposing the authored starting Realm.

## Native acceptance — CRI077f1

ERIDU capture 11822 lines, SHA-256 cf824a7a3df8b091526f12c9b3e6784b6e738445f39918c2d5d588b3000f8d71.
Exact HEAD ec9326e7 at line 19; all four builds successful (44,69,90,106).
Focused Editor 135/1112, 1103 filtered (3063–3065). Full Engine
8598/29247, Editor 1238/9053, Game 20/549, total 9856/38849, all passed
zero failed/skipped. +4/+56. MSB8028 remains. Accepted with full
revision/build/focused/full execution transcript; no manual menu or
fresh coverage claim.
