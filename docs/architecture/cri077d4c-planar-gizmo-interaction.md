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

## Native result — CRI077d4c

5 December 2026, ERIDU Windows x64 Debug, d7730757. Pull, configure,
compile and link succeeded. Focused: 18/19 cases, 571/572 assertions,
1171 intentionally filtered. Full suite did not run because the
focused command returned failure. Rotation and scale interaction
passed; translation failed on the second equal 24-pixel step:
first.x and last.x both 0.722892, origin (320,254), start (336,254).
Do not accept d4c yet; d4b remains the accepted baseline.

## CRI077d4c1 — Planar translation adapter correction

Source review: vendored ImGuizmo HandleTranslation compares delta
against mTranslationLastDelta for its boolean result but always writes
the resulting matrix while dragging. Since the Designer supplies a
fresh proxy at the current live position each frame, equal successive
increments can yield false despite a changed XY position. The planar
translation adapter now compares the actual input/output XY translation
instead of relying on that boolean. Rotation, scale, Legacy and Spatial
retain their existing gate; no vendor edit. Existing finite/identity/
lock guards and property-specific no-op suppression still apply.
Original failing assertion is retained; add world-distance expectations
for both equal steps, reversal and stationary checks. No new test case.
Expected focused 19 and full 1190; native rerun pending. No claim that
other gesture/lifetime edge cases or coverage have been validated.

## Native acceptance — CRI077d4c1

5 December 2026 ERIDU Windows x64 Debug, 4fbbf050. Both build targets
configured and built successfully. Focused: 19/19 cases, 579/579
assertions, 1171 intentionally filtered. Full Editor: 1190/1190 cases,
7112/7112 assertions, zero failed/skipped. +3 cases and +131 assertions
relative to d4b. Accept d4c/c1 interaction gate within tested gestures:
repeated equal steps, reversal, no stationary drift, rotation and scale,
selection ownership and intended property writeback. No new coverage.
Standalone configure transcript is the earlier 18:17 run; both current
builds confirm configuration.
