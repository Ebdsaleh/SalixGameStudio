# CRI078c4a - Native startup build recovery

The Windows Debug regression build of CRI078c4 (4a0284a5) stops
at EditorState.cpp:509, C2248. EditorState installs the already
validated, captured native document using the private
EditorRealmManager::initialize_detached_document method, but lacked
friend access. Grant EditorState friendship while keeping that method
private. Preserve the existing exact-byte and workspace-binding checks;
do not reload the file or change native startup behaviour. Correct the
separate C4456 local variable shadow in ProjectDescriptor.cpp by renaming
the inner Realm byte buffer.

No public API, data layout, test discovery or behavioural change. Existing
CRI078c2/c3 EditorState startup cases remain unchanged. Native rebuild and
full regression required; expected inventory remains 10052 (8679 Engine,
1349 Editor, 24 Game). No test execution claimed at the failed revision.
