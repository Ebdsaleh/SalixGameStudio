# CRI077h3a — Detached Realm document ownership

Base 0a817694 accepted: targeted 1/13, AssetManager 114/464, two
full runs 9887/39700. Manual Ghost authored draft bytes verified.
This is the first implementation gate of CRI078, not UI integration.

EditorRealmWorkspace owns stable unique document objects; each owns
a separate detached EditorRealmManager and its existing immutable
inspector snapshot. Canonical project root and regular authored files
below canonical Assets/Realms; absolute input only. Existing documents
activate by canonical path or filesystem equivalence, never reload.
Explicit Open validates exact captured binary source bytes via the
shared strict parser (text entry adds bounded traversal, max depth 64,
1M visited nodes, rejects ambiguous nested keys before snapshots).
No extension requirement: authored .realm and .yaml both supported;
runtime envelopes reject. Empty authored world distinct from failure.
Candidate parsing, manager indexing and baseline creation precede
publication; failed open retains previous documents and active ID.

Store original source bytes for later external-change detection.
Independent ordered baseline encodes name, entity and component IDs,
metadata, hierarchy and raw nested YAML without reflection dependency
or shallow node aliases. Length-prefixed fields, no digest collision
assumption; raw map order and YAML tags count conservatively as edits,
UI-only ArchetypeState ignored. Invalid property traversal is dirty.
This is a new document dirty check, not a change to legacy manager
is_dirty or inspector snapshot semantics. Detached edit accessor is
for metadata/properties only, not entity IDs or structural operations.
No existing EditorContext bound yet. No Save/rebase, create/close,
panel/event/gizmo/camera switching, runtime export retargeting, OS
association or descriptor edits. No hostile-filesystem race guarantee;
root/path checks assume cooperative filesystem and existing regular
files. Source bytes are captured once, not proof against concurrent
writers. Inactive documents keep all in-memory changes; no temp saves.

Four new focused tests: separate overlapping-ID documents and nested
YAML snapshot isolation, existing alias and external edits, malformed/
outside/runtime rejection and empty success, ordered raw dirty baseline.
Conditional Windows case-alias check depends on filesystem behavior.
No removed tests or production runtime changes. Expected Engine 8612,
Editor 1255, Game 24, total 9891. Native build and execution pending.
Next h3b: bind active manager and preview only after lifecycle review,
generation-qualified callbacks and safe frame boundary tests.

Native h3a acceptance at b31911b4: all four Debug builds successful,
focused workspace 4/129, broader authoring 245/1825. Two full green
archives, seven report files each and valid CRC, matching executable
hashes: Engine 8612/29524, Editor 1255/9568, Game 24/737, total 9891/39829.
No fresh coverage. MSB8028 and ThemeEditorPanel C4267/C4100 remain.
