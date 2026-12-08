# CRI078a1 — Verified configuration save prerequisite

Accepted base 76f5c402 (9937/40993, manual 9/9).
Owner contract supersedes earlier proposals: Save Project coordinates
project configuration AND all dirty open project Realms. Save Realm
active only; Save All Realms all dirty open documents; Save Workspace
session references only; layout independent; automatic workspace
restoration optional Editor preference; disaster recovery deferred.
No change to runtime starting Realm merely from editor activation.
No new command exposure until full coordinated behavior exists.

Existing EditorRealmWorkspace::save_all(destinations) already handles
all document managers without activation, including inactive unnamed
documents given per-ID create-only Save As paths. Reuse it rather than
duplicate serialization, conflict handling or baseline rebasing. Existing
Save As form currently pins active ID; next checkpoint adapt shared form
validation and collect destinations for unnamed documents by ID, without
preview switching. Cancel/failure reports incomplete; keep dirty work.
Coordinate configuration publication after Realm reports succeed; no
global atomicity or rollback of successful files. Report config failure
separately; retry uses updated successful baselines. Do not invoke
workspace/layout persistence from Save Project. Future Save All and Exit
project configuration coordination requires explicit design/testing.

This first gate implements exact-byte snapshot read (including Editor
selection preflight), typed configuration validation, conflict checking,
no-op for identical typed state, verified V1 YAML publication via private
same-volume stage and replacement, then baseline update. Existing
readers retain signatures and semantics. Derived location fields match
target; no retarget/implicit project creation. Changed JSON, legacy
aliases and unmodeled YAML fields or explicit tags reject rather than
silently drop data; unchanged supported descriptors preserve original
bytes. Changed canonical YAML normalizes formatting/comments and omits
historical derived location keys. No version-2 schema migration, no
runtime activation, no Realm/workspace/layout write. Lexical descriptor
validation does not prove referenced runtime files or build readiness.
Single-link regular non-reparse destination; cooperative filesystem,
not atomic compare-and-swap or power-loss durability. Ancestor races,
ACL preservation and concurrent writer locking not guaranteed.
Three Engine tests; expected 9940 cases (8620/1296/24). Native pending.
Next bind exact startup snapshot to EditorState and integrate Save Project
at quiescent frame boundary, named/unnamed destination handling and
complete/incomplete reporting. No new virtuals or public data layout.

Native acceptance 2026-12-08 at 0c2e01bf: build exit 0; focused 3/65,
broader 293/1027; full Engine 8620/29671, Editor 1296/10650,
Game 24/737 = 9940/41058, all exits 0, zero full failed/skipped.
