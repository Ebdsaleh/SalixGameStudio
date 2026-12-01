# CRI065 — Transactional GameState startup and project-root lifetime

GameState now constructs a pending project-root lease and pending
ProjectManager locally, publishing them only after Realm instantiation.
Failure returns or exception unwinding destroy the pending project before
restoring the previous global asset root. Normal exit explicitly shuts
down the manager; the local destruction order also restores the root if
shutdown throws. Destruction without exit still releases owned objects
and the root. A new enter releases the prior session before validating
the new launch request; an invalid reentry leaves the state inactive.

The global root lease is a compatibility mechanism for one active
session at a time, not a solution for concurrent sessions or unrelated
writers to the global. No Engine API or production source changed.
Engine-owned AssetManager caches are not rolled back or destroyed.
The current ProjectManager destructor destroys its owned project/Realm
objects; full script shutdown, module unloading, callback teardown and
startup-result propagation remain separate work. The existing ignored
native plugin failure means Realm instantiation still does not certify
complete session readiness. No changes to scripting or Python support.

Two new Game tests use the existing renderer mock and serialized
Sprite2D entities. The second texture request throws a standard or
non-standard exception after the first texture loads; tests check both
diagnostics, no committed renderable session, restored root and unchanged
authored files. Successful instantiation renders both mock sprites and
checks explicit exit, invalid reentry and destruction. The previous
malformed-descriptor test now asserts root restoration, retaining proof
of selected descriptor loading through its diagnostic.

Native validation pending. Expected 14 Game cases, including subcases.
No existing tests deleted, no coverage filters changed. Denominator
may change; report exact counts and do not treat removed lines as gains.

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Game && salix configure && build_debug.bat Game_tests && salix test nobuild && salix coverage nobuild
```
