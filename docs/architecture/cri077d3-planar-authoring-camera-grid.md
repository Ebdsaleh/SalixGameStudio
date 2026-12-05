# CRI077d3 — XY authoring camera and grid

Base 684da83d, native sprite comparison accepted. EditorState
opts valid explicit Planar2D projects into an independent EditorCamera
mode, facing -Z, orthographic height = logical height / descriptor PPU,
center = half logical extent / PPU, Z=10. Designer aspect is independent
of gameplay Fit; viewport resize remains on existing panel path.
Legacy/Spatial do not opt in. Existing Perspective menu switches out
and restores prior spatial pose/zoom; Orthographic menu reenters the
descriptor-framed XY mode for Planar2D. Reentry intentionally resets
planar framing, not a persisted navigation preference. Legacy
set_2D_mode remains a movement flag, independent of the new mode.

XY navigation uses existing pan/zoom/movement with rotation disabled;
focus and bounds use XY while preserving camera Z. Planar mode draws
bounded visible XY grid lines at Z=0, skips spatial test cube and
picking-ray diagnostic; grid enable and snap setting remain coupled
as before. Dense/invalid grid intervals are bounded or rejected.
Spatial overlays, collider picking, gizmo writeback, Z/depth and alpha
policy remain existing behavior. No change to gameplay Camera, Realm
serialization, project descriptor, Engine or Portal. Tests retain
matched-view native fixture as a manually configured authoring camera.
Five new cases: reversible mode, focus/bounds, XY grid and spatial
escape, startup/menu intent, input-driven XY navigation/zoom/resize.
Expected full Editor 1177 cases.
Native build/regression pending. Next gate: constrain planar gizmos
and validate picking against resolved sprite geometry/overlays before
authored Realm conversion and Ghost Test. No fresh coverage or audit
closure.

## Native acceptance — CRI077d3

5 December 2026, ERIDU Windows x64 Debug, 2578fe95. Both
SalixGameStudio and SalixEditor_tests configured and built successfully.
Focused CRI077d3,CRI077d2a: 6/6 cases, 344/344 assertions, 1171
intentionally filtered. Full Editor: 1177/1177 cases, 6877/6877
assertions, zero failed or skipped. +5 cases and +123 assertions.
Real GL pixel comparison still passes. Separate configure log is
from 18:17; both current build stages include successful configuration.
Accept camera/grid and existing regression contract; no new coverage.
