# CRI077e4b — Runtime Realm hierarchy persistence

Base bb0723f3. Full regression evidence recorded in e4a; prior log
lacked its revision/build/focused header. This batch includes e4a
focused regression again before full suites.

Add optional Realm JSON realm_hierarchy version 1, links of uint64
child_id/parent_id pairs. Preserve sibling list order from the
actual parent, plus existing entity and component vector order.
Flat files omit this extension. Old files without it remain flat.
Visibility and hierarchy extensions are independent. Existing
standalone component archives and public world-preserving reparent
behavior are unchanged.

Validate endpoints, exactly one Transform at each endpoint, duplicate
child, self-parent, cycles and max 256 links per ancestry before
attaching. Reject inconsistent or external Entity links and mismatched
Transform parent on save. Restore all deserialized owner links and
cached component pointers before linking; private Entity/Transform
restore methods attach without matrix inversion or decomposition,
preserving local signed TRS. Entity::on_load now builds all its caches
before invoking callbacks; Realm file restore establishes the whole
hierarchy before lifecycle callbacks. Existing on_load callback order
is otherwise unchanged. No change to Camera selection policy.

Five Engine regression cases: hierarchy/visibility/Camera roundtrip
and resave, sibling order, flat and hierarchy-only archives,
malformed/duplicate/cyclic endpoints, external and inconsistent
graph, depth boundary. Native compile and regressions pending.
No claim of hostile-input security, general script lifetime safety,
old-reader forward compatibility, or transactional save. No export
yet. Next: staged runtime artifact and verified authored roundtrip.
