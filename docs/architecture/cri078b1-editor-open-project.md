# CRI078b1 — Open another project from the Editor

Owner prioritizes File > Open Project over further settings work.
Accepted base 6ae8bce3 (9946/41221, manual 7/7).

Use an Editor-owned registry dialog with the last validated project
directory (current root fallback). One-shot weak callback lifetime;
cancel or Escape has no project effect. Selection is deferred until
the ordinary end-of-frame worker, and preflight uses the same
descriptor/starting-Realm reader as Launcher. Same descriptor is
rejected as already open; no reload or duplicate session.

Reuse Close Project's exact retained Realm edit consent, queue
guards, per-document Save All and post-presentation resource teardown.
The confirmation names the destination and uses Save All and Open,
Discard and Open, or Cancel. Unnamed or conflicting Realm saves block
the transition; cancel then resolve using the existing Save As flow.
Successful saves stay saved. No independent unsaved configuration
discard: compare typed config against captured bytes and require
explicit Save Project first if changed. This is switch-specific,
not the eventual full configuration dirty/exit policy.

Engine queues a fresh Launcher with one optional descriptor target
and revalidates before teardown. After the authorized post-render
return clears selection/root and detaches old resources, the Launcher
consumes that target once and runs its existing checked Editor selection
without another click. Failed preflight after closure leaves Launcher
interactive; no automatic retry. Ordinary Close Project unchanged.
This does not solve general Engine startup readiness or rollback after
old session teardown. Descriptor preflight checks authored shape, not
all Entity semantics or preview readiness. No hostile/concurrent race
guarantee. No new virtual API. No New Project UI, format, workspace
preference, layout or recovery changes.

Three new Editor cases: real File menu and picker callback cancellation/
invalid/same-file protection; dirty configuration blocking; native
OpenGL Engine-owned switch with cancel, partial Save All, late target
removal, retry, explicit discard, successful Save All and Open, and
workspace restoration. One new Engine case checks one-shot continuation
and rejected-target recovery via the ordinary Launcher button.
Native file picker mouse input requires owner validation; no Windows
execution here. Expected full 9950 (8623 Engine,1303 Editor,24 Game).
Stop on RED.
