# CRI077h3d4a — Explicit session detachment before project switching

Base e314d93a accepted native 9924/40701 and previous manual 15/15.
Review of Engine::switch_state, run, shutdown, Editor entry/exit,
EventManager and Launcher dialogs identified a prerequisite: current
Editor exit leaves four panel subscriptions plus state subscription,
renderer camera borrow and current offscreen targets. Launcher dialog
registry retains callbacks capturing old Pimpl. Direct in-frame state
replacement can also destroy an executing state or draw data resources.

This gate fixes explicit Editor on_exit while services are live:
idempotent session-exited flag; expire edit scope and reset interactions;
unsubscribe state and World Tree, Mirror, Designer and Portal;
detach renderer camera; explicitly delete and zero current two targets.
No post-exit update/render/event dispatch through old state. Retain model
and panels until state destruction (existing inspection contract).
Reject reuse of same initialized EditorState instance; Engine constructs
a fresh instance. No destructor dereference of borrowed services.
Launcher callbacks capture weak per-entry lifetime; exit/destructor
expire, entry renews and registers/rebinds existing dialog callbacks.
No new virtuals or public data layout changes; two nonvirtual panel APIs.

Two new cases: Engine retained callbacks after exit/destruction and
fresh Launcher using same registered dialogs; Editor explicit detach,
target releases, idempotent exit and fresh state using same services,
old Mirror selection stays invalid. Expected 9926 cases
(8614 Engine,1288 Editor,24 Game). Native compile and regression pending.

Not yet a project transition: no new File commands, no shutdown-order
rewrite, no direct transition inside Editor update, no claim of complete
session readiness or all module lifetimes. Next gate should schedule
authorized return to Launcher only after frame presentation (not within
Editor update), preserve unsaved documents on cancel/failure, review
dialog activity, global asset root and project selection handoff, and
ensure old state is actually destroyed before new entry. Direct Engine
shutdown currently destroys services before state and does not call
on_exit; this explicit live-service cleanup must not be called there
without correcting teardown order. Existing cached textures remain in
Engine's absolute-key cache; no cache flush or trust policy change.
Existing session exit consent list vs exact authored stamp remains open.
No fresh coverage, release or audit closure.

Native acceptance 2026-12-08 at 3608d13c: regression build exit 0,
Launcher focus 1/24, Editor focus 1/31; broader Engine 62/197,
Editor 271/1964; full Engine 8614/29560, Editor 1288/10459,
Game 24/737 = 9926/40756, all exits 0, no full skips. Native GPU
session transition still not exercised.
