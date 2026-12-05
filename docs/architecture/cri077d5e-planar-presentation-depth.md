# CRI077d5e — Planar sprite presentation depth

Base 70eea5b2 accepted. The runtime/Portal planar sprite pass uses XY
geometry and stable sorting layer, ignoring finite authored world Z.
Designer previously submitted resolved sprite geometry at authored
world Z, so its orthographic near/far clipping could hide valid
sprites and its geometric picking rejected them. This also prevented
gizmo interaction for a sprite outside the camera's depth range.

In explicit Planar2D top-down authoring mode only, submit the resolved
XY quad at presentation Z=0 (the default authoring grid plane). The
same ephemeral model is used by geometric picking, so the clip test
now applies to the presented quad rather than its authored depth.
Planar gizmo proxies use the same presentation plane; writeback
continues using XY delta/basis and preserves authored local Z, rotation
and signed scales as before. No live or YAML transform is flattened.
Explicit spatial inspection of a Planar2D project retains the resolved
sprite's authored world Z. Legacy/Spatial project rendering unchanged.

This supersedes the authored-Z clip exclusion in CRI077d4a (only for
planar sprites in actual planar camera mode). Strengthen its existing
order/visibility test, keeping the invalid/hidden/zero-alpha assertions.
Extend accepted d5a native overlap test with three RGB/picking stages
at Z +/-2000 (default camera Z=10, near=.1, far=1000).
Add two d5e cases: resolved presentation matrix and spatial escape/
reentry; real ImGuizmo translation with both out-of-range depths.

The existing spatial renderer is retained; this does not assert
arbitrary GL state independence or override deliberately changed
editor-camera clip planes. Non-sprite collider fallback and spatial
collider overlays retain world geometry. Runtime, Portal and vendor
code are unchanged. No new coverage. Native validation pending.
Expected 1200 full cases and 29 focused cases.
