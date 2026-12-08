# CRI077h3d4b — Authorized post-frame return to Launcher

Base 3608d13c native green 9926/40756. Separate Engine-only transition
mechanism before exposing Editor Close Project. Editor input defect
reported by owner: F2 rename did not work; context actions believed
working. Other keys unverified; defer separate input routing review.
Do not infer failure of all shortcuts or regress earlier manual Save.

Engine nonvirtual request_return_to_launcher(authorization) requires
active Editor mode, running initialized state/services, no active
runtime Project, empty event queue, exact live shutdown lease with
true request flag, no previously queued Launcher. Allocate fresh
Launcher before accepting. Engine owns pending state and weak token.
Direct switch remains blocked while either lease or request exists.
Engine::run uses present_frame (render main and platform windows,
then finish_return_to_launcher) so no deletion inside Editor update or
while ImGui draw data still references outgoing targets. Recheck
same lease, flag, mode, services, runtime ownership and queue at
commit. Revocation/cancel/late event drops queued request; no state
change. Before teardown restore the main OpenGL context (platform windows may
change it); failure cancels the queued return. On commit invoke
outgoing on_exit with old InitContext and
services alive, destroy old state, release Engine lease, restore dummy
camera, clear descriptor/directory/runtime selection and global root,
then enter fresh Launcher using same renderer and GUI services.
No CWD mutation or source writes; no cache flush; no project DLL
load/unload or direct Game transition changes. Exception after teardown
starts stops Engine; not transactional rollback/readiness guarantee.
No broad shutdown-order rewrite. Pending Launcher cancelled on explicit
shutdown. Main-thread cooperative API; Editor still responsible for
document decisions and no late authored work; no public menu yet.

Three new Engine tests: uninitialized request rejected, native GUI-less
OpenGL Engine tests exact lease/duplicate/direct switch checks, real
presentation then launcher/selection/camera restoration, cancellation
and stale lease/late event rejection. Synthetic lease in GUI-less
guarded Editor does not establish actual document or native UI
transition. Test-only method runs same presentation worker as run.
Expected 9929 cases (8617 Engine,1288 Editor,24 Game).
Next implement verified Editor Close Project routing with complete
authored consent, active dialog guards, Save All/Discard/Cancel,
and retry/review when late events invalidate the queued return.
Then native two-project workflow. Existing F2 input defect is deferred
as owner requested. No new coverage, audit closure or release claim.

Native acceptance 2026-12-08 at dbfe2da3: build exit 0; focused
3/45, broader Engine 427/1367, Editor 95/864; full Engine 8617/29605,
Editor 1288/10459, Game 24/737, total 9929/40801, all exits 0, zero
failed/skipped. GUI-less native transition accepted in its stated scope.
