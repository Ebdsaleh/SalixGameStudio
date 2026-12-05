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

## Native acceptance — CRI077d4a

5 December 2026 ERIDU Windows x64 Debug, a3d0a4c5. Both build
stages configured and succeeded. Focused CRI077d4a,CRI077d3,CRI077d2a:
10/10 cases, 380/380 assertions, 1171 intentionally filtered.
Full Editor: 1181/1181 cases, 6913/6913 assertions, zero failed/skipped.
+4 cases, +36 assertions. Native matched-view comparison retained.
Accept bounded geometric picking. No new coverage. Standalone
configure log is the earlier 18:17 run; current build confirms configure.
