# CRI078c4b - Native regression diagnostic expectation recovery

Source: Ebdsaleh/SalixGameStudio test, corrective parent cb4cf831687193ebb125fded580f7d4df8eb46f8.
Native ERIDU regression ZIP: salix_full_regression_20261212-052719Z_5da5f6a4c095.zip, 12 December 2026.

The first full native regression after CRI078c4a built successfully and executed all
10052 test cases. Engine 8679/8679, Editor 1348/1349, Game 24/24 passed;
one Editor assertion failed in the canonical
src/tests/SalixEditor/states/EditorState.test.cpp
suite CRI077h2_DraftMenu, case "Draft rejects invalid requests and
next-frame edits then permits explicit recovery", line 1405 of parent.

Old check expected literal `.yaml or .yml` in the rejection diagnostic.
CRI078c3 extended draft output support to plain .yaml/.yml, native YAML
.realmy/.rlmy and native binary .realm/.rlm, updating the diagnostic.
The attempted Wrong.json draft was still required to be rejected and never
published. Update only that canonical test expectation: assert the
`Draft rejected:` prefix and the complete new permitted suffix list; retain
the existing no-file check and all other assertions.

This is a test-expectation correction, NOT a runtime codec or save logic
change. No skipped/removed test cases. Native build/regression at this
descendant remains required. Preserve the original RED ZIP, console and
prior evidence unchanged. No coverage, manual or independent closure claim.
