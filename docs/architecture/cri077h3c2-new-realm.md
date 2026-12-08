# CRI077h3c2 — Unsaved Realm document creation

Base 371acd94 accepted natively (9906 cases / 40150 assertions).
New creates an empty authored document with an independent manager and
snapshot, session-local monotonic ID, explicit name, no saved source or
captured bytes, and dirty status even before any Entity is added.
Duplicate display names are allowed; IDs distinguish documents.
Name must be nonblank, <=255 bytes, with no ASCII control characters;
this is not a filename or a final Unicode policy. No default camera,
placeholder file, project descriptor change or runtime artifact.
Use create_new detached or create_new_bound via existing quiescent
frame activation and staged preview. Same built-in preview restrictions
as h3b2. New/open/activate requests are mutually exclusive (first pending
request wins). Invalid input or pending work leaves current activation
intact. Existing earlier save/export/draft actions still refer to
the outgoing frame. Untitled documents can reactivate by ID without disk.

First Save requires Save As, create-only verified publication from h3c1.
A successful first save retargets the same ID and clears its dirty state,
without reloading or replacing manager/preview. No source comparison
for a nonexistent source. Runtime export rejects unsaved documents.
Opening a newly saved path reuses the original record. New documents
do not participate in saved path alias comparisons. Monotonic IDs
prepare for later close; no close API yet. Same filesystem and writer
limitations as h3c1. No UI exposure until dirty-close/exit safeguards.

Four new cases: two workspace, two Editor frame integration. Empty
first Save As, duplicate names, invalid name/ID preservation, pending
commands, live World Tree add/rename, source/descriptor preservation,
switch/restore, independent strict reopen of first-saved empty and edited
Realms, and export rejection. Expected full 9910 cases
(8612 Engine, 1274 Editor, 24 Game); assertions pending native run.
Next: Save All + close/exit protection and real File menu integration.

Native acceptance at 718ae515, 2026-12-08: build exit 0, focused 4/158,
broader 356/2623, full Engine 8612/29524, Editor 1274/10047, Game 24/737
= 9910/40308; all processes exit 0, ZIP CRC valid, no full-run skips.
