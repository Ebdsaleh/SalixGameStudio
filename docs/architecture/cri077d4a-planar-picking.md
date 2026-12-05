# CRI077d4a — Planar sprite picking

Base 2578fe95, accepted XY camera/grid. Reuse the same ephemeral
resolved, stable-sorted sprite draw jobs for picking and drawing.
Convert image-relative mouse coordinates to NDC (Y inverted);
invert the projected centered quad's XY basis. This respects density,
pivot, local offset, rotation, signed hierarchy scale and flip without
an independent size formula or screen-aligned bounding approximation.
Reject clipped depth, invalid/hidden sprites, zero tint alpha and
missing/hidden authored identity. Last submitted sprite wins overlap
because these sprite draws do not write depth. Texture alpha is not
sampled. Collider overlays are not sprite selection geometry.

Fallback only for visible authored non-sprite entities with visible
authored/live colliders; preserve the existing projected collider AABB
and nearest-depth heuristic, rejecting wholly clipped or nonfinite
boxes. A hidden/invalid sprite owner does not become selectable via
its automatic collider. World Tree remains available for nonvisual
or invalid content. Outside/invalid image clicks leave selection
unchanged and planar picking does not change framebuffer dimensions.
Existing Legacy/Spatial and perspective escape behavior retained.
Selection events and double-click focus use existing pathway.
No gizmo changes yet; no change to Engine/Portal or authoring data.
Four new tests: pivot/offset/flip, rotated reflected quad, stable
overlap/visibility/clipping/rejection, collider fallback and outside
clicks. Expected full Editor 1181 cases. Native validation pending.
No coverage or audit closure.
