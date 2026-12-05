# CRI077d4b — Planar gizmo constraints

Base a3d0a4c5 accepted. Explicit Planar2D XY authoring only:
translation uses world XY, rotation Z, scale local XY. Effective
ImGuizmo masks retain the toolbar's existing logical operations.
Use an ephemeral positive-axis proxy instead of decomposing the
signed live world matrix. Translation maps the world XY displacement
through the inverse parent XY basis, preserving local Z, all rotation
and scale. It supports signed/nonuniform planar parents. Rotation and
scale use local Z angle / signed XY scale; preserve other properties.
Rotation/scale require no local tilt, nonzero XY scale and an
orientation-preserving uniform XY parent basis (no shear or tilt).
Unsupported combinations show an unavailable message; edit through
Inspector or existing spatial mode. No silent flattening. Only the
changed local property is dispatched to the authored transform ID;
reject absent/mismatched identity, hidden/purged owner, property edit,
locked/live mode, invalid matrices, degenerate scales, invalid parents.
No new snapping policy. Scale reflection signs are preserved; use
Inspector for deliberate sign changes. Spatial and Legacy retain
the existing matrix decomposition and three-property event path.

Six new cases: masks/spatial escape, operation-specific translation,
signed parent translation, rotation, scaling, rejection. These cover
matrix writeback and event contract, not physical drag of each handle.
Expected full Editor 1187 cases. Native validation pending; actual
planar mouse/gizmo interaction and native overlapping/alpha/depth
verification remain separate integration gates before authored
conversion and Ghost Test. No fresh coverage or audit closure.
