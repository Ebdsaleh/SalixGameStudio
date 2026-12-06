# CRI077g3 — Runtime format diagnostics and historical fixture

At e4836350, owner's full regression passed 9870 cases / 39285
assertions. Native OpenGL Ghost direct runtime selection and typed path
reported working; actual log shows runtime export, three decoded PNGs,
planar session and clean exit. Old authored TestProject YAML opens.

The checked-in TestProject.salixproj is **JSON**, not binary. Its
historical scenes/starting_scene aliases are supported. It points to
Assets/Scenes/Default.scene (1940 bytes at this revision), which ends
inside its entity array and is not a complete JSON document.
TestProjectYaml.salixproj instead points to default_realm.yaml. Both
descriptors parse; they refer to different data. The old authored
fixture is Legacy with a perspective camera, not implicitly Planar2D.

Preserve all historical files. Improve the runtime starting-file
preflight error with path and separate malformed JSON-looking input
(parse offset), binary-like control bytes in the failed parse prefix,
other non-JSON input (export authored YAML first), and valid JSON
with incorrect runtime envelope. The bounded prefix is diagnostic
only, not a robust file classifier. No alternate archive parser,
implicit format conversion, acceptance-policy changes, repair of
truncated data, or binary support. The existing envelope is still
not complete semantic or readiness validation.

Two new Engine regression cases cover actual historical descriptors,
failed runtime selection without changing pending selection/root,
unchanged source bytes, and disposable YAML/malformed/binary-like/
wrong-envelope rejection followed by valid runtime selection. Historical
fixture regression intentionally describes the retained incomplete
artifact; update the test explicitly if a future migration repairs it.
Expected full Engine 8609, Editor 1239, Game 24 = 9872. Native build
pending. Manual SDL, corrected Ghost Portal, resize/input, source hash
checks, missing script DLL readiness, draft save, fresh coverage and
independent audit remain outstanding. No format extension decision.
