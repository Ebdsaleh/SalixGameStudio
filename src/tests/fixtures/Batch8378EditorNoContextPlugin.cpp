// Test infrastructure: Isolated negative dynamic-library fixture: the exported editor-state factory
// deliberately returns nullptr for any state type, exercising the host's missing-editor-context rejection
// path. It never allocates an EditorState.

#include <Salix/states/IAppState.h>

extern "C" __declspec(dllexport) Salix::IAppState* create_editor_state(Salix::AppStateType) {
    return nullptr;
}
