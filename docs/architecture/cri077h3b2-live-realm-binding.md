# CRI077h3b2 — Live Realm binding, first integration gate

Base 981dbb98 accepted on native Windows (9897/39902, focused 6/73,
broader 479/3248). No new coverage claim.

Preserve the existing startup recovery loader. Prepare a strict document
and compare its ordered raw baseline with the actual startup manager.
Only matching models enable the workspace; mismatch leaves old startup
behavior available and switching unavailable. Active manager remains
owned by EditorContext, document borrows it; each inactive record owns
its manager. Transfer unique_ptr ownership at a quiescent frame boundary
without rebuilding authored snapshots, reloading disk or changing IDs.
Workspace is destroyed before context; no dereference of borrowed
manager in teardown. Bound workspace rejects detached open/activate.

First integrated switching request is exposed through test hooks only,
not File menu or tabs, until dirty-close safeguards and normal saving
are ready. Process after existing deferred/event/maintenance/rebuild
and publication work; reject pending queues, active widget, property,
popup, drag or gizmo interaction. Same-file activation is a no-op. Stable document-ID activation bypasses
filesystem reopening, so retained documents remain editable if disk files
are removed or changed.
Prepare candidate strict load and separate preview before transfer.
Reserve new generated IDs above the outgoing and incoming authored IDs,
reject IDs within 1M of uint64 max for this live gate. Restrict both
outgoing and incoming models to reviewed built-in Transform, BoxCollider,
Camera, Sprite2D; arbitrary component callbacks and native scripts lack
a transactional staging contract, so reject rather than silently lose
them. GUID allocator and asset cache are shared, not transactional.
Unregistered raw data remains supported in detached h3a documents.
Use existing instantiator; stage camera from authored flags; expire old
activation, move managers, clear renderer/panel/context pointers and
replace preview only after preparation. No queued camera event across
switch; Portal resolves new active Realm when rendered. No simultaneous
additive rendering. Existing startup export behavior retained until first
switch; thereafter saved-file export follows active source and checks
both manager and document dirty baselines and captured source bytes.
External disk conflict
detection for ordinary save remains h3c. Requests for draft/export in
outgoing frame finish before switching, publication windows close.

Three new actual EditorState frame tests: A/B/A with retained dirty
managers and camera/selection reset plus active-source export; malformed
or unsupported open preserves activation/preview; queued next-frame
edits reject then explicit retry, empty Realm/no-op reopen, activate a
retained missing source by document ID and reject missing-source export. Expected
8612 Engine, 1264 Editor, 24 Game = 9900. Native build and test pending.
No File menu, close/exit dirty prompts, file association, full custom
component support, save/rebase or descriptor edits. Remaining lifecycle
risks include existing renderer virtual call assumptions, callbacks from
custom component types, and existing session teardown/listener issues.
Native GUI switching not yet available. Next: normal save/rebase and
dirty close gates before exposing user-facing document switching.

Native acceptance 2026-12-08 at ed02ecde: regression build exit 0;
focused 3/98, broader 537/3662, full Engine 8612/29524, Editor 1264/9739,
Game 24/737 = 9900/40000, no failures or full-run skips. ZIP CRC good;
all three processes exit 0. No native interactive switching or fresh coverage claim.
