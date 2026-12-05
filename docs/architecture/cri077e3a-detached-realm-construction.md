# CRI077e3a — Detached authored Realm construction

Base 7e4ac561 accepted. Build from the strict e1/e2 input in a new,
isolated Realm using the existing Engine built-in types, no generic
reflection factory or native script execution. Return both document
and Realm on success, neither on failure. Require valid explicit
Planar2D settings. No output file, descriptor modification, active
Editor/RealmManager publication or Realm::on_load.

Entity constructor creates mandatory Transform and BoxCollider.
Assign their authored IDs rather than duplicate them. Create entities
in source order; attach all parent links while transforms are identity
to avoid the existing world-preserving parenting decomposition
altering authored local TRS. Apply typed setters only after links
exist. Built-in add_element invokes initialize as usual (not on_load).
Retain authored names, identities, owner links, visibility, component
properties, signed scale and stable entity order. Mandatory components
retain their existing live ordering (Transform, BoxCollider first);
non-mandatory components follow authored order. The returned document
retains exact source component order, display_order, allows_duplication
and width/height hints; those are not mapped into runtime fields.

Bound parent depth to 256 before linking (recursive Transform world
matrix evaluation). Reject nonfinite composed world matrices and
invalid selected Camera view using the existing planar camera resolver.
Activate the selected Camera through the Realm after construction.
No projection/density/backend mutation or texture load. Sprite path
remains authored project-relative; no source file changes. The
detached Realm path remains Undefined pending staged export.

Five tests cover built-in properties and IDs including uint64, hidden
entity/component, owner and camera selection, exact authored local TRS
with child-first hierarchy and independent world translation expectations,
preflight vs invalid actual Camera orientation, settings/input rejection,
and composed overflow/depth rejection. Existing fixture texture bytes
remain placeholders; no image decode claim. No new Engine changes.

Still required: actual texture decoding and dimension hint checks,
full resolved planar sprite geometry, version-compatible runtime
visibility/hierarchy persistence, semantic reload and staged export.
Do not publish detached candidate as runtime-ready. Native validation
pending: 1216 Editor cases; focused 47 with e1/e2/RealmLoader suites.
No fresh coverage or audit closure.

## Native acceptance — CRI077e3a

5 December 2026 ERIDU Windows x64 Debug, efe11356. Both configurations
and builds succeeded. Focused 47/47 cases, 451/451 assertions, 1169
intentionally filtered. Full Editor 1216/1216 cases, 8592/8592 assertions,
zero failed/skipped. +5 cases, +122 assertions. No fresh coverage or audit closure.
