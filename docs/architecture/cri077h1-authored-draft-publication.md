# CRI077h1 — Create-only authored draft writer

Base aacab4c4 accepted, full green rerun 9880/39549; first Engine
run one unidentified failure, reliability issue remains open.
Owner confirms all seven New Project manual checks.

First backend stage of Save Realm as Draft. New Editor API
publish_authored_realm_draft takes const live archetype vector,
explicit Realm name, absolute project root and unused .yaml/.yml
destination below Assets/Realms. Reuse same-parent exclusive staging
and Windows no-replace publication guard used for runtime exports.
Write YAML v1, strict structural reparse, verify metadata, vector and
component order, parent links, inverse child membership and nested
property values before publishing exact bytes. Entity/component typed
metadata wins over raw historical copies. Parent links plus entity
traversal define sibling order; live inverse cache order not serialized.
Unknown component properties are preserved structurally; no runtime
validation or asset/script load. Multiple components of same type
on one entity rejected rather than silently lost by v1 mapping.
Invalid IDs, cycles, missing parents, owner mismatch, duplicate keys,
inconsistent child membership and excessive property depth/count
reject. Empty world allowed. No promise of preserving comments,
formatting, explicit YAML tags or aliases, or of runtime eligibility.
Forgiving preview reader now restores display_order metadata and
removes component display_order from raw properties as strict reader does.
No descriptor change, dirty reset, snapshot replacement, original
source overwrite, startup selection change or new virtual interface.
No menu or draft reopening selection UI yet; next h2/h3 gate.
Three Editor regressions: edited manager state roundtrip and source/
snapshot preservation, rejection/recovery, empty/no-clobber/outside.
Expected Engine8612 Editor1247 Game24 = 9883. Native validation pending.
Manual SDL Ghost and OS resize/input, native readiness/lifetime and
trust, timer reliability, MSB8028, framebuffer churn and coverage remain.

Native h1 acceptance at 8bee2aef: focused Editor 158/1206; full green
9883/39626. Intermittent Engine failure remained unidentified, not closed.
