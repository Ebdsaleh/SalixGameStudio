# CRI077d1 — Planar Realm Portal preview

Base 412d91b9, CRI077c2 native accepted. Explicit Planar2D Portal
uses the existing whole-Realm guard, logical Camera resolver and
Engine FBO presentation operation; Legacy/Spatial retain prior path.
No new virtual interface, renderer object layout, descriptor schema or
window-session acquisition. Portal consumes validated EditorContext
settings. Scope PPU to the synchronous render pass; restore previous
density and FBO binding. Do not alter the authored Camera viewport
when resizing an explicit planar Portal. Camera-free default framing,
selected orthographic view, and rejection of invalid selection/view
match runtime. No clearing an invalid camera ID or legacy fallback.
Hide stale/incomplete preview texture and show unavailable status;
a resize invalidates the prior frame until next render. Existing GL
offscreen capability and ordinary combined FBO binding are required.
No change to the Designer camera, spatial diagnostics, picking or gizmos.

Three new Editor cases: headless unsupported backend rejection/legacy
recovery; headless resize preserves selected Camera projection; native
GL framebuffer sampling for default framing and selected Camera, Fit
bars and density, viewport/FBO/camera/density restoration, perspective
and missing selection rejection; visible unsupported renderable rejection
and hidden-renderable recovery. GUI test excludes stale texture submission.
Native validation pending.
Existing FBO allocation/ownership and DPI behavior unchanged; no
new native failure injection, authored conversion or mixed 2D/3D path.
Next: review Designer authoring viewport policy separately (including
picking/gizmos), then authored Realm conversion before Ghost Test.
No fresh coverage or audit closure.


## Native result and CRI077d1a fixture correction

5 December 2026 ERIDU Windows x64 Debug, ce949e1d. Configure exit 0;
application and Editor tests rebuilt successfully. Full Editor suite:
1163/1166 cases, 6425/6436 assertions, 3 failed cases, 11 failed
assertions, zero skipped. All three new CRI077d1 cases passed,
including native GL framebuffer checks. Not accepted as a full gate.

The only failing cases were older EditorState headless integration
checks in EditorCRI009_EditorState, EditorCRI026_EditorState (two
subcases) and CRI071b. Their StartupFixture has explicitly selected
Planar2D since CRI077p2a, but the old assertions require two legacy/
spatial passes. The StartupRenderer has no native GL context, so
the new Portal correctly rejects its pass, leaving one Designer pass.
Retain every existing assertion: parameterize the descriptor fixture
and select Legacy/Spatial explicitly for the two-pass contract (both
modes tested), and Spatial for the diagnostic and frame rejection
tests. Default remains Planar2D for metadata and other fixtures.
Add a separate Planar2D EditorState integration case proving rejection
without disrupting Designer/GUI, without deleting prior assertions
or bypassing native checks. No production changes in CRI077d1a.
Expected 1167 full Editor cases; native rerun pending. No new coverage.

## Native acceptance of CRI077d1 / CRI077d1a

5 December 2026 ERIDU Windows x64 Debug, fbbb2d0a. Incremental
CMake configure/generate and Editor test build passed; full suite
1167/1167 cases, 6465/6465 assertions, zero failures or skipped.
All prior eleven assertion failures resolved with fixture-only changes.
Separate configure output supplied is from the earlier 18:17 run;
this rerun's configure success is in the build transcript itself.
No fresh coverage. Proceed to Designer authoring representation.
