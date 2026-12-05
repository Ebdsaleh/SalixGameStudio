# CRI077d5b — Independent Designer viewport aspect

Base a7d86781 accepted. Source review found that EditorCamera's
WindowResize handler updates projection aspect using the application
window, even when the independent Designer FBO has not resized.
The panel only calls set_viewport_size when its available region
changes, so a subsequent unchanged frame cannot repair that aspect.

Remember the last positive explicit set_viewport_size ratio, initialized
to the default Designer 1280x720 ratio. Restore it on entering explicit
planar authoring. Ignore application WindowResize events while in planar
mode. Spatial/Legacy retain their existing WindowResize calculation
(including zero-height rejection); window events no longer replace the
remembered explicit ratio. Actual panel resize still changes projection;
orthographic vertical extent and pose are not changed by aspect updates.

Two regressions: camera window/viewport separation, invalid size and
spatial-to-planar reentry; existing headless panel GUI resize fixture
checks unchanged frame, real resized target dimensions and projection.
No API changes, no gameplay Camera, renderer or vendor changes.

This is an aspect ownership correction, not a change to FBO allocation
failure handling, fractional image dimensions, render/GUI frame ordering,
or depth policy. Native texture alpha and out-of-range Z parity remain
separate. Native validation pending; expected full 1193 cases, focused
22 with six prior suites. No new coverage or audit closure.
