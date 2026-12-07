# CRI078 — Realm authoring workspace (ownership review and design)

Reviewed source at 9378e4ef; owner requests New/Open/Save in active
project, multiple open editable Realms with independent unsaved changes,
later external Realm file association. This record is the design and
acceptance contract, not implemented multi-Realm support.

## Current ownership and lifecycle

- EditorState::Pimpl owns one EditorContext, PanelManager and EditorCamera.
  on_enter calls read_editor_project_selection, validates descriptor and
  starting authored Realm shape, pins root/source/settings, then loads
  one EditorRealmManager. No runtime Project initialization or DLL load.
  export_source currently denotes starting authored file; must follow
  the active document for saved-file export after workspace integration.
- EditorContext owns one EditorRealmManager and one unique_ptr<Realm>
  preview; active_realm, main_camera, selected_entity and selected_element
  are borrowed. RealmDesignerPanel::initialize creates preview. Manager
  owns vector of archetypes, GUID index, shared WorldTree nodes and unique
  immutable RealmSnapshot. load_realm_from_file replaces that vector and
  baseline; clear_realm likewise resets baseline. Do not use either to
  switch between unsaved documents. The YAML recovery reader is permissive;
  explicit Open must use strict read and distinguish empty from failed.
- EditorRealmManager::sync_preview_realm clears live entities and rebuilds
  from authored data; old pointers become invalid, main camera resolved
  afterward. The end-of-frame pipeline detaches commands, drains events,
  maintains preview, rebuilds if dirty, then handles publication. A
  rebuild flag is not unsaved-state. Do not switch worlds inside panels,
  while deferred work remains, or during render.
- WorldTreePanel stores rename IDs and drag payload GUID; ScryingMirrorPanel
  has independent selected IDs and deferred media callbacks that capture
  entity/element IDs and resolve through the *current* manager. Existing
  weak callback lifetime guards panel destruction, not document switching.
  RealmPortalPanel caches game_camera and resolves against active Realm.
  Renderer may borrow camera; selection/gizmo state and asynchronous
  dialog results need explicit invalidation or document-generation binding.
  Events carry local IDs, not document IDs. Different files can use the
  same IDs; never route old events to a new document by GUID alone.
- RealmSnapshot compares entity/element identity and reflected properties;
  New states always report modified; unknown reflection can report dirty
  even for unchanged raw YAML. Manager dirty check is order-insensitive
  for top-level vector, element lookup also by ID. Before normal Save,
  establish full ordered authored semantic baseline (unknown raw values,
  name, ownership, visibility, order, hierarchy), and refresh it only
  after confirmed publication. Normalize New/Modified UI states on save;
  retain the existing snapshot inspector contract and test it.
- Runtime Project owns a separate RealmManager; it owns name-keyed
  unique_ptr<Realm> and one active borrow. Runtime load uses cereal JSON
  not authored YAML. save_active_realm still hardcodes sandbox path.
  Do not reuse it for Editor documents, or change runtime state to
  represent active editor tab. Descriptor starting_realm is launch
  metadata, distinct from active authored document.
- h1 writer verifies create-only YAML through strict reparse and moves
  exact staged bytes. h2 is a copy, not a normal Save and does not rebase
  snapshot. Duplicate component types are unrepresentable by v1 mapping;
  reject rather than silently lose data. Existing .realm files can be
  authored YAML (Ghost), so inspect content rather than assume extension.
  No final format migration or blanket OS association for .yaml.

## Target

One EditorProjectSession per selected canonical .salixproj. Own
several RealmDocument records (stable session document ID, canonical
project-relative source path or untitled, name, unique manager/ordered
authored model, independent immutable baseline, independent dirty
status, last observed source bytes/fingerprint). One active document
initially binds existing World Tree, Scrying Mirror, Designer and Portal;
one disposable active preview with borrowed pointers cleared during
transition. Inactive documents keep edits in memory, not serialized as
temporary files or reloaded on switch. Reuse project services and layout.
Do not use shallow YAML copies as baselines. For existing context
ownership, move the owning manager into/out of document records at the
boundary or migrate to session-owned records plus nonowning context
accessors with one clear owner; do not introduce a second owner.
Test ownership before enabling switching. Authoring documents and
runtime Realms remain distinct.

Opening canonical same file activates existing document, not disk
reload; detect aliases on Windows (including case and equivalent file
identity), reject outside-project path or ambiguous project ownership.
Strict read/preparation before publication; failed open retains active
document and all dirty records. Start with separate active preview,
not simultaneous additive composition, cross-Realm parenting or
runtime streaming. Later additive preview needs qualified IDs,
per-Realm camera policy and explicit render/update contracts.

UI proposed: File > New Realm, Open Realm, Save Realm, Save Realm As,
Save All Realms, Close Realm, Save Realm as Draft (copy), Export Saved
Realm to Runtime. Visible open-Realm tabs/list or grouped World Tree,
active marker, asterisk for unsaved changes. Ctrl+S active, Ctrl+Shift+S
Save As, separate Save All; deliberate Salix choice rather than copying
Unity shortcuts exactly. New empty or camera starter template, untitled
and dirty until saved. Normal Save of existing active document verifies
staged YAML and checks external edits before replacing intended file;
failure must retain old file and baseline. No implicit overwrite on
Save As, no automatic starting_realm mutation. Save All reports each
result and remains dirty for failed items, not a multi-file transaction.
Close/Exit/Project switch need save/discard/cancel for dirty documents,
including inactive ones, plus application window close path. No silent
discard, including on failed switch. Preserve project descriptor and
layout unless explicit project metadata edit.

External file opening later: resolve unique canonical owning project,
validate descriptor and authored content, open project with explicit
initial document request; never alter descriptor start just to open
a file. Reject ambiguity, unsupported runtime JSON, outside ownership;
no Windows registry or extension-association change yet.

Unity inspiration: separate scenes in Hierarchy, per-scene save/dirty
markers, active scene, additive open and explicit save/discard prompts
(https://docs.unity3d.com/2022.3/Documentation/Manual/setupmultiplescenes.html).
Salix first phase is multiple documents with one editable/preview-active
Realm; simultaneous additive rendering is a separate feature.

## Staged implementation gates (after k2 green)

1. h3a document ownership foundation: detached strict authored load,
   independent manager/baseline and source identity, two documents with
   overlapping GUIDs and nested YAML edits, switch without reload,
   failed open preserves both; no UI/persistence changes yet.
2. h3b active binding: safe frame boundary, cancel/stamp deferred media
   and rename/drag callbacks, invalidate old pointers/camera/event state,
   rebuild active preview, preserve dirty inactive model; actual panel
   integration tests including duplicate IDs, repeated switches, stale
   dialog, close and teardown. Runtime export tracks selected saved path.
3. h3c verified normal Save/Save As/New/Open and File menu + active tabs,
   conflict detection and no-clobber, exact post-save baseline, all
   previous drafts retain copy semantics; test filesystem failure,
   clean/dirty transitions, external change and legacy authored .realm.
4. h3d Save All and close/project/exit safeguards, including failed save
   and cancel with inactive dirty document; actual native GUI smoke.
5. h3e explicit external launch route, file association after extension
   policy and owner approval; no implicit cross-project dirty discard.

At each gate: focused tests, all three logged native suites, manual
interaction where relevant. Preserve historical coverage, audit findings
and no new runtime/renderer interfaces. No production feature changes
in k2. No full multi-Realm guarantee until these gates are validated.
