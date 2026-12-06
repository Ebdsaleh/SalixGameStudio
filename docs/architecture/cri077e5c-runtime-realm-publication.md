# CRI077e5c — Create-only verified runtime Realm publication

Base a3b39870 accepted for continuation: two green native full runs,
9846/38629, exact build provenance incomplete. The owner requested
continuation. Conservative implementation policy: explicit absolute
destination, existing canonical parent equal to or below the project's
Assets/Realms, normal unused ASCII filename (initial alphanumeric,
then alphanumeric/space/underscore/hyphen/dot; no trailing dot/space,
DOS devices or ADS syntax). Reject dot segments, occupied names,
inaccessible parents, paths outside the canonical tree. No directory
creation except exclusive private staging. No mandatory file extension.

Reuse the e5b worker, not a separate write or a second authored read.
Stage in a uniquely reserved child of the final parent; complete native
asset verification, serialization, independent reload and comparison.
After reload and its cache are destroyed, move the exact verified file
using MoveFileExW with flags zero: no replacement and no cross-volume
copy fallback. Existing destinations, including a competitor appearing
during verification, must survive untouched. The Windows move is the
commit point. The operation never truncates a final filename. Prior
validation-only entry points retain their stage-discard semantics.

Publication result distinguishes published/bytes_written/error from
cleanup_warning. Before commit, errors report false/zero and clean
only the owned archive and empty staging directory. After commit, a
nonempty staging directory is a cleanup warning with published=true;
never pretend the published file was not created, never roll it back
or recursively delete unrelated files. No guarantee of power-loss
durability, hostile filesystem race resistance or texture-byte
identity. Narrow existing string-path IO limitations remain. No
replacement policy, descriptor edit, authored save, session activation,
launch integration, new format or renderer virtual. The serialized
Realm path field is unchanged. Existing runtime reader uses the
explicit supplied file path; no public extension decision.

Five Editor probe cases: exact staged byte publication and independent
runtime load, invalid/occupied destinations, reload failure/dimension
mismatch/recovery, competing destination on second decode, and
post-commit cleanup warning with unrelated file retained. One native
OpenGL case exercises publish/corrupt/recover without replacing prior
artifact. Expected Engine 8598, Editor 1234, Game 20; native tests
pending. No disk-full or hostile junction race injection. No timer
changes. Next runtime launch integration and disposable Ghost Test.

## Native acceptance — CRI077e5c

Owner-native Windows Debug full regression capture (8762 lines): Engine
8598/29247, Editor 1234/8997, Game 20/549; total 9852/38793, all
passed, zero failed/skipped. +6 cases and +164 assertions. Additional
native Ghost.bmp dual decode/corrupt/recover sequence observed. Exact
local revision/build and focused-run headers absent; accepted for
continuation with that limitation. No fresh coverage or audit closure.
