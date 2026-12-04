# CRI073g — Projection cache consistency for editable Camera properties

Base 16cae8d2; main remains fb4f6552. CRI073f native acceptance recorded.
The existing Camera property API exposes mutable float references.
A retained reference can be changed after the projection cache has
been calculated, without invoking any setter or dirtying the cache.
This is relevant to live property editing and camera zoom effects.

Keep the existing getters, setters, projection matrix storage and
formulas. Store the four scalar inputs used by the last rebuild in
the private Pimpl, compare them on projection reads, and rebuild
when they differ or the existing dirty flag is set. Mode and aspect
continue to invalidate via existing setters; deserialization and
initialize continue to set the dirty flag. No public API, ABI layout,
project schema, shader, Transform, Editor camera or SDL change.
The comparison includes the currently inactive mode's scalar for
simplicity; a harmless redundant rebuild may occur. No performance
benchmark claim. Finite valid authored projection inputs are assumed;
full range validation and invalid-pose handling remain open. Do not
treat invalid values as safe simply because the cache is now refreshed.

Four tests verify retained FOV and orthographic-height references,
near/far edits in both projection modes, and switching modes while
preserving activation. Each comparison uses known scale ratios or
the existing setter path as an oracle; repeated writes occur without
reacquiring references. No new actual-pixel test, rerun accepted
renderer cases in the combined selection.

Developer CMD:

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Engine && salix configure && build_debug.bat SalixEngine_tests && build\Debug\SalixEngine_tests.exe --test-suite=CRI073a,CRI073b,CRI073c,CRI073d,CRI073e,CRI073f,CRI073g,*CameraBatch*,*RealmManager*,*RealmBatch*,Salix::ecs::Realm,Salix::ecs::RealmLifecycleRegression,Salix::ecs::RealmAdditional20261019,CRI068,CRI072a,CRI072b,CRI072c,CRI072d,*IRendererBatch*,*OpenGLRendererBatch*,*OpenGLTextureBatch*
```

Expected 842 cases (838 accepted + 4). Native validation pending.
No shared virtual ABI change or mandatory all-consumer rebuild.
No fresh coverage claim.

## Next architectural gate

Before sharing Camera projection with SDL, agree the smallest
common planar view/submission contract. A resolved view value scoped
to a render pass is preferable to backend-specific camera discovery
inside individual draws. Evaluate whether existing IRenderer can be
extended with common non-spatial operations, rather than a new
capability interface or routing SDL through IRenderer3D. Exact API
and lifecycle, failure policy, viewport/DPI, rotation/mirror support
and integration of CRI073b math need review. Do not introduce a
new public interface or mutate existing virtual interfaces without
owner discussion. Preserve existing GL/Editor behavior and the
Ghost Test goal. SGS-ARCH-003 remains in remediation; all unrelated
audit findings queued; ISDLRendererAccess provisional. No merge/tag.

## Native acceptance

ERIDU console and configure logs, 4 December 2026: fast-forward
16cae8d2..6097c009 (HEAD test, origin/test), Camera.cpp and
Camera.test.cpp compiled, Engine test executable linked. Combined
focused selection 842/842 cases, 3665/3665 assertions, zero failures,
7640 intentionally filtered, doctest SUCCESS. Separate CMake
configure exit 0. Four new cases and 30 assertions over CRI073f.
MSB8028 persists. No fresh line coverage measurement; no new
Editor/Game native regression for this batch. Proceed to owner
discussion of the planar submission contract, not implementation
without agreement.
