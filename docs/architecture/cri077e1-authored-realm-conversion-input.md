# CRI077e1 — Strict authored Realm conversion input

Base b638a6fb accepted. YAML-first authored data and explicit runtime
conversion follow the approved CRI077 policy. Do not confuse Editor
preview success with lossless runtime export.

## Pinned findings

- RealmLoader deliberately skips invalid records, repairs self-parent
  links and defaults malformed parents; EditorRealmManager repairs
  cycles. Existing recovery behavior is tested and remains unchanged.
- RealmLoader currently ignores entity visibility and display order;
  element visibility exists in raw property YAML but not archetype
  metadata. Export must not silently discard authored data.
- ArchetypeInstantiator skips unknown factories and failed property
  conversions, invokes component load before hierarchy linking, and
  uses Entity::set_parent (Transform preserves world pose). This is
  unsuitable as an unchecked conversion operation.
- Entity::serialize currently archives name, ID, elements, not entity
  parent relationship or visibility. Realm::serialize includes camera
  ID, but that does not establish lossless hierarchy roundtrip.
- Actual supported lower-case authored schema in Sandbox default_realm.yaml
  has RealmFileVersion 1.0, Settings.name, Entities and element maps.
  Historical upper-case Default_Scene.YAML is not that schema.

## First bounded gate

Add a separate structural reader in existing Editor RealmLoader module,
returning either a complete document or diagnostic. No live objects or
native modules are constructed. Parse exactly one YAML document, version
1.0 or unspecified historical lower-case shape, optional Settings.name.
Reject unsupported root/entity fields, duplicate structural keys and
duplicate element type keys (ambiguous YAML map); ordered multi-instance
component schema remains a later compatibility decision. Keep source
order, decimal uint64 identities (separate entity and element domains),
metadata, raw property YAML, owner IDs, parent and inverse child links.
Reject missing parents, cycles, invalid/duplicate identities, malformed
metadata and multiple explicitly active Cameras; no automatic default
camera selection. Valid empty input distinct from failure. Unknown
component types/properties remain present for later semantic validation;
structural acceptance is NOT permission to instantiate/export. Nested
property schemas, aliases, resource limits and asset trust are not
validated by this gate. Legacy recovery loader remains unchanged.
Five new Editor cases exercise these contracts.

## Subsequent gates before actual export

1. Strict built-in semantic/property preflight, no unknown factory
   execution, explicit component support and asset path policy.
2. Prove authored local TRS, hierarchy, stable IDs/order/visibility and
   selected Camera are reproduced; fix runtime persistence compatibly
   before claiming hierarchy/visibility roundtrip. Separate construction
   from script/asset lifecycle as appropriate.
3. Write a distinct staged runtime artifact, verify reload and semantic
   equivalence, publish only after success; never overwrite authored
   YAML, silently change descriptor or publish a partial artifact.
4. Ghost Test with actual authoring and both runtime backends.
   Save Realm as Draft and native module trust remain separate.

No conversion output, new schema migration, Editor menu or runtime
dispatch changes here. Native validation pending. Expected full Editor
1206 cases; focused CRI077e1 5 plus existing RealmLoader suites.
No fresh coverage or audit closure.

## Native acceptance — CRI077e1

5 December 2026 ERIDU Windows x64 Debug, af74e9e3. Both configurations
and builds succeeded. Focused 37/37 cases, 213/213 assertions, 1169
intentionally filtered. Full Editor 1206/1206 cases, 8354/8354 assertions,
zero failed/skipped. +5 cases, +98 assertions. Separate configure log
is the earlier 18:17 run. No fresh coverage or audit closure.
