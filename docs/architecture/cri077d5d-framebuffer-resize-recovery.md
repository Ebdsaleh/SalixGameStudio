# CRI077d5d — Recoverable offscreen framebuffer resize

Base bdfd2e96 accepted. Both panels previously destroyed their
existing target before allocation and recorded the requested size
even on failure. A zero target then could not retry at an unchanged
size. Camera aspect could also change without a valid new target.

Allocate the replacement before deleting the old ID. Only commit
target, integer dimensions and camera aspect after successful
allocation. If allocation fails or dimensions are invalid, retain
the prior target/dimensions, suppress the GUI image and Designer
interaction for that frame, and retry on the next eligible GUI
frame. A missing initial target retries even when size is unchanged.
Portal still invalidates planar readiness on successful replacement
and never changes gameplay projection for explicit Planar2D.
Quantize available GUI dimensions to positive int pixels before
comparison, allocation and display, rejecting non-finite/subpixel/
out-of-int-range values before casting. This applies to both modes.

Four headless GUI regressions use the existing RenderProbe to
inject allocation failure, verify retained target/projection,
absence of failed-size image, repeated same-size retry and recovery,
and initial failure recovery. Two existing resize cases now supply
a distinct replacement ID, matching native allocator semantics;
probe records deleted IDs. No engine renderer or vendor changes.

Real allocation failure is not injected in native OpenGL. Old
target can still render while retained; no image is submitted in
a failed resize frame. Ordinary Designer render/GUI scheduling
after successful replacement, backend exceptions, resource owner
teardown and out-of-range planar Z remain separate. Expected 1198
full cases and 27 focused. Native validation pending; no new coverage.
