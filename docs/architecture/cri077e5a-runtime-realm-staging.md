# CRI077e5a — Private runtime Realm staging

Base a1fa8f84. Owner-native focused 525/2548 and full 9837/38435
green, repeated full counts unchanged; owner believes rebuild
succeeded but original build transcript is unavailable. Accepted
for continuation, not independently pinned build provenance.

This bounded gate adds a synchronous validation-only staging API.
Reuse the strict reader, detached builder and exact e3b asset
verification on the same candidate (no second input read).
Require an existing absolute staging parent, create a uniquely
reserved child directory and serialize through Realm::save_to_file
only into that child. Report nonzero on-disk byte count on success,
zero and diagnostic on failure. Remove the candidate archive and
its empty directory before returning; report cleanup failure, and
make a best-effort retry on unwinding. Never recursively delete
unrelated content or reuse a pre-existing directory. No destination
artifact path, no retained/published archive, no change to authored
source, descriptor, prior runtime artifacts, current project or CWD.
A killed process or filesystem cleanup denial can leave staging
debris. This is not a race-proof sandbox or a durability guarantee.

Finish JSON archive destruction and check stream close before
Realm::save_to_file returns true. This does not make the general
writer transactional. No renderer virtuals, new archive schema,
public filename extension policy, or runtime path-field policy.
The staging filename is internal; the builder's existing Realm
path field is unchanged. No generic lifecycle, scripts or draw.
Renderer ownership and native context requirements remain e3b's.

Four new Editor cases: nonempty staging and repeated cleanup with
source/descriptor/prior artifact/unrelated-directory sentinels;
invalid staging parents; failed preflight/texture/hint and recovery;
native OpenGL BMP decode/corrupt/recover through staging. No
deterministic disk-full or cleanup-denial injection in this batch.
No semantic equivalence claim from a nonempty archive.

Next e5b: reload the staged file through the supported runtime
reader while isolated assets/context remain valid and compare
semantics; e5c: explicit safe publication policy. No launcher/UI
integration or Ghost Test yet. Native build and regression pending.
Expected Editor 1225 cases (+4); focused aggregate to be measured.
No fresh coverage or audit closure.

## Native acceptance — CRI077e5a

ERIDU Windows x64 Debug output (owner supplied, 8769 lines) reports
Engine 8596/29223, Editor 1225/8756, Game 20/549, all passed,
zero failures/skips; total 9841/38528. +4 cases and +93 assertions.
Two native Ghost.bmp decode/corrupt/recover sequences observed.
Exact local revision, build and focused-run headers missing from log;
counts match a14e6a1. Accepted for continued development with this
provenance limitation, not a fresh coverage or audit closure claim.
