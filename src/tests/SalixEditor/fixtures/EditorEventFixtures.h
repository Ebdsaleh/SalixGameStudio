// Reusable authoring-event harness: each instance owns a PanelContext with real EditorRealmManager and EventManager.
// RenderProbe/GuiProbe create no native SDL window or GPU target. Captures own cloned event objects, but any
// live pointer inside a payload remains borrowed; clone ownership is not pointee ownership or deep YAML isolation.

#pragma once
#include "HeadlessGuiFixtures.h"
#include <Salix/events/EventManager.h>
#include <Salix/events/IEventListener.h>

namespace EditorCri {
    // This listener filters by exact static Event type before copying a notification; its subscriber pointer is borrowed.
    // The stored clone records handled on arrival. consume=true marks the delivered event AFTER cloning, so
    // the captured handled flag does not report that later consumption; received accumulates until explicitly cleared or destroyed.
    template<class Event> struct EditorEventCapture : IEventListener {
        std::vector<std::unique_ptr<IEvent>> received;
        bool consume=false;
        void on_event(IEvent& e) override {
            if(e.get_event_type()!=Event::get_static_type()) return;
            received.push_back(e.clone());
            if(consume)e.handled=true;
        }
        Event& at(size_t index) {return static_cast<Event&>(*received.at(index));}
        size_t count() const {return received.size();}
    };
    // capture is declared before context, so it outlives the subscribed EventManager. root/child call the real manager.
    // drain processes queued work only: it neither clears capture.received nor resets authored state; counts are cumulative.
    template<class Event> struct EditorEventFixture {
        EditorEventCapture<Event> capture;
        PanelContext context;
        EditorEventFixture(){context.events.subscribe(EventCategory::Editor,&capture);}
        EditorRealmManager& manager(){return *context.ctx.editor_realm_manager;}
        void root(uint64_t n){manager().add_entity(entity(n,"Root"));}
        void child(uint64_t n,uint64_t parent){auto a=entity(n,"Child");a.parent_id=id(parent);manager().add_child_entity(a);}
        void drain(){context.events.process_queue();}
    };
}
