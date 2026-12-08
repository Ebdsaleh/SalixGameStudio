# CRI077h3d2 — Guard application exit

Base 11398bf3 native green 9915/40463. SDL_QUIT translates to
WindowCloseEvent; ApplicationEventListener calls Engine::is_running(false).
Add nonvirtual Engine::defer_shutdown_requests() returning a main-thread
shared boolean request lease; Engine retains weak ownership. While running
with lease held, stop requests set the flag and return true, not false.
No callback from Engine into an unloaded Editor module, no new virtual
interface or shared public layout change. Normal launcher/game behavior
without a lease unchanged. Reject state replacement while lease held
rather than silently destroy a live session. Project-switch workflow is
not implemented. Explicit shutdown/destructor and forced process termination
remain teardown, not cancellable user requests.

Editor acquires lease after successful entry, releases on exit/reentry
or authorized end-of-frame exit. File Exit sets the same request flag.
Resolve after commands/events/maintenance/preview/save/open; wait while
pending edits or active widget/popup/drag/gizmo. Clean verified session
can stop; dirty or source changed/missing opens modal with document IDs
and names. Cancel clears request; Discard requires explicit choice,
rechecks current affected document list and quiescence; Save All uses
verified existing-source worker, partial successes retained, failed or
untitled documents keep session running. No silent filenames or overwrite.
Legacy/recovery workspace unavailable prompts conservatively; Save All
disabled, cancel and save draft or explicit discard. Release lease and
expire callback scope only after authorization; Engine owns teardown.
The modal is implemented, but native click interaction and OS delivery
require manual verification. No new Realm File menu yet. Unsaved first
save via Save As remains test-only until next UI gate; cancel leaves
documents intact. No generic project switch, power-loss or forced-kill
protection. Existing Engine lifecycle/shutdown order remains separate.

One Engine case and four Editor cases (including external-source conflict), existing two clean-exit tests
updated to verify deferred frame completion instead of immediate stop.
Expected full 9920 (8613 Engine,1283 Editor,24 Game). Native pending.

Native acceptance 2026-12-08 at 37810c17: build exit 0; Engine focus
161/540; Editor focus 4/65, broader 108/1236; full Engine 8613/29536,
Editor 1283/10270, Game 24/737 = 9920/40543, all exits 0, no full-run skips.
Owner completed all eight manual Ghost exit checks; screenshots show native
modal and retained Ghosty Entity. Saved bytes not independently supplied.
