# CRI077h3d1 — Save All and document-close backend

Base 718ae515 native green (9910/40308). Split session protection into
document operations first, then application exit/OS close routing and UI.
No new user-facing menu items or changes to quit behavior this gate.

Refactor save_active into a per-document worker; inactive authored
managers remain detached, never activate merely to save. Save All in
opening order reports each ID as Saved, Unchanged or Failed plus error
and cleanup warning. No rollback across files; successes stay saved.
Unknown or empty destination map entries reject before publication.
Optional explicit paths support first save or recovery Save As without
clobber; no generated filenames. Without a destination, untitled
documents report requires Save As and other documents continue.
Clean documents still check their original captured source. All existing
verified publication, conflict and cooperative filesystem limits remain.

Document close requires explicit discard permission if dirty OR saved
source differs/missing, even if model is clean. No file deletions.
Detached workspace may close last document; bound workspace must retain
one until exit lifecycle is implemented. Active close stages replacement
using existing activation preparation, chooses first remaining in opening
order, transfers manager then removes old record. Inactive close does
not activate or renew scope. IDs monotonic, never reused within session.
Pointers returned by documents() are borrowed until close/destruction.
Discard boolean is a backend authorization, not an implemented UI prompt;
future UI must tie it to current document ID and current edits.

Frame hooks use existing queue/interaction checks. Save All uses saved
destinations only at frame level; ordinary Save As or future explicit
destination collection needed for untitled/conflicting docs. Save All
does not switch preview, clears only successfully saved document
baselines. Close uses same staging/selection reset as activation; last
bound close rejects even with discard. Requests mutually exclusive with
open/new/activate; existing queued save/export/draft run first.
Five new tests: two detached workspace and three frame; partial save
and explicit recovery, stale destination rejection, clean source conflict,
dirty close, last-bound restriction, ID monotonicity, inactive close,
pending work and active replacement isolation. Expected full 9915
(8612 Engine, 1279 Editor, 24 Game). Native validation pending.
No application exit protection or OS close interception, no File menu
or project switch exposure yet. Next gate must address actual Engine
close event path, avoid silent on_exit discard and account for legacy
startup without bound workspace. No custom preview lifecycle expansion,
fresh coverage, audit closure or release claim.

Native acceptance 2026-12-08 at 11398bf3: build exit 0; focused 5/155;
broader 361/2778; full Engine 8612/29524, Editor 1279/10202, Game 24/737
= 9915/40463. All processes exit 0, ZIP CRC good, zero full-run skips.
