# CRI077h3b1 — Authoring activation scope and stale callback isolation

Base b31911b4 accepted on ERIDU. Split h3b into two gates so callback
isolation is verified before moving live manager ownership. This batch
adds an activation-scope token to EditorContext; each renewal expires
old weak tokens even on A -> B -> A. All centrally queued commands
capture that scope and are inert after expiry, including detached
batches. Expired scopes reject new submissions. Existing panel lifetime
guards remain. File dialog callbacks capture scope at dialog opening
AND check before deferred dispatch, so late media selection cannot
resolve matching local IDs in another document. Inspector reinitialization
with a different context also renews its panel callback lifetime.

Nonvirtual reset_realm_interaction methods clear inspector selection,
World Tree pending rename IDs/buffer, Designer local transient flags,
Portal borrowed camera/planar-frame readiness. Context selection reset
clears borrowed selected Entity/Element/Camera and IDs, not authoring
manager, queues or preview. EditorState::on_exit expires scope and clears
interaction state; on_enter expires previous context scope. No new
renderer interfaces, no changes to runtime RealmManager. No GUI context
or GPU required for reset methods.

Six new tests: detached queue expiry and fresh activation; selection
reset preserving ownership and queues; stale media dialog A -> B -> A
and valid new callback; queued media/visibility expiry; World Tree
purge cannot cross overlapping GUIDs; actual EditorState exit expires
scope and selection while retaining authored data. Native build/test
pending. Expected Engine 8612, Editor 1261, Game 24 = 9897.

Important limits: not yet live multi-Realm binding. The next gate must
drain deferred commands, sync_queue and EventManager events before
switching; scope renewal is not permission to drop pending edits.
Raw sync_queue entries and unqualified events are not automatically
scoped. Do not switch during active rename/property edit, drag/drop or
gizmo use. Reset helpers do not cancel native ImGui active IDs/drag
payloads or release renderer camera bindings. Use a quiescent boundary,
invalidate borrowed pointers before preview destruction and rebind
camera/preview safely. No normal save, close prompts or external file
association. Existing full session teardown/listener lifetime issues
and audit findings remain separate. Weak token usage assumes callbacks
only observe expiration, do not retain strong ownership; single-threaded
Editor frame contract. No current coverage claim.
