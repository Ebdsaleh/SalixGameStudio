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

## Native RED and h3b1a correction

At 29b19088, application, Engine tests and Game tests built; Editor tests
failed C2872 (unqualified FileDialogResult at ScryingMirrorPanel.test.cpp:773)
with follow-on C2664. The prior Editor EXE remained on disk: SHA256
4ddf03cdc853ab599b6c7f9a49525e63af93c7e84af4f02c5f76ee06cff0908c,
identical to both green h3a reports at b31911b4. Focused h3b1 executed
zero cases, 1255 skipped. Broader run crashed in EditorContext.test.cpp:9;
full run crashed in ArchetypeFactory.test.cpp:54 (9 passed, 1 crashed,
1245 skipped, 40 assertions passed). RTC #2 stack around c corrupted.
New EditorContext layout with old EXE is the strong explanation; a
successful clean native rebuild is necessary to rule out residual defects.
Engine 8612/29524 and Game 24/737 passed; archive CRC good, seven reports,
process results 0/1/0. Not a valid h3b1 test result.

Correct the test to use Salix::FileDialogResult; no assertion or production
lifecycle changes. New explicit build_debug.bat regression mode removes
only the three generated Debug test EXEs before configure, then builds all
four consumers in one CMake invocation and verifies expected outputs.
Existing targeted/all build mode unchanged. On failure stop; partial fresh
outputs may exist, but old test EXEs were removed if invalidation completed.
For this ABI-changing recovery, first clean configured Debug targets with
cmake --build build --config Debug --target clean; then use regression mode.
No native execution by assistant, no coverage change, six h3b1 cases retained.

Native h3b1a acceptance at 981dbb98: explicit clean and regression build
successful, exit 0; focused 6/73; broad 479/3248; full Engine 8612/29524,
Editor 1261/9641, Game 24/737 = 9897/39902. Zero failures/skips in full.
Fresh Editor executable digest, no observed stack corruption. ZIP CRC
valid, seven file reports. New build mode accepted for successful path.
