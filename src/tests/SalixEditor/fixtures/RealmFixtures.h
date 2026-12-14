// Test infrastructure: Realm fixture layer combines editor-panel service probes with temporary authored
// family trees and safe scoped stdout capture. It is intended for hierarchy and printable-view tests, not
// persistent user scenes.

#pragma once
#include "HeadlessGuiFixtures.h"
#include <Salix/reflection/EnumRegistry.h>
#include <Salix/serialization/YamlConverters.h>
#include <Salix/ecs/Entity.h>
#include <Salix/ecs/Transform.h>
#include <sstream>
#include <iostream>
namespace EditorCri {
    // RAII swaps std::cout's stream buffer to an owned string stream and restores the previous buffer on
    // destruction; use in a non-concurrent test to keep output assertions isolated.
    struct CoutCapture {
        std::ostringstream output;
        std::streambuf* previous;
        CoutCapture():previous(std::cout.rdbuf(output.rdbuf())){}
        ~CoutCapture(){std::cout.rdbuf(previous);}
        CoutCapture(const CoutCapture&)=delete;
        std::string str()const{return output.str();}
    };
    // Creates an isolated EditorRealmManager with enum registrations, an owned preview Realm and
    // deterministic high ID seed. family() builds root/child/grandchild plus unrelated sibling before
    // snapshot checks.
    struct FamilyFixture {
        PanelContext services;
        EditorRealmManager& manager=*services.ctx.editor_realm_manager;
        FamilyFixture(){
            EnumRegistry::register_all_enums();
            SimpleGuid::update_next_id(100000);
            services.ctx.preview_realm=std::make_unique<Realm>("Preview");
        }
        void root(uint64_t n,const char* name){manager.add_entity(entity(n,name));}
        void child(uint64_t n,uint64_t p,const char* name){
            auto a=entity(n,name);a.parent_id=id(p);manager.add_child_entity(a);
        }
        void family(){root(11,"Root");child(12,11,"Child");child(13,12,"Grandchild");root(14,"Other");manager.take_snapshot();}
        EntityArchetype* get(uint64_t n){return manager.get_archetype(id(n));}
    };
}
