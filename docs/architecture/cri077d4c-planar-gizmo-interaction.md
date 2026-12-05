# CRI077d4c — Actual planar gizmo interaction gate

Base eecb7733 accepted. Test-only change: reuse ActualGizmoFixture and
the real ImGui/ImGuizmo instance inside SalixEditor.dll. Switch to explicit
Planar2D authoring and center the independent camera; recover actual
framebuffer image bounds from ImGui draw data. Activate the existing
toolbar, find a positive screen-X handle by actual gizmo hover testing,
then send mouse down, two successive moves, a stationary frame, and
release. Require hover/drag ownership, unchanged selection, release of
selection block, operation-specific live Transform changes and matching
single-property event payload after queue processing.

Three cases: world X translation, Z ring rotation, local X scale.
Preserve nonzero authored Z and reflected scales. Check monotonic
movement and no stationary drift. Rotation and scale use bounded
pixel-rounding tolerances for their expected gesture magnitudes.
Tests require real drag activation; no direct matrix injection or new
production hooks. This is headless GUI input integration, not physical
desktop/manual testing. Y-axis handles, compound gestures, selection
changes during drag, and native alpha/depth/overlap remain outstanding.
No production behavior changes. Expected full Editor 1190 cases.
Native validation pending. Next gate: native layering and picking
agreement, then authored Realm conversion and Ghost Test.
No new coverage or audit closure.
