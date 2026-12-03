# CRI072b — Restore planar SDL sprite rendering

Base fdd8fdb8, main remains fb4f6552. CRI072a accepted natively.
SGS-ARCH-003 in remediation. No new renderer interfaces, shared virtual
signature changes, project schema changes or unrelated audit fixes.

The repository's vendored SDL headers identify SDL 2.28.5 and expose
SDL_RenderGeometry (introduced 2.0.18). Restore the previously empty
Transform sprite overload with a textured quad using the full world
model matrix. Planar parent transforms, including affine shear, can
be represented without rectangle decomposition. Use centered pivot,
top-left UV origin, horizontal/vertical UV flips and per-vertex RGBA
tint. Preserve the texture's existing blend mode around submission.
Reject absent backend, texture, transform, foreign texture wrapper,
invalid dimensions, nonfinite matrix/color/output and out-of-plane
world basis; warn once for unsupported nonplanar sprite and once for
geometry draw error. This is not a resource-provenance/lifetime fix.

Provisional simple view for this restoration step: logical viewport
center is world origin, +X right, +Y up, PPU positive and finite,
default 100 (matches OpenGL's existing default). One asset pixel maps
to one logical pixel at scale 1 in this view. PPU governs world-to-
logical-pixel conversion; world sprite size is asset size / PPU.
Existing SDL fixed-one/no-op PPU policy is intentionally replaced;
invalid density leaves the prior value. No viewport setter or resize
policy change. No authored gameplay camera, arbitrary spatial
projection, per-Sprite2D offset/pivot/layer or runtime/Editor parity
claim; those remain to be reconciled with CRI070 before integration.
Z translation is ignored by this planar view. This is a provisional
implementation choice under the approved rendering workstream, not
approval of the final camera/presentation contract.

Tests: old fixed-PPU cases updated to actual setter behavior and old
null-sprite guard retained. Three new CRI072b cases use actual SDL
backbuffer readback with a generated four-quadrant BMP, positive Y-up
translation, scale, flips, positive Z rotation, tint/alpha and planar
parent translation; invalid foreign/null and nonplanar inputs tested.
Test disables logical scaling and uses full viewport, no DPI claim.
No GPU batching or authored-file mutation. Native results pending.

Developer CMD:
```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Engine && salix configure && build_debug.bat SalixEngine_tests && build\Debug\SalixEngine_tests.exe --test-suite=CRI072a,CRI072b,*IRendererBatch*
```
Expected 67 cases. SDL Pimpl and existing method implementations only;
no vtable layout change. Focused regression, no full coverage run.
Next reconcile the real SDL and GL sprite semantics; review viewport,
camera and shared submissions before integrated Ghost Test. Keep
ISDLRendererAccess provisional; do not introduce other interfaces
without discussion. No merge or tag changes.

## Native acceptance

ERIDU console at 58e2fbde (HEAD test, origin/test), fast-forward,
configure and Debug SalixEngine_tests build successful. CRI072a,
CRI072b and *IRendererBatch*: 67/67 cases, 388/388 assertions,
8374 intentionally filtered, doctest SUCCESS. Native SDL pixel
checks validate planar position, scale, orientation, flips, rotation,
tint/alpha, parent translation and invalid/nonplanar rejection.
PPU configuration tests passed. No new coverage claim; authored
camera and full runtime/Editor parity remain outstanding.
