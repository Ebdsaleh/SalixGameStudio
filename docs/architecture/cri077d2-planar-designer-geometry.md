# CRI077d2 — Shared planar sprite geometry in the Designer

Base fbbb2d0a, CRI077d1/d1a native accepted. For explicit Planar2D
YAML projects the Designer now resolves sprite geometry with the
same Engine resolver and descriptor PPU as gameplay and Portal.
It deliberately retains its spatial authoring camera (including
perspective), viewport aspect, existing collider picking, gizmos,
grid and diagnostics. This is an authoring representation, not
a second gameplay Fit pass. Adapt the centered resolved XY quad
to the spatial matrix draw, preserving owner world Z for editing;
apply texture reflection around the resolved center, not the pivot.
Stable layer order; same resolved tint clamp. No global PPU changes.
Legacy/Spatial keep their original geometry and queue unchanged.

Designer intentionally displays the valid sprite subset even when
other visible renderables or invalid sprites make the Realm
incompatible with gameplay. Mark the frame incomplete and overlay
a notice. No legacy sprite fallback on invalid planar geometry
or settings. The Portal remains the authoritative whole-Realm
gameplay preview. No new interfaces, persisted data, or Engine changes.

Four Editor cases: descriptor density, top-left pivot, reflection
and camera preservation; hierarchy signed scale and stable sorting;
incomplete content/recovery and invalid density; Legacy/Spatial
unchanged. Headless matrix submission evidence only for Designer;
native GL pixel comparison for this spatial adapter remains pending.
Expected full Editor suite 1171 cases. Native build/regression pending.

Remaining Designer policy: decide the dedicated planar authoring
camera/grid, clipping/depth/alpha and interaction semantics before
claiming visual parity. Current spatial overlays, picking and gizmos
are deliberately unchanged; the XZ grid and spatial depth behavior
are not a planar gameplay contract. Authored Realm conversion and
Ghost Test follow; no coverage rerun or independent audit closure.
