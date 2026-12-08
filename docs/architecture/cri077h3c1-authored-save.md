# CRI077h3c1 — Verified authored Save and Save As backend

Base ed02ecde accepted natively (9900 cases / 40000 assertions). First
save gate, test-only frame requests. No user-facing menu/exit yet.

Workspace saves the active authored manager, not preview or runtime.
Empty destination means save existing source; explicit path means
create-only Save As, retarget same document and ID. Existing YAML
content .realm, .yaml or .yml is supported; new output .yaml/.yml only.
No descriptor update or startup reassignment; previous source stays
untouched on Save As. No change to the draft create-only operation.
Missing source or detected external byte change rejects ordinary save;
Save As to a fresh name recovers edits. Existing paths and reserved
open-document names rejected for Save As. Clean ordinary save is a
no-op, after checking the captured source bytes.

Use existing v1 writer and semantic verification; reject unrepresentable
duplicate component types, invalid graph, metadata/property mismatch.
Explicit raw property tags must survive roundtrip; non-specific YAML tags
and formatting are not treated as stable authoring metadata.
Stage exact bytes privately beside destination, verify readback and
strict parse, recheck destination and expected source immediately before
same-volume Windows move. Existing replacement requires ordinary
single-link, non-read-only non-reparse file. No cross-volume fallback.
Cooperative filesystem assumption: byte comparison and rename are not
an atomic compare-and-swap; concurrent writers/hostile path changes
can race. Replacement does not promise ACL/metadata preservation or
power-loss durability. YAML formatting/comments may change; reserved
metadata canonicalizes. No automatic merge, backup or overwrite of
Save As targets. Existing ordinary filename restrictions apply.

Prepare raw document baseline and immutable manager snapshot before
publication. On success swap captured bytes/source/baseline, install
snapshot and clear derived New/Modified flags. Keep manager and live
preview identity, active document ID and scope. Raw in-memory baseline
reflects the current model, not the normalized emitted node order.
Legacy reflection-based dirty check can remain conservative for unknown
properties; document raw baseline remains authoritative for authoring.
No general snapshot comparison change. Frame save after queued edits
and existing export/draft before switching; same quiescence requirements
as activation. Retarget export source on success. No automatic retry.
Six tests (three workspace and three frame) for save, conflict, missing
source recovery, no-clobber, unsupported duplicates, independent
baselines, no-op, same-frame edits, pending command protection, and
runtime export following Save As with external-conflict rejection.
Expected full 9906 (8612 Engine, 1270 Editor, 24 Game). Native pending.
Next: new document creation and UI/dirty-close guards; review actual
startup compatibility and unresolved legacy snapshot false-dirty cases.

Native acceptance 2026-12-08 at 371acd94: build exit 0, focused 6/150,
broader 249/1866, full Engine 8612/29524, Editor 1270/9889, Game 24/737
= 9906/40150. All processes exit 0, ZIP CRC good, no full-run skips.
