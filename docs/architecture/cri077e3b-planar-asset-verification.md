# CRI077e3b — Detached planar asset and geometry verification

Base efe11356 accepted. Add a synchronous validation-only API to the
detached builder. Re-read and construct from the accepted e1/e2/e3a
gates. Caller supplies an initialized renderer on its owning thread,
with correct native context current for texture load/destruction.
A fresh local AssetManager precedes the candidate in lifetime so
borrowed textures remain valid until all entities are destroyed.
No live result escapes. Return an empty diagnostic on success.

AssetManager's global project root is not changed: use canonical
absolute asset paths, recheck containment just before loading and
restore the authored relative texture path. No process CWD change.
Cache deduplicates within this invocation only. Not a race-proof
filesystem security boundary, and backend load success is not a
portable image-format guarantee. Real native decode is exercised
with the accepted OpenGL fixture, not claimed for every backend.

Require successful texture acquisition, positive dimensions, and
agreement with optional authored width/height hints. Validate all
sprites including hidden ones, using the existing planar resolver
and shared submission preparation with descriptor PPU and actual
selected camera. No draw submission, viewport/projection/density
mutation, generic lifecycle, native scripts, output or publication.
Texture loading can touch native backend state; no broad graphics
state isolation claim.

Four deterministic probe cases exercise explicit root, per-invocation
cache, cleanup, failed loads, hint conflicts, hidden invalid inherited
geometry, extreme PPU and preflight rejection. One native case uses
an 8x4 BMP, corrupts its bytes at the same path and verifies recovery
after restoring the image. The latter proves real decode and fresh
cache on tested OpenGL, not rasterization. Earlier renderer tests
already cover rasterization separately.

Next: backward-compatible runtime hierarchy and visibility
persistence; staged export with verified reload. No Engine production
changes here. Native validation pending; expected 1221 Editor cases,
52 focused cases including e1/e2/e3a/RealmLoader. No fresh coverage
or audit closure.

## Native acceptance — CRI077e3b

5 December 2026 ERIDU Windows x64 Debug, 66b9c515. Both configurations
and builds succeeded. Focused 52/52 cases, 522/522 assertions, 1169
intentionally filtered. Full Editor 1221/1221 cases, 8663/8663 assertions,
zero failed/skipped. +5 cases, +71 assertions. Native OpenGL loaded an
8x4 BMP, rejected corrupted bytes, then recovered after image restoration.
No fresh coverage or audit closure.
