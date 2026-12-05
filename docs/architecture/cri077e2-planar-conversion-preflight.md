# CRI077e2 — Built-in planar conversion semantic preflight

Base af74e9e3 accepted. Add read_planar_realm_for_conversion, composing
the strict structural reader and bounded built-in property preflight
for explicit planar conversion. No changes to preview loader, Engine,
reflection factories, runtime dispatch or serialization.

Initial profile: Transform, BoxCollider, Sprite2D, Camera only. Require
explicit mandatory Transform/BoxCollider IDs for every entity and one
visible selected orthographic Camera; non-selected Cameras may be
perspective. No implicit IDs or active selection. Reject unknown
component/property names rather than invoking native factories or
discarding fields. Exact tuple keys and finite float values, nonzero
signed scale, positive collider size, normalized pivot/tint, strict
boolean/int parsing, camera range checks using current defaults.
Projection names match current enum-class authoring contract.
Legacy Transform.parent_id=0 is a placeholder; nonzero unsupported.
Sprite width/height are derived hints, positive integers if present,
retained for later decoded texture dimension verification.

Texture references must use forward-slash project-relative paths
starting Assets, with no traversal, drive/stream colon, NUL,
dot/space-ending segments or rooted syntax. Require existing absolute
project root and canonical regular file below its Assets directory.
This is metadata preflight, not texture decode, OS-level secure file
opening, race-proof containment or native artifact trust. Tests use
placeholder file bytes intentionally. Hidden sprites also require a
valid reference. Case-sensitive component/path policy is conservative.
No source mutation, generated output, asset decoding or live objects.

Still needed: live construction preserving local TRS/hierarchy and
camera basis, texture decode/hint validation, full planar resolver,
stable order and identity roundtrip. Element::serialize also omits
visibility_flag (in addition to e1 Entity hierarchy/visibility gap).
No claim of persistence or readiness. Authoring display_order and
allows_duplication are retained in input, not yet runtime mapped.
Initial profile intentionally rejects general-purpose/custom scripts
and multi-instance element maps. No final schema migration.
Five new cases; full Editor expected 1211; focused e1/e2 and all
RealmLoader suites expected 42. No fresh coverage or audit closure.

## Native acceptance — CRI077e2

5 December 2026 ERIDU Windows x64 Debug, 7e4ac561. Both configurations
and builds succeeded. Focused 42/42 cases, 329/329 assertions, 1169
intentionally filtered. Full Editor 1211/1211 cases, 8470/8470 assertions,
zero failed/skipped. +5 cases, +116 assertions. Separate configure log
is the earlier 18:17 run. No fresh coverage or audit closure.
