# CRI077h2 — Save Realm as Draft menu

File > Save Realm as Draft... opens a nonmodal window with explicit new
filename (.yaml/.yml) and Realm name. Current authored archetypes are the
source, not the disk file or runtime preview. Use the existing session-pinned
project root and h1 create-only verified YAML publisher. All authored
rendering intents are eligible. No additional path or format policy beyond
h1 and filename-only input, nonblank name. A single pending request is
processed after deferred commands, events, maintenance and preview sync;
reject remaining next-frame work, not unsaved edits. No automatic retry.
Success reports exact destination/bytes and any cleanup warning; failure
reports diagnostic. Pending action and dialog reset at entry/exit.
Source, descriptor, selected Realm, immutable snapshot and dirty state
are not modified by the save. Synchronous publication may block UI.
No runtime conversion, automatic draft reopen, startup switch, or original
overwrite. Explicit reopen workflow remains h3.

Four new Editor regressions: actual File menu activation, same-frame
authored edits with session/snapshot preservation and no-clobber, invalid
filename/name/extension and pending-edit recovery on Spatial, and inactive
session/exit rejection. Button activation and manual interaction still
require native acceptance. Expected Engine 8612, Editor 1251, Game 24 =
9887 cases. Native build and regression pending. No fresh coverage,
intermittent Engine incident closure or independent audit closure.

Manual draft artifact acceptance: Ghost_realm.yaml (3050 bytes), name
Ghost Draft, six entities and 17 elements, original source/descriptor
and three PNG hashes match the kit manifest. No manual reopening claim.
