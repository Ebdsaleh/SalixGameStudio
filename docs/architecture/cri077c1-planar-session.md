# CRI077c1 — Reversible planar window session

Base 15bfe7b7 native CRI077p2b accepted. First part of normal runtime
rendering integration: establish a reversible, exclusive session
boundary before wiring GameState dispatch. No new virtual interfaces,
renderer object layout or project schema changes. Concrete SDL Pimpl
stores former logical size and raw viewport. Acquire only with live
window target, no clip and no non-unit raw scale. Nested SDL acquisition
rejects. Ordinary logical mode assumed SDL-managed, not arbitrary
custom scaled viewport. Disable logical size, set unit scale and
full viewport. Failed native setup attempts release/rollback;
failure is logged, caller must not assume restoration.

On release restore prior SDL logical dimensions (SDL recomputes
scale/viewport) or unscaled raw viewport. Any positive resize
callback during the session records latest dimensions for the
legacy logical-size policy; raw mode remains active until release.
No target switches, no arbitrary scaled viewport reconstruction.
Release rejects offscreen target while acquired, attempts no rollback
of rendered pixels. Legacy resizing resumes after successful release.

Engine-owned PlanarWindowSession owns no renderer, acquires with
validated positive finite requested/prior PPU and restores prior PPU
on close/destruction. GL setup only validates current window context
and default draw target; no native state changes on release. Caller
must guarantee a single exclusive session (GL does not independently
track overlapping leases), live renderer, render thread, and explicit
close before state switch; close failure requires abort/recovery,
destructor is best effort. No lifetime across renderer destruction.
No actual GameState dispatch yet, no input event routing, no arbitrary
native state restoration or OS-driven DPI acceptance.

Three native Engine tests: SDL logical size/density/resize/reacquire;
raw viewport restoration and incompatible-state rejection; GL density,
viewport and FBO rejection. Expected 1559 selected Engine cases.
No Game or Editor source changes; their prior regression evidence
remains revision-specific. Native validation pending. Next CRI077c2:
GameState acquisition/dispatch, mixed renderable rejection and failure
handling, then Editor preview and authored Realm conversion. Deferred
features unchanged. No fresh coverage or audit closure.

## Native acceptance

5 December 2026 ERIDU Windows x64 Debug, HEAD 613362c0.
Configure 17:38:22.12–17:38:23.35 exit 0. Engine and affected
renderer tests rebuilt/linked successfully. 1559/1559 cases,
8315/8315 assertions, zero failures, 7027 filtered, SUCCESS.
Three additional cases and 81 assertions. MSB8028 persists.
No new coverage. Proceed to GameState dispatch CRI077c2.
