# CRI073a — World coordinate basis conversion

Base 3b6e4667; main remains fb4f6552. The owner approved the new-project
Unity-style world convention and emphasized protecting working OpenGL
shaders, Editor free-camera navigation and existing authored content.
The native CRI072d checkpoint (8a1d4fc6) remains 185 cases / 814 assertions
accepted for the current internal convention.

## Scope

Add one standalone header in the existing math module, with an explicit
two-value convention enum and two nonvirtual functions. No integration
into Transform, Camera, rendering, project loading, physics, scripting
or serialization yet. No new renderer interface or shared virtual ABI
change. No automatic default in the helpers: callers specify source and
destination. This enum is a mathematical helper, not an approved saved
project schema or a completed developer-facing coordinate setting.

Both bases share origin and units. Legacy is X right, Y up, -Z forward.
SalixStandard is X right, Y up, +Z forward. For ordinary positions and
polar directions the conversion is (x,y,-z). For a supplied affine
matrix mapping between spaces whose bases both change, convert with
S*M*S, S=diag(1,1,-1,1). The reflection is its own inverse. Composition
is preserved since S*S=I. Signed/nonuniform scale and affine shear need
not be decomposed to perform this conversion. A rotation matrix remains
a proper rotation under conjugation. This is NOT a rule to negate every
Euler angle, nor a promise of Unity's Euler order or API compatibility.

Do not use this helper for projection matrices, one-sided frame changes,
axial vectors (e.g. angular velocity), mesh winding or arbitrary imported
asset coordinates. Those require the appropriate specific conversion.
Inputs are valid enumerated conventions and finite world values/matrices;
invalid persisted settings require separate validation. No sanitization
or unit/origin change is implied by this helper.

## Tests and acceptance

Seven new CRI073a cases: same-convention identity, direction and point
round trip, known affine translation, known rotation-matrix conversion
on each axis, signed-scale affine round trip and mapped point equality,
hierarchical composition, and existing Transform direction/matrix
preservation. Reuse GLM and the existing doctest discovery. Test files
are automatically discovered by the recursive CMake glob.

Native validation pending. Developer CMD:

```cmd
git pull --ff-only && git log -1 --oneline && salix set-test Engine && salix configure && build_debug.bat SalixEngine_tests && build\Debug\SalixEngine_tests.exe --test-suite=CRI073a,CRI072a,CRI072b,CRI072c,CRI072d,*IRendererBatch*,*OpenGLRendererBatch*,*OpenGLTextureBatch*
```

Expected 192 cases (7 new plus the previously accepted 185-case rendering
selection). This deliberately reruns the small native pixel gate to
protect the existing SDL/OpenGL behavior, not the full baseline coverage
campaign. No Editor/Game build needed for this isolated header/test batch.

## Next steps

After acceptance, establish separate pure view/presentation math:
bottom-left initial world framing without moving the world origin,
logical screen top-left, Fit, aspect and inverse input mapping, invalid
dimensions. Then review real camera/session integration, sprite pivot,
offset and stable draw ordering. Select final public settings and
conversion boundaries before modifying authored runtime behavior.
Keep advanced per-camera perception effects and asset-import conversion
tracked, not implemented prematurely.

SGS-ARCH-003 remains in remediation, all unrelated audit findings queued.
ISDLRendererAccess remains provisional. No merge, tag, descriptor or
production behavior change. Preserve existing authored projects.

## Native acceptance

ERIDU console confirms fast-forward from 53aa64ae to 7c65df90
(HEAD test, origin/test), successful configure and Windows x64 Debug
build, including compilation of WorldCoordinates.test.cpp.
CRI073a and the previous CRI072a/b/c/d renderer selections:
192/192 cases, 1047/1047 assertions, zero failures, 8260 filtered,
doctest SUCCESS. The seven new coordinate tests add 233 passing
assertions to the previously accepted renderer selection.
MSB8028 remains present. No fresh line coverage measurement or
runtime coordinate migration. Existing SDL/OpenGL pixel tests still pass.
