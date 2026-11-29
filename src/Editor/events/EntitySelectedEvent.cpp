// Editor/events/EntitySelectedEvent.cpp
#include <Editor/events/EntitySelectedEvent.h>


namespace Salix {
    bool EntitySelectedEvent::block_selection = false;

    bool EntitySelectedEvent::should_block() const {
        return block_selection;
    }

    void EntitySelectedEvent::set_block(bool block) {
        block_selection = block;
    }
}