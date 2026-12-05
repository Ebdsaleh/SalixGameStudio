# CRI077e4a — Runtime Realm visibility persistence

Base 66b9c515 accepted. First persistence slice: optional Realm-level
JSON extension realm_visibility, version 1, hidden_entities (entity
uint64 IDs), hidden_elements (owner_id and element_id uint64 pairs).
Only written for nondefault visibility; old JSON files without the
extension retain existing visible defaults. Standalone Entity,
Element, binary archives and existing polymorphic payloads unchanged.
Earlier readers may ignore this new metadata; forward compatibility
with an old executable is not guaranteed.

Validate all sparse references against the Realm before applying
visibility, prior to Realm::on_load. Reject unknown version, malformed
present metadata, duplicate records, missing/zero/ambiguous identities.
Hidden components are limited to exact Transform, BoxCollider, Camera,
Sprite2D types because native script payloads do not yet guarantee
identity persistence. Hidden owner and hidden element flags are
independent, no inherited visibility semantics. No hierarchy change
or conversion export yet. Cereal remains the existing runtime reader;
not a general untrusted artifact parser or security boundary.
Direct save_to_file is still nontransactional (may truncate a target
on serialization failure). Staged export will use a separate candidate
file, not overwrite authored sources.

Four Engine regressions cover independent flags, 64-bit IDs, owner
and Camera selection restoration, resave, legacy layout/defaults,
malformed/version/duplicate/missing metadata and ambiguous save.
Native Engine and Editor regressions pending. No fresh coverage or
audit closure. Next slice: local-preserving runtime hierarchy restore
before lifecycle callbacks; then staged export and verified reload.

## Native regression evidence — CRI077e4a

Submitted console tail: full Engine 8591/8591 cases, 28892/28892 assertions;
Editor 1221/1221, 8663/8663; Game 20/20, 549/549. All zero failed/skipped.
Total 9832 cases and 38104 assertions. Engine count is consistent with
+4 cases over the previous 8587. The submitted console starts mid-run:
no local commit pin, build summaries or focused-run summary included.
Full-suite success recorded; commit-specific acceptance remains provisional
until focused evidence and revision are supplied. No fresh coverage.
