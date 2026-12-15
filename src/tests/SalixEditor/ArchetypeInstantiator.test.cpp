// QA-006 educational contract: ArchetypeInstantiator is the Editor authored-value -> live ECS reconstruction bridge.
// Helper one() and many() intentionally exercise separate single-entity and multi-pass paths with fresh InitContext and registered reflection.
// The fixtures cover reuse of default Transform/BoxCollider, full-width GUID identity, hierarchy linking, typed YAML setters, and texture-backed Sprite2D.
// Invalid YAML and absent enum metadata must isolate failed fields rather than aborting unrelated entities; preview resources belong to the Realm/fixture.
// Tests for Editor/ArchetypeInstantiator.
#ifndef IMGUI_DEFINE_MATH_OPERATORS
#define IMGUI_DEFINE_MATH_OPERATORS
#endif
#include "fixtures/ArchetypeFixtures.h"
#include <Editor/ArchetypeInstantiator.h>
#include <Salix/core/InitContext.h>
#include <Salix/ecs/Realm.h>
#include <Salix/ecs/Entity.h>
#include <Salix/ecs/Transform.h>
#include "fixtures/RealmFixtures.h"
#include <Salix/ecs/Camera.h>
#include <Salix/ecs/Sprite2D.h>
#include <Salix/ecs/BoxCollider.h>

namespace {
namespace coverage_batch_001 {
namespace {
using namespace EditorCri;
void many(Realm& r, const std::vector<EntityArchetype>& a) { register_types(); InitContext c{}; ArchetypeInstantiator::instantiate_realm(a,&r,c); }
void one(Realm& r, const EntityArchetype& a) { register_types(); InitContext c{}; ArchetypeInstantiator::instantiate(a,&r,c); }
}
TEST_SUITE("EditorCRI001_ArchetypeInstantiator") {
    // QA-006 teaching: An empty authored batch must not destroy entities that already belong to the live Realm.
    TEST_CASE("CRI001 ArchetypeInstantiator: empty input does not delete existing world") {
        Realm r; auto* existing=r.create_entity(id(9),"Existing"); many(r,{}); CHECK(r.get_entity_by_id(id(9))==existing); CHECK(r.get_entities().size()==1);
    }

    // QA-006 teaching: Single-entity instantiation preserves authored GUID and display name, avoiding a fresh runtime identity.
    TEST_CASE("CRI001 ArchetypeInstantiator: single entity carries stable ID and name") {
        Realm r; one(r,entity()); REQUIRE(r.get_entity_by_id(id(10001))); CHECK(r.get_entity_by_id(id(10001))->get_name()=="Player"); CHECK(r.get_entities().size()==1);
    }

    // QA-006 teaching: A live Entity already owns its default Transform; reuse it and replace its GUID rather than create a duplicate.
    TEST_CASE("CRI001 ArchetypeInstantiator: single transform reuses default component with authored ID") {
        Realm r; auto a=entity(); a.elements.push_back(element()); one(r,a); auto* live=r.get_entity_by_id(a.id); REQUIRE(live); REQUIRE(live->get_transform()); CHECK(live->get_element_by_id(id(20001))==live->get_transform()); CHECK(live->get_elements_by_type_name("Transform").size()==1);
    }

    // QA-006 teaching: The default BoxCollider is likewise reused for an authored collider entry, preserving a single instance.
    TEST_CASE("CRI001 ArchetypeInstantiator: single collider reuses default component") {
        Realm r; auto a=entity(); a.elements.push_back(element("BoxCollider",20002,"{}")); one(r,a); auto* live=r.get_entity_by_id(a.id); REQUIRE(live); CHECK(live->get_element_by_id(id(20002))!=nullptr); CHECK(live->get_elements_by_type_name("BoxCollider").size()==1);
    }

    // QA-006 teaching: An unknown authored component is skipped safely while still constructing the containing live entity and defaults.
    TEST_CASE("CRI001 ArchetypeInstantiator: unknown component skipped without removing entity") {
        Realm r; auto a=entity(); a.elements.push_back(element("CRI001_Unknown",20009,"{}")); one(r,a); auto* live=r.get_entity_by_id(a.id); REQUIRE(live); CHECK(live->get_element_by_id(id(20009))==nullptr); CHECK(live->get_transform()!=nullptr);
    }

    // QA-006 teaching: Multi-pass creation materializes every authored ID and name so later hierarchy linking can use stable references.
    TEST_CASE("CRI001 ArchetypeInstantiator: multi pass assigns all entity identities") {
        Realm r; many(r,{entity(11,"One"),entity(12,"Two")}); REQUIRE(r.get_entities().size()==2); REQUIRE(r.get_entity_by_id(id(11))); REQUIRE(r.get_entity_by_id(id(12))); CHECK(r.get_entity_by_id(id(11))->get_name()=="One"); CHECK(r.get_entity_by_id(id(12))->get_name()=="Two");
    }

    // QA-006 teaching: Entity visibility and component visibility are separate authored bits; both must be applied.
    TEST_CASE("CRI001 ArchetypeInstantiator: multi pass visibility applied to entity and transform") {
        Realm r; auto a=entity(); a.is_visible=false; a.elements.push_back(element("Transform",20001,"{}")); a.elements[0].is_visible=false; many(r,{a}); auto* live=r.get_entity_by_id(a.id); REQUIRE(live); CHECK_FALSE(live->is_visible()); REQUIRE(live->get_transform()); CHECK_FALSE(live->get_transform()->is_visible());
    }

    // QA-006 teaching: Reflected YAML position must update the actual live Transform through the registered Property setter.
    TEST_CASE("CRI001 ArchetypeInstantiator: multi pass position applied through reflection") {
        Realm r; auto a=entity(); a.elements.push_back(element("Transform",20001,"{position: {x: 3, y: 4, z: 5}}")); many(r,{a}); auto* live=r.get_entity_by_id(a.id); REQUIRE(live); REQUIRE(live->get_transform()); auto p=live->get_transform()->get_position(); CHECK(p.x==doctest::Approx(3)); CHECK(p.y==doctest::Approx(4)); CHECK(p.z==doctest::Approx(5));
    }

    // QA-006 teaching: Hierarchy linking occurs after entity creation, allowing a child to precede its parent in authored order.
    TEST_CASE("CRI001 ArchetypeInstantiator: hierarchy resolved even when child precedes parent") {
        Realm r; auto a=entity(11,"Parent"); auto b=entity(12,"Child"); b.parent_id=a.id; many(r,{b,a}); auto* parent=r.get_entity_by_id(a.id); auto* child=r.get_entity_by_id(b.id); REQUIRE(parent); REQUIRE(child); CHECK(child->get_parent()==parent); REQUIRE(parent->get_children().size()==1); CHECK(parent->get_children()[0]==child);
    }

    // QA-006 teaching: Missing parent GUID does not crash linking or discard the child; the entity remains a root.
    TEST_CASE("CRI001 ArchetypeInstantiator: missing parent leaves entity root") {
        Realm r; auto a=entity(); a.parent_id=id(99); many(r,{a}); auto* live=r.get_entity_by_id(a.id); REQUIRE(live); CHECK(live->get_parent()==nullptr); CHECK(live->is_root());
    }
}
} // namespace coverage_batch_001
} // namespace

namespace {
namespace coverage_batch_003 {
namespace {
using namespace EditorCri;
void instantiate_one(Realm& r,EntityArchetype a){register_types();EnumRegistry::register_all_enums();InitContext c{};ArchetypeInstantiator::instantiate(a,&r,c);}
Sprite2D* sprite(Realm& r,const char* data){auto a=entity();a.elements.push_back(element("Sprite2D",20001,data));instantiate_one(r,a);auto* live=r.get_entity_by_id(a.id);REQUIRE(live);auto* s=live->get_element<Sprite2D>();REQUIRE(s);return s;}
}
TEST_SUITE("EditorCRI003_ArchetypeInstantiator") {
    // QA-006 teaching: Single-path YAML Vector3 conversion must apply position, scale and rotation to the same live Transform.
    TEST_CASE("CRI003 ArchetypeInstantiator: single transform applies all three vector properties") {
        Realm r;auto a=entity();a.elements.push_back(element("Transform",20001,"{position: {x: 1, y: 2, z: 3}, scale: {x: 2, y: 3, z: 4}, rotation: {x: 0, y: 0, z: 0}}"));instantiate_one(r,a);auto* t=r.get_entity_by_id(a.id)->get_transform();REQUIRE(t);CHECK(t->get_position().y==2);CHECK(t->get_scale().z==4);CHECK(t->get_rotation().x==0);
    }

    // QA-006 teaching: New Sprite2D receives its authored element ID and owning entity rather than a default generated identity.
    TEST_CASE("CRI003 ArchetypeInstantiator: new sprite receives authored ID and owner") {
        Realm r;auto* s=sprite(r,"{name: Sprite, texture_path: ''}");CHECK(s->get_id()==id(20001));CHECK(s->get_owner()==r.get_entity_by_id(id(10001)));CHECK(s->get_texture()==nullptr);
    }

    // QA-006 teaching: Sprite offset and pivot use typed Vector2 reflection, not scalar approximations.
    TEST_CASE("CRI003 ArchetypeInstantiator: sprite offset and pivot applied as Vector2") {
        Realm r;auto* s=sprite(r,"{offset: {x: 3, y: -2}, pivot: {x: 0.25, y: 0.75}}");CHECK(s->offset.x==3);CHECK(s->offset.y==-2);CHECK(s->pivot.x==doctest::Approx(.25));CHECK(s->pivot.y==doctest::Approx(.75));
    }

    // QA-006 teaching: Color reflection must preserve all four tint channels, including alpha, on the new sprite.
    TEST_CASE("CRI003 ArchetypeInstantiator: sprite color applied as four independent channels") {
        Realm r;auto* s=sprite(r,"{color: {r: 0.2, g: 0.4, b: 0.6, a: 0.8}}");CHECK(s->color.r==doctest::Approx(.2));CHECK(s->color.g==doctest::Approx(.4));CHECK(s->color.b==doctest::Approx(.6));CHECK(s->color.a==doctest::Approx(.8));
    }

    // QA-006 teaching: Sprite scalar integer and boolean properties have distinct setter types and must not be dropped.
    TEST_CASE("CRI003 ArchetypeInstantiator: sprite float integer and boolean properties applied") {
        Realm r;auto* s=sprite(r,"{local_rotation: 35.5, sorting_layer: -2, flip_h: true, flip_v: true, use_entity_rotation: true}");CHECK(s->local_rotation==doctest::Approx(35.5));CHECK(s->sorting_layer==-2);CHECK(s->flip_h);CHECK(s->flip_v);CHECK(s->use_entity_rotation);
    }

    // QA-006 teaching: Registered camera projection enum and active state must be interpreted through reflection, not raw string copying.
    TEST_CASE("CRI003 ArchetypeInstantiator: camera enum and active flag applied through reflection") {
        Realm r;auto a=entity();a.elements.push_back(element("Camera",20002,"{projection_mode: Orthographic, active: true, orthographic_size: 12}"));instantiate_one(r,a);auto* cam=r.get_entity_by_id(a.id)->get_element<Camera>();REQUIRE(cam);CHECK(cam->get_projection_mode()==ProjectionMode::Orthographic);CHECK(cam->get_is_active());CHECK(cam->get_orthographic_size()==12);
    }

    // QA-006 teaching: A second BoxCollider must remain a distinct authored instance with its own ID, not overwrite the default.
    TEST_CASE("CRI003 ArchetypeInstantiator: second collider receives independent authored ID") {
        Realm r;auto a=entity();a.elements={element("BoxCollider",20001,"{}"),element("BoxCollider",20002,"{}")};instantiate_one(r,a);auto* live=r.get_entity_by_id(a.id);REQUIRE(live);CHECK(live->get_element_by_id(id(20001))!=nullptr);CHECK(live->get_element_by_id(id(20002))!=nullptr);CHECK(live->get_element_by_id(id(20001))!=live->get_element_by_id(id(20002)));
    }

    // QA-006 teaching: Multi-pass instantiation should create more than one distinct component type on the same entity.
    TEST_CASE("CRI003 ArchetypeInstantiator: multi pass creates collider and sprite in same entity") {
        register_types();InitContext c{};Realm r;auto a=entity();a.elements={element("BoxCollider",20001,"{}"),element("Sprite2D",20002,"{sorting_layer: 7}")};ArchetypeInstantiator::instantiate_realm({a},&r,c);auto* live=r.get_entity_by_id(a.id);REQUIRE(live);CHECK(live->get_element_by_id(id(20001))!=nullptr);auto* s=live->get_element<Sprite2D>();REQUIRE(s);CHECK(s->get_id()==id(20002));CHECK(s->sorting_layer==7);
    }

    // QA-006 teaching: Passing a null Realm to diagnostic output must be safe and identify the absence without dereferencing it.
    TEST_CASE("CRI003 ArchetypeInstantiator: debug output identifies null realm without dereference") {
        CoutCapture out;ArchetypeInstantiator::print_all_entity_ids(nullptr,"missing");CHECK(out.str().find("missing")!=std::string::npos);CHECK(out.str().find("nullptr")!=std::string::npos);
    }

    // QA-006 teaching: Diagnostic output on a populated Realm must report real identities and labels rather than a cached placeholder.
    TEST_CASE("CRI003 ArchetypeInstantiator: debug output lists real realm IDs and names") {
        Realm r;r.create_entity(id(11),"Alpha");r.create_entity(id(12),"Beta");CoutCapture out;ArchetypeInstantiator::print_all_entity_ids(&r,"fixture");auto s=out.str();CHECK(s.find("contains 2 entities")!=std::string::npos);CHECK(s.find("Alpha")!=std::string::npos);CHECK(s.find("ID: 12")!=std::string::npos);
    }
}
} // namespace coverage_batch_003
} // namespace

#include <Editor/ArchetypeFactory.h>
namespace {
namespace cri007_instantiator {
using namespace EditorCri;

TEST_SUITE("EditorCRI007_ArchetypeInstantiator") {
    // QA-006 teaching: Both single and multi entry points must return safely for null Realm pointers; no entity creation can occur.
    TEST_CASE("CRI007 ArchetypeInstantiator: null realm accepts single and multiple authored requests safely") {
        register_types(); InitContext c{}; auto a=entity(); a.elements.push_back(element()); CHECK_NOTHROW(ArchetypeInstantiator::instantiate(a,nullptr,c)); CHECK_NOTHROW(ArchetypeInstantiator::instantiate_realm({a},nullptr,c));
    }

    // QA-006 teaching: Single-path visibility must agree with multi-pass creation for the same hidden EntityArchetype.
    TEST_CASE("CRI007 ArchetypeInstantiator: single entity visibility matches multi pass") {
        register_types(); InitContext c{}; Realm one,many; auto a=entity(); a.is_visible=false; ArchetypeInstantiator::instantiate(a,&one,c); ArchetypeInstantiator::instantiate_realm({a},&many,c); REQUIRE(one.get_entity_by_id(a.id)); REQUIRE(many.get_entity_by_id(a.id)); CHECK_FALSE(one.get_entity_by_id(a.id)->is_visible()); CHECK(one.get_entity_by_id(a.id)->is_visible()==many.get_entity_by_id(a.id)->is_visible());
    }

    // QA-006 teaching: An element can be hidden while its parent entity remains visible; their flags are not aliases.
    TEST_CASE("CRI007 ArchetypeInstantiator: single element visibility applied independently of entity") {
        register_types(); InitContext c{}; Realm r; auto a=entity(); a.elements.push_back(element("Transform",201,"{}")); a.elements[0].is_visible=false; ArchetypeInstantiator::instantiate(a,&r,c); auto* live=r.get_entity_by_id(a.id); REQUIRE(live); CHECK(live->is_visible()); CHECK_FALSE(live->get_transform()->is_visible());
    }

    // QA-006 teaching: Authored BoxCollider visibility is retained independently of other component flags.
    TEST_CASE("CRI007 ArchetypeInstantiator: single collider authored visibility retained") {
        register_types(); InitContext c{}; Realm r; auto a=entity(); a.elements.push_back(element("BoxCollider",201,"{}")); a.elements[0].is_visible=false; ArchetypeInstantiator::instantiate(a,&r,c); auto* live=r.get_entity_by_id(a.id); REQUIRE(live); REQUIRE(live->get_element_by_id(id(201))); CHECK_FALSE(live->get_element_by_id(id(201))->is_visible());
    }

    // QA-006 teaching: Sprite2D visibility is also applied from the authored element, not reset by component construction.
    TEST_CASE("CRI007 ArchetypeInstantiator: single sprite authored visibility retained") {
        register_types(); InitContext c{}; Realm r; auto a=entity(); a.elements.push_back(element("Sprite2D",201,"{}")); a.elements[0].is_visible=false; ArchetypeInstantiator::instantiate(a,&r,c); auto* live=r.get_entity_by_id(a.id); REQUIRE(live); REQUIRE(live->get_element_by_id(id(201))); CHECK_FALSE(live->get_element_by_id(id(201))->is_visible());
    }

    // QA-006 teaching: Diagnostic logging should use the actual assigned component GUID, supporting debugging of instantiated snapshots.
    TEST_CASE("CRI007 ArchetypeInstantiator: debug logs report actual created element ID") {
        register_types(); InitContext c{}; Realm r; auto a=entity(); a.elements.push_back(element("Transform",201,"{}")); CoutCapture out; ArchetypeInstantiator::instantiate(a,&r,c); CHECK(out.str().find("Live Element 'Transform' created with ID: 201")!=std::string::npos);
    }

    // QA-006 teaching: An archetype produced from reflected defaults roundtrips its Transform and BoxCollider IDs without duplication.
    TEST_CASE("CRI007 ArchetypeInstantiator: single factory archetype round trips default collider and transform IDs") {
        register_types(); EnumRegistry::register_all_enums(); InitContext c{}; Realm r; auto a=ArchetypeFactory::create_entity_archetype("Roundtrip"); ArchetypeInstantiator::instantiate(a,&r,c); auto* live=r.get_entity_by_id(a.id); REQUIRE(live); REQUIRE(a.elements.size()==2); CHECK(live->get_element_by_id(a.elements[0].id)==live->get_transform()); CHECK(live->get_element_by_id(a.elements[1].id)!=nullptr);
    }

    // QA-006 teaching: Multi-pass Sprite2D conversion preserves vector pivot and Color tint from YAML in a single entity.
    TEST_CASE("CRI007 ArchetypeInstantiator: multi pass applies authored sprite pivot and tint") {
        register_types(); InitContext c{}; Realm r; auto a=entity(); a.elements.push_back(element("Sprite2D",201,"{pivot: {x: 0.2, y: 0.8}, color: {r: 0.1, g: 0.2, b: 0.3, a: 0.4}}")); ArchetypeInstantiator::instantiate_realm({a},&r,c); auto* live=r.get_entity_by_id(a.id); REQUIRE(live); auto* s=live->get_element<Sprite2D>(); REQUIRE(s); CHECK(s->pivot.x==doctest::Approx(.2)); CHECK(s->color.a==doctest::Approx(.4));
    }

    // QA-006 teaching: An unregistered component must not prevent subsequent registered elements from being instantiated.
    TEST_CASE("CRI007 ArchetypeInstantiator: multi pass skips unknown components but applies later known element") {
        register_types(); InitContext c{}; Realm r; auto a=entity(); a.elements={element("CRI007Unknown",201,"{}"),element("Transform",202,"{position: {x: 2, y: 3, z: 4}}")}; ArchetypeInstantiator::instantiate_realm({a},&r,c); auto* live=r.get_entity_by_id(a.id); REQUIRE(live); CHECK(live->get_element_by_id(id(201))==nullptr); CHECK(live->get_transform()->get_position().z==4);
    }

    // QA-006 teaching: Applying a component's authored ID must not overwrite the containing entity's stable identity.
    TEST_CASE("CRI007 ArchetypeInstantiator: single path preserves entity ID after reflected component ID") {
        register_types(); InitContext c{}; Realm r; auto a=entity(11); a.elements.push_back(element("Transform",201,"{name: Authored}")); ArchetypeInstantiator::instantiate(a,&r,c); auto* live=r.get_entity_by_id(id(11)); REQUIRE(live); CHECK(live->get_transform()->get_id()==id(201)); CHECK(live->get_transform()->get_name()=="Authored");
    }
}
}
}

#include <Salix/assets/AssetManager.h>
#include <Salix/ecs/Sprite2D.h>
namespace {
using namespace EditorCri;
struct TexturedInstantiation {
    RenderProbe renderer; AssetManager assets; InitContext init{}; Realm realm;
    TexturedInstantiation(){register_types();assets.initialize(&renderer);init.asset_manager=&assets;}
    Sprite2D* run(const char* yaml,bool multi){
        auto a=entity(11);auto s=element("Sprite2D",21,yaml);s.owner_id=a.id;a.elements.push_back(s);
        if(multi)ArchetypeInstantiator::instantiate_realm({a},&realm,init);
        else ArchetypeInstantiator::instantiate(a,&realm,init);
        auto* live=realm.get_entity_by_id(id(11));REQUIRE(live);auto* sprite=live->get_element<Sprite2D>();REQUIRE(sprite);return sprite;
    }
};
}
TEST_SUITE("EditorCRI009_ArchetypeInstantiator") {
    using namespace EditorCri;
    // QA-006 teaching: An authored YAML id property is read-only metadata and cannot replace the single-path component ID.
    TEST_CASE("CRI009 ArchetypeInstantiator: single authored ID property cannot overwrite metadata identity") {
        TexturedInstantiation f;auto* s=f.run("{id: 999, name: Sprite, texture_path: 'a.png'}",false);CHECK(s->get_id()==id(21));CHECK(s->get_name()=="Sprite");
    }

    // QA-006 teaching: The same protection must hold for multi-path construction; reflected user data cannot forge identities.
    TEST_CASE("CRI009 ArchetypeInstantiator: multi authored ID property cannot overwrite metadata identity") {
        TexturedInstantiation f;auto* s=f.run("{id: 999, name: Sprite, texture_path: 'a.png'}",true);CHECK(s->get_id()==id(21));CHECK(s->get_name()=="Sprite");
    }

    // QA-006 teaching: Loaded texture dimensions are derived from the actual fixture texture instead of trusting a writable YAML width/height.
    TEST_CASE("CRI009 ArchetypeInstantiator: single sprite dimensions derive from actual loaded texture") {
        TexturedInstantiation f;auto* s=f.run("{texture_path: 'a.png', width: 5, height: 9}",false);REQUIRE(s->get_texture());CHECK(s->get_texture_width()==80);CHECK(s->get_texture_height()==40);
    }

    // QA-006 teaching: Multi-pass sprite creation also uses loaded image geometry for its dimensions.
    TEST_CASE("CRI009 ArchetypeInstantiator: multi sprite dimensions derive from actual loaded texture") {
        TexturedInstantiation f;auto* s=f.run("{texture_path: 'a.png', width: 5, height: 9}",true);REQUIRE(s->get_texture());CHECK(s->get_texture_width()==80);CHECK(s->get_texture_height()==40);
    }

    // QA-006 teaching: Malformed authored read-only width/height must be ignored by single-path texture initialization.
    TEST_CASE("CRI009 ArchetypeInstantiator: single sprite ignores malformed read-only dimensions") {
        TexturedInstantiation f;auto* s=f.run("{texture_path: 'a.png', width: [bad], height: bad}",false);CHECK(s->get_texture_width()==80);CHECK(s->get_texture_height()==40);
    }

    // QA-006 teaching: Multi-pass handling similarly disregards malformed read-only image dimensions.
    TEST_CASE("CRI009 ArchetypeInstantiator: multi sprite ignores malformed read-only dimensions") {
        TexturedInstantiation f;auto* s=f.run("{texture_path: 'a.png', width: [bad], height: bad}",true);CHECK(s->get_texture_width()==80);CHECK(s->get_texture_height()==40);
    }

    // QA-006 teaching: Single path must load the texture and still apply independent offset and sorting order metadata.
    TEST_CASE("CRI009 ArchetypeInstantiator: single sprite applies texture offset and sorting alongside load") {
        TexturedInstantiation f;auto* s=f.run("{texture_path: 'a.png', offset: {x: 2,y: 3}, sorting_layer: -5}",false);CHECK(s->get_texture()!=nullptr);CHECK(s->offset.x==2);CHECK(s->sorting_layer==-5);
    }

    // QA-006 teaching: Multi-pass texture loading must preserve authored pivot and flip flags alongside image binding.
    TEST_CASE("CRI009 ArchetypeInstantiator: multi sprite applies texture pivot and flip alongside load") {
        TexturedInstantiation f;auto* s=f.run("{texture_path: 'a.png', pivot: {x: 0.2,y: 0.8}, flip_h: true}",true);CHECK(s->get_texture()!=nullptr);CHECK(s->pivot.y==doctest::Approx(.8));CHECK(s->flip_h);
    }

    // QA-006 teaching: Two separately authored sprites can request one texture path but still have independent entity/element identities.
    TEST_CASE("CRI009 ArchetypeInstantiator: same texture path shared across independently authored entities") {
        TexturedInstantiation f;auto a=entity(11),b=entity(12);a.elements.push_back(element("Sprite2D",21,"{texture_path: 'shared.png'}"));b.elements.push_back(element("Sprite2D",22,"{texture_path: 'shared.png'}"));ArchetypeInstantiator::instantiate_realm({a,b},&f.realm,f.init);auto* sa=f.realm.get_entity_by_id(id(11))->get_element<Sprite2D>();auto* sb=f.realm.get_entity_by_id(id(12))->get_element<Sprite2D>();REQUIRE(sa);REQUIRE(sb);REQUIRE(sa->get_texture());CHECK(sa->get_texture()==sb->get_texture());CHECK(f.renderer.texture_loads==1);
    }

    // QA-006 teaching: An empty texture path must not manufacture a texture resource or dimensions from placeholder data.
    TEST_CASE("CRI009 ArchetypeInstantiator: empty path cannot create mock texture or fake dimensions") {
        TexturedInstantiation f;auto* s=f.run("{texture_path: '', width: 80, height: 40}",true);CHECK(s->get_texture()==nullptr);CHECK(s->get_texture_width()==0);CHECK(s->get_texture_height()==0);CHECK(f.renderer.texture_loads==0);
    }
}

namespace {
using namespace EditorCri;
struct CameraInstantiationParity {
    InitContext init{};
    Realm single, multiple;
    EntityArchetype authored=entity(11,"Camera owner");
    CameraInstantiationParity(const char* yaml) {
        register_types();
        EnumRegistry::register_all_enums();
        auto camera=element("Camera",21,yaml);
        camera.owner_id=authored.id;
        authored.elements.push_back(camera);
    }
    void instantiate_both() {
        ArchetypeInstantiator::instantiate(authored,&single,init);
        ArchetypeInstantiator::instantiate_realm({authored},&multiple,init);
    }
    Camera* get(Realm& realm) {
        auto* owner=realm.get_entity_by_id(id(11));
        REQUIRE(owner);
        auto* camera=dynamic_cast<Camera*>(owner->get_element_by_id(id(21)));
        REQUIRE(camera);
        return camera;
    }
};
}
TEST_SUITE("EditorCRI029_ArchetypeInstantiator") {
    using namespace EditorCri;
    // QA-006 teaching: Both single and multiple creation routes interpret a registered Orthographic enum name identically.
    TEST_CASE("CRI029 ArchetypeInstantiator: both creation pathways accept registered orthographic projection") {
        CameraInstantiationParity f("{projection_mode: Orthographic, orthographic_size: 12, active: true}");
        f.instantiate_both();
        for(auto* realm:{&f.single,&f.multiple}) {
            auto* camera=f.get(*realm);
            CHECK(camera->get_projection_mode()==ProjectionMode::Orthographic);
            CHECK(camera->get_orthographic_size()==12);
            CHECK(camera->get_is_active());
        }
    }
    // QA-006 teaching: Registered Perspective enum values must similarly roundtrip through the two instantiation algorithms.
    TEST_CASE("CRI029 ArchetypeInstantiator: both creation pathways accept registered perspective projection") {
        CameraInstantiationParity f("{projection_mode: Perspective, field_of_view: 75}");
        f.instantiate_both();
        for(auto* realm:{&f.single,&f.multiple}) {
            auto* camera=f.get(*realm);
            CHECK(camera->get_projection_mode()==ProjectionMode::Perspective);
            CHECK(camera->get_field_of_view()==75);
        }
    }
    // QA-006 teaching: An unrecognized projection enum name leaves the default while other valid camera properties still apply.
    TEST_CASE("CRI029 ArchetypeInstantiator: unknown enum name preserves default while valid sibling fields apply") {
        CameraInstantiationParity f("{projection_mode: NotAProjection, orthographic_size: 14, field_of_view: 65}");
        const auto before=YAML::Dump(f.authored.elements[0].data);
        f.instantiate_both();
        for(auto* realm:{&f.single,&f.multiple}) {
            auto* camera=f.get(*realm);
            CHECK(camera->get_projection_mode()==ProjectionMode::Perspective);
            CHECK(camera->get_orthographic_size()==14);
            CHECK(camera->get_field_of_view()==65);
        }
        CHECK(YAML::Dump(f.authored.elements[0].data)==before);
    }
    // QA-006 teaching: Numeric-looking text is not a registered scoped enum name and cannot inject an arbitrary projection value.
    TEST_CASE("CRI029 ArchetypeInstantiator: numeric text cannot inject unregistered scoped enum values") {
        CameraInstantiationParity f("{projection_mode: 99, field_of_view: 55}");
        f.instantiate_both();
        for(auto* realm:{&f.single,&f.multiple}) {
            auto* camera=f.get(*realm);
            CHECK(camera->get_projection_mode()==ProjectionMode::Perspective);
            CHECK(camera->get_field_of_view()==55);
        }
    }
    // QA-006 teaching: Malformed read-only matrix fields must not override computed camera matrices or block ordinary fields.
    TEST_CASE("CRI029 ArchetypeInstantiator: malformed read-only matrices are ignored by both creation pathways") {
        CameraInstantiationParity f("{projection_mode: Orthographic, view_matrix: [bad], projection_matrix: invalid}");
        CHECK_NOTHROW(f.instantiate_both());
        for(auto* realm:{&f.single,&f.multiple}) {
            auto* camera=f.get(*realm);
            CHECK(camera->get_projection_mode()==ProjectionMode::Orthographic);
            CHECK(camera->get_view_matrix()[3][3]==doctest::Approx(1.f));
        }
    }
}

TEST_SUITE("EditorCRI040_ArchetypeInstantiator") {
    using namespace EditorCri;

    // QA-006 teaching: Malformed writable camera scalars leave defaults intact while valid sibling properties continue applying.
    TEST_CASE("CRI040 ArchetypeInstantiator: malformed writable scalar retains default while valid camera fields apply") {
        CameraInstantiationParity f("{field_of_view: [bad], projection_mode: Orthographic, orthographic_size: 17}");
        const auto before=YAML::Dump(f.authored.elements[0].data);
        REQUIRE_NOTHROW(f.instantiate_both());
        for(auto* realm:{&f.single,&f.multiple}) {
            auto* camera=f.get(*realm);
            CHECK(camera->get_field_of_view()==doctest::Approx(45.f));
            CHECK(camera->get_projection_mode()==ProjectionMode::Orthographic);
            CHECK(camera->get_orthographic_size()==doctest::Approx(17.f));
        }
        CHECK(YAML::Dump(f.authored.elements[0].data)==before);
    }

    // QA-006 teaching: An invalid YAML enum node must be isolated from valid sibling fields rather than cancel the whole camera.
    TEST_CASE("CRI040 ArchetypeInstantiator: malformed enum node does not block valid sibling properties") {
        CameraInstantiationParity f("{projection_mode: [Perspective], field_of_view: 63, orthographic_size: 13}");
        const auto before=YAML::Dump(f.authored.elements[0].data);
        REQUIRE_NOTHROW(f.instantiate_both());
        for(auto* realm:{&f.single,&f.multiple}) {
            auto* camera=f.get(*realm);
            CHECK(camera->get_projection_mode()==ProjectionMode::Perspective);
            CHECK(camera->get_field_of_view()==doctest::Approx(63.f));
            CHECK(camera->get_orthographic_size()==doctest::Approx(13.f));
        }
        CHECK(YAML::Dump(f.authored.elements[0].data)==before);
    }

    // QA-006 teaching: Malformed transform scale must retain its default without discarding a valid authored position.
    TEST_CASE("CRI040 ArchetypeInstantiator: malformed transform scale preserves default and valid position") {
        register_types();
        InitContext init{};
        auto a=entity(11,"Owner");
        a.elements.push_back(element("Transform",21,"{scale: {x: bad, y: 2, z: 3}, position: {x: 4, y: 5, z: 6}}"));
        const auto before=YAML::Dump(a.elements[0].data);
        Realm single,multi;
        REQUIRE_NOTHROW(ArchetypeInstantiator::instantiate(a,&single,init));
        REQUIRE_NOTHROW(ArchetypeInstantiator::instantiate_realm({a},&multi,init));
        for(auto* realm:{&single,&multi}) {
            auto* owner=realm->get_entity_by_id(id(11));
            REQUIRE(owner);
            auto* transform=owner->get_transform();
            REQUIRE(transform);
            CHECK(transform->get_id()==id(21));
            CHECK(transform->get_scale().x==doctest::Approx(1.f));
            CHECK(transform->get_scale().y==doctest::Approx(1.f));
            CHECK(transform->get_scale().z==doctest::Approx(1.f));
            CHECK(transform->get_position().x==doctest::Approx(4.f));
            CHECK(transform->get_position().y==doctest::Approx(5.f));
            CHECK(transform->get_position().z==doctest::Approx(6.f));
        }
        CHECK(YAML::Dump(a.elements[0].data)==before);
    }

    // QA-006 teaching: Missing, null or non-map payloads skip property application safely, retaining component construction defaults.
    TEST_CASE("CRI040 ArchetypeInstantiator: absent null and nonmapping property payloads preserve component defaults") {
        CameraInstantiationParity f("{}");
        SUBCASE("absent") {f.authored.elements[0].data.reset(YAML::Node());}
        SUBCASE("null") {f.authored.elements[0].data.reset(YAML::Load("null"));}
        SUBCASE("scalar") {f.authored.elements[0].data.reset(YAML::Load("invalid"));}
        SUBCASE("sequence") {f.authored.elements[0].data.reset(YAML::Load("[1, 2]"));}
        const auto before=YAML::Dump(f.authored.elements[0].data);
        REQUIRE_NOTHROW(f.instantiate_both());
        for(auto* realm:{&f.single,&f.multiple}) {
            auto* camera=f.get(*realm);
            CHECK(camera->get_field_of_view()==doctest::Approx(45.f));
            CHECK(camera->get_orthographic_size()==doctest::Approx(10.f));
            CHECK(camera->get_projection_mode()==ProjectionMode::Perspective);
        }
        CHECK(YAML::Dump(f.authored.elements[0].data)==before);
    }

    // QA-006 teaching: One malformed component must not stop later entities from being created or their hierarchy connected.
    TEST_CASE("CRI040 ArchetypeInstantiator: malformed component does not interrupt later entity or hierarchy creation") {
        register_types();
        EnumRegistry::register_all_enums();
        InitContext init{};
        auto a=entity(11,"Parent"),b=entity(12,"Child");
        a.elements.push_back(element("Camera",21,"{field_of_view: broken}"));
        b.parent_id=a.id;
        b.elements.push_back(element("Transform",22,"{position: {x: 3, y: 4, z: 5}}"));
        Realm realm;
        REQUIRE_NOTHROW(ArchetypeInstantiator::instantiate_realm({a,b},&realm,init));
        auto* parent=realm.get_entity_by_id(id(11));
        auto* child=realm.get_entity_by_id(id(12));
        REQUIRE(parent);
        REQUIRE(child);
        auto* camera=dynamic_cast<Camera*>(parent->get_element_by_id(id(21)));
        REQUIRE(camera);
        CHECK(camera->get_field_of_view()==doctest::Approx(45.f));
        CHECK(child->get_parent()==parent);
        REQUIRE(child->get_transform());
        CHECK(child->get_transform()->get_id()==id(22));
        CHECK(child->get_transform()->get_position().x==doctest::Approx(3.f));
    }
}

namespace {
using namespace EditorCri;

// Observe the real Camera lifecycle without replacing reflection, entity
// registration, or the actual Camera initialization behavior.
struct CameraLoadProbe : Camera {
    int loads=0;
    std::vector<SimpleGuid> initialization_ids;
    SimpleGuid loaded_owner=SimpleGuid::invalid();
    float loaded_fov=0;
    Vector3 loaded_position{0,0,0};

    void initialize() override {
        initialization_ids.push_back(get_id());
        Camera::initialize();
    }

    void on_load(const InitContext& context) override {
        ++loads;
        loaded_fov=get_field_of_view();
        if (auto* owning_entity=get_owner()) {
            loaded_owner=owning_entity->get_id();
            if (auto* transform=owning_entity->get_transform())
                loaded_position=transform->get_position();
        }
        Camera::on_load(context);
    }
};

struct CameraConstructorGuard {
    CameraConstructorGuard() {
        register_types();
        ByteMirror::register_constructor("Camera",[]()->Element* {return new CameraLoadProbe;});
    }
    ~CameraConstructorGuard() {
        ByteMirror::register_constructor("Camera",[]()->Element* {return new Camera;});
    }
};
}

TEST_SUITE("EditorCRI042_ArchetypeInstantiator") {
    using namespace EditorCri;

    // QA-006 teaching: Camera component initialization must run once after authored sibling fields are applied, in both creation paths.
    TEST_CASE("CRI042 ArchetypeInstantiator: both paths load authored camera exactly once after sibling properties") {
        CameraConstructorGuard constructor;
        InitContext context{};
        auto a=entity(11,"Owner");
        // Deliberately place the camera before the authored transform.
        a.elements.push_back(element("Camera",21,"{field_of_view: 68}"));
        a.elements.push_back(element("Transform",22,"{position: {x: 4, y: 5, z: 6}}"));
        Realm single,multiple;
        ArchetypeInstantiator::instantiate(a,&single,context);
        ArchetypeInstantiator::instantiate_realm({a},&multiple,context);
        for(auto* realm:{&single,&multiple}) {
            auto* owner=realm->get_entity_by_id(id(11));
            REQUIRE(owner);
            auto* camera=dynamic_cast<CameraLoadProbe*>(owner->get_element_by_id(id(21)));
            REQUIRE(camera);
            CHECK(camera->loads==1);
            CHECK(camera->loaded_owner==id(11));
            CHECK(camera->loaded_fov==doctest::Approx(68.f));
            CHECK(camera->loaded_position.x==doctest::Approx(4.f));
            CHECK(camera->loaded_position.y==doctest::Approx(5.f));
            CHECK(camera->loaded_position.z==doctest::Approx(6.f));
        }
    }

    // QA-006 teaching: Initialization must see the final authored component GUID, not a temporary default constructor identity.
    TEST_CASE("CRI042 ArchetypeInstantiator: component initialization sees authored identity in both paths") {
        CameraConstructorGuard constructor;
        InitContext context{};
        auto a=entity(11,"Owner");
        a.elements.push_back(element("Camera",4294967317ULL,"{field_of_view: 60}"));
        Realm single,multiple;
        ArchetypeInstantiator::instantiate(a,&single,context);
        ArchetypeInstantiator::instantiate_realm({a},&multiple,context);
        for(auto* realm:{&single,&multiple}) {
            auto* owner=realm->get_entity_by_id(id(11));
            REQUIRE(owner);
            auto* camera=dynamic_cast<CameraLoadProbe*>(owner->get_element_by_id(id(4294967317ULL)));
            REQUIRE(camera);
            REQUIRE_FALSE(camera->initialization_ids.empty());
            for(const auto& observed:camera->initialization_ids)
                CHECK(observed==id(4294967317ULL));
            CHECK(camera->get_owner()==owner);
            CHECK(camera->loads==1);
        }
    }
}

namespace {
using namespace EditorCri;

// ByteMirror's registry stores mutable TypeInfo values, exposed through a
// const view. For these serial tests only, temporarily substitute the
// descriptor of a real Camera property. Restore it before leaving the case;
// do not change production registries, setters, or instantiator code.
struct ProjectionDescriptorGuard {
    TypeInfo incomplete_metadata;
    Property* property=nullptr;
    PropertyType saved_type=PropertyType::EnumClass;
    const TypeInfo* saved_metadata=nullptr;

    ProjectionDescriptorGuard() {
        register_types();
        const auto* info=ByteMirror::get_type_info_by_name("Camera");
        REQUIRE(info);
        auto& properties=const_cast<TypeInfo*>(info)->properties;
        for(auto& candidate:properties) {
            if(candidate.name=="projection_mode") {
                property=&candidate;
                break;
            }
        }
        REQUIRE(property);
        saved_type=property->type;
        saved_metadata=property->contained_type_info;
    }

    ~ProjectionDescriptorGuard() {
        if(property) {
            property->type=saved_type;
            property->contained_type_info=saved_metadata;
        }
    }
    ProjectionDescriptorGuard(const ProjectionDescriptorGuard&)=delete;
    ProjectionDescriptorGuard& operator=(const ProjectionDescriptorGuard&)=delete;
};
}

TEST_SUITE("EditorCRI043_ArchetypeInstantiator") {
    using namespace EditorCri;

    // QA-006 teaching: Integer-backed non-scoped Enum descriptors accept a valid integral value in both pathways.
    TEST_CASE("CRI043 ArchetypeInstantiator: integer enum descriptor applies valid value in both paths") {
        CameraInstantiationParity f("{projection_mode: 1, field_of_view: 64}");
        ProjectionDescriptorGuard descriptor;
        REQUIRE(static_cast<int>(ProjectionMode::Orthographic)==1);
        descriptor.property->type=PropertyType::Enum;
        descriptor.property->contained_type_info=nullptr;
        const auto before=YAML::Dump(f.authored.elements[0].data);
        f.instantiate_both();
        for(auto* realm:{&f.single,&f.multiple}) {
            auto* camera=f.get(*realm);
            CHECK(camera->get_projection_mode()==ProjectionMode::Orthographic);
            CHECK(camera->get_field_of_view()==doctest::Approx(64.f));
        }
        CHECK(YAML::Dump(f.authored.elements[0].data)==before);
    }

    // QA-006 teaching: A scoped EnumClass with incomplete type metadata must retain its default and never guess a value.
    TEST_CASE("CRI043 ArchetypeInstantiator: scoped enum without complete metadata retains default") {
        CameraInstantiationParity f("{projection_mode: Orthographic, field_of_view: 67}");
        ProjectionDescriptorGuard descriptor;
        REQUIRE(descriptor.property->type==PropertyType::EnumClass);
        SUBCASE("no contained type") {
            descriptor.property->contained_type_info=nullptr;
        }
        SUBCASE("contained type without type index") {
            REQUIRE_FALSE(descriptor.incomplete_metadata.type_index.has_value());
            descriptor.property->contained_type_info=&descriptor.incomplete_metadata;
        }
        SUBCASE("type index without registered enum") {
            descriptor.incomplete_metadata.type_index=typeid(ProjectionDescriptorGuard);
            REQUIRE(EnumRegistry::get_enum_data_as_ptr(*descriptor.incomplete_metadata.type_index)==nullptr);
            descriptor.property->contained_type_info=&descriptor.incomplete_metadata;
        }
        f.instantiate_both();
        for(auto* realm:{&f.single,&f.multiple}) {
            auto* camera=f.get(*realm);
            CHECK(camera->get_projection_mode()==ProjectionMode::Perspective);
            CHECK(camera->get_field_of_view()==doctest::Approx(67.f));
        }
    }

    // QA-006 teaching: Unsupported aggregate class/struct descriptors must not call scalar setters using a generic placeholder type.
    TEST_CASE("CRI043 ArchetypeInstantiator: unsupported aggregate descriptors do not invoke scalar setter") {
        CameraInstantiationParity f("{projection_mode: {value: 1}, orthographic_size: 16}");
        ProjectionDescriptorGuard descriptor;
        SUBCASE("Class") {descriptor.property->type=PropertyType::Class;}
        SUBCASE("Struct") {descriptor.property->type=PropertyType::Struct;}
        // Seed a non-default value to detect an accidental generic int-zero
        // setter call, while preserving the actual Camera construction path.
        struct SeededCameraGuard {
            SeededCameraGuard() {
                ByteMirror::register_constructor("Camera",[]()->Element* {
                    auto* camera=new Camera;
                    camera->set_projection_mode(ProjectionMode::Orthographic);
                    return camera;
                });
            }
            ~SeededCameraGuard() {
                ByteMirror::register_constructor("Camera",[]()->Element* {return new Camera;});
            }
        } constructor;
        f.instantiate_both();
        for(auto* realm:{&f.single,&f.multiple}) {
            auto* camera=f.get(*realm);
            CHECK(camera->get_projection_mode()==ProjectionMode::Orthographic);
            CHECK(camera->get_orthographic_size()==doctest::Approx(16.f));
        }
    }
}

#include <streambuf>
#include <ios>

namespace {
using namespace EditorCri;
enum class EmptyProjection053 {};
struct RejectDiagnostic053 : std::streambuf {
    int writes=0;
    std::streamsize xsputn(const char*,std::streamsize) override {++writes;return 0;}
    int_type overflow(int_type) override {++writes;return traits_type::eof();}
};
struct DiagnosticSinkGuard053 {
    RejectDiagnostic053 sink;
    std::streambuf* previous=std::cerr.rdbuf();
    std::ios::iostate mask=std::cerr.exceptions();
    std::ios::iostate state=std::cerr.rdstate();
    DiagnosticSinkGuard053() {
        REQUIRE(std::cerr.good());
        std::cerr.rdbuf(&sink);
        std::cerr.exceptions(std::ios::badbit|std::ios::failbit);
    }
    ~DiagnosticSinkGuard053() {
        std::cerr.exceptions(std::ios::goodbit);
        std::cerr.rdbuf(previous);
        std::cerr.clear(state);
        std::cerr.exceptions(mask);
    }
};
}

TEST_SUITE("EditorCRI053_ArchetypeInstantiator") {
    using namespace EditorCri;
    // QA-006 teaching: A registered but empty enum-name table has no valid mapping; preserve default and still apply a valid sibling.
    TEST_CASE("CRI053 ArchetypeInstantiator: registered empty enum table leaves default and applies sibling values") {
        CameraInstantiationParity f("{projection_mode: Orthographic, field_of_view: 71}");
        ProjectionDescriptorGuard descriptor;
        EnumRegistry::register_enum(typeid(EmptyProjection053),EnumRegistry::EnumData{});
        descriptor.incomplete_metadata.type_index=typeid(EmptyProjection053);
        descriptor.property->contained_type_info=&descriptor.incomplete_metadata;
        const auto* names=EnumRegistry::get_enum_data_as_ptr(typeid(EmptyProjection053));
        REQUIRE(names);
        REQUIRE(names->value_to_string.empty());
        f.instantiate_both();
        for(auto* realm:{&f.single,&f.multiple}) {
            CHECK(f.get(*realm)->get_projection_mode()==ProjectionMode::Perspective);
            CHECK(f.get(*realm)->get_field_of_view()==doctest::Approx(71.f));
        }
    }

    // QA-006 teaching: Diagnostic sink failure is propagated rather than silently masked; a new preview rebuild can recover afterward.
    TEST_CASE("CRI053 ArchetypeInstantiator: unavailable diagnostic sink propagates failure and fresh preview can recover") {
        CameraInstantiationParity f("{projection_mode: [broken], field_of_view: 72}");
        bool multiple=false;
        SUBCASE("single entity") {}
        SUBCASE("multiple entities") {multiple=true;}
        bool propagated=false;
        int failed_writes=0;
        {
            // Exercise exceptional exit from the existing YAML catch handler
            // using the same ostream boundary as the RealmLoader tests.
            DiagnosticSinkGuard053 guard;
            try {
                if(multiple)
                    ArchetypeInstantiator::instantiate_realm({f.authored},&f.multiple,f.init);
                else
                    ArchetypeInstantiator::instantiate(f.authored,&f.single,f.init);
            } catch(const std::ios_base::failure&) {
                propagated=true;
            }
            failed_writes=guard.sink.writes;
        }
        CHECK(propagated);
        CHECK(failed_writes>0);
        CHECK(std::cerr.good());
        CameraInstantiationParity repaired("{projection_mode: Orthographic, field_of_view: 72}");
        repaired.instantiate_both();
        for(auto* realm:{&repaired.single,&repaired.multiple}) {
            CHECK(repaired.get(*realm)->get_projection_mode()==ProjectionMode::Orthographic);
            CHECK(repaired.get(*realm)->get_field_of_view()==doctest::Approx(72.f));
        }
    }
}
