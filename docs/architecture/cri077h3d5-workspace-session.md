# CRI077h3d5 — Remember the saved Realm workspace

Base 91af037d accepted natively 9934/40928; owner manual 11/11.
Owner requests restore last open Realms and active Realm on project
reopen after save/close/exit, and native Realm filename families.
Prioritize workspace persistence separately from format/extension policy.

Per-descriptor sibling <descriptor>.editor-workspace (version 1),
private Editor preference separate from runtime startup and authored
file content. Ordered project Assets/Realms-relative quoted paths and
active index, bounded 128 entries / 1 MiB. No document IDs, live
pointers or unsaved model bytes. Clean close and successful Save All
persist saved list. Explicit discard remembers only sources still
matching captured saved bytes, including saved dirty models whose edits
are discarded; unnamed, missing or externally changed sources excluded.
If active excluded choose first retained; empty list falls back to
declared startup. Cancel and rejected/late-aborted return do not write.
Normal authorized Exit writes before stop; project Close writes only
at committed on_exit after presentation. Same-volume private staging,
exact readback, ordinary single-link non-reparse destination, no
descriptor or Realm writes. Omitted paths and preference failures logged; does not undo
successful authored saves or block an authorized close. No durable
power-loss or concurrent writer guarantees.

Startup retains existing strict startup binding gate. Build independent
detached workspace from saved paths before first preview rebuild. Reject
malformed schema/dot segments/absolute paths, skip missing/invalid and
duplicate paths via existing strict loader/canonical containment, skip
unsupported preview component/ID range, fallback to first valid if
active unavailable. If none remain or malformed preference, retain
verified startup model. Stage active live preview using the same worker
as normal activation before transferring the manager; a stage exception
retains the startup model. Expire startup scope, reserve IDs, bind the
staged preview and camera, update export source; no redundant rebuild. Startup descriptor unchanged; startup may be absent
from restored list if user closed it. Legacy Assets/Scenes remains
recovery-only; do not migrate automatically. No autosave/crash recovery
or open unsaved document persistence. Preference is per project descriptor,
not personal per-user; path encoding follows existing narrow path API.

Three new Editor frame cases: saved list/order/active and restart
preview, cancel/discard/unnamed and closed startup, malformed and
missing-file fallback. Existing native two-project case adds preference
checks for aborted and committed returns. Expected 9937 (8617/1296/24).

## Next format gate (owner request)

Accept .realm/.rlm and .realmy/.rlmy as Salix families, retain plain
.yaml/.yml. Proposed distinction: .realmy/.rlmy native authored YAML
with Salix version/header and stable document GUID, plain YAML without
additional Salix envelope metadata (keep structural Entity/Element IDs).
Existing .realm authored YAML is legacy and must remain readable and
saveable; .realm/.rlm native runtime encoding policy needs review of
current cereal JSON/binary serializers, avoid relabeling incompatible
bytes or implicit conversion. New authored default .realmy; Save As
explicit aliases, case-insensitive suffix policy and content validation.
Define GUID persistence/Save As identity and compatibility before
changing strict parser, writer, descriptor scaffold, runtime selection,
Open/Draft UI and external association. No blanket YAML association.
No format code changes in h3d5. Guarded in-Editor New/Open Project,
external Realm launch and F2 remain upcoming. Native validation pending.

Native acceptance at 76f5c402: build exit 0; focused 3/61, broader 108/1210;
full Engine 8617/29606, Editor 1296/10650, Game 24/737 = 9937/40993,
zero failed/skipped. Owner manual 9/9. Automatic workspace restoration
will become optional, separate from explicit Save Project.
