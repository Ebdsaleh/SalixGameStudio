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
