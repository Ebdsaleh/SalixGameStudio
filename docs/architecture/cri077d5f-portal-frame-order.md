# CRI077d5f — Portal frame-order rejection safety

Base 3ccde2b7 accepted. EditorState::update constructs the ImGui
panel commands, then runs deferred commands/events, Realm maintenance
and preview rebuild; EditorState::render renders Designer and Portal
before executing GUI draw data. Designer successful replacement is
therefore populated before sampling, without adding a duplicate
render pass. Portal intentionally waits for a successful frame
before submitting an image of a replacement target.

Remaining defect: Portal GUI can submit Image using previous readiness,
then current render rejects the camera, Realm or a sprite. Suppressing
the following GUI frame is too late to protect the already queued image.
On a rejected planar render, clear the owned RGB texture to zero
after the existing render/density scopes unwind (GL direct texture
clear, no framebuffer binding, viewport, mask or clear-color changes).
This also covers a missing active Realm with otherwise valid native
ownership. No clear is attempted with an absent/wrong renderer,
context, window or texture, or unavailable native entry point.
OpenGL already requires a version supporting glClearTexImage.
Do not render a legacy fallback or change authored Camera state.

One new native SDL/OpenGL + headless ImGui case follows production
GUI-before-render order, verifies actual submitted texture identity,
fresh target replacement and center RGB; deferred perspective Camera
edit, partial sprite rejection and missing active Realm all clear to
black despite an already queued image. Test recovery, second resize,
camera/projection, PPU, viewport and FBO binding preservation.
Headless ImGui commands are inspected rather than GPU-rasterizing
the GUI itself. Validity notice/image suppression can lag one frame;
the rejected image must be black, not stale/partial content.

This is a bounded final viewport integration gate, not a new renderer
capability API or arbitrary native state/exception guarantee.
Resource teardown, invalid native ownership recovery, visual collider
overlay policy and audit closure remain separate. Expected full
1201 cases, focused 30 (prior d suites plus d5f). No fresh coverage.
After acceptance proceed to authored Realm conversion contract.

## Native acceptance — CRI077d5f

5 December 2026 ERIDU Windows x64 Debug, b638a6fb. Both configurations
and builds succeeded. Focused 30/30 cases, 1723/1723 assertions, 1171
intentionally filtered. Full Editor 1201/1201 cases, 8256/8256 assertions,
zero failed/skipped. +1 case and +185 assertions. Native frame-order
rejection, replacement and recovery accepted within tested conditions.
Proceed to authored Realm conversion. No fresh coverage or audit closure.
