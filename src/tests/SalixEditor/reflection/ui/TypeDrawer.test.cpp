// Tests for Editor/reflection/ui/TypeDrawer.
#include "../../fixtures/HeadlessGuiFixtures.h"
#include <Editor/reflection/ui/TypeDrawer.h>
#include <Salix/reflection/PropertyHandle.h>
namespace {
using namespace EditorCri;
struct HandleProbe:PropertyHandle{
    PropertyValue value; int reads=0,writes=0;
    HandleProbe(Property p,PropertyValue v):PropertyHandle(p),value(std::move(v)){}
    PropertyValue get_value()const override {++const_cast<HandleProbe*>(this)->reads;return value;}
    void set_value(const PropertyValue& v)override{++writes;value=v;}
};
Property prop(PropertyType t,const char* n="Value"){Property p{};p.name=n;p.type=t;return p;}
void idle_draw(Property p,PropertyValue v){GuiFrame g;EditorContext c;HandleProbe h(p,v);bool changed=true;int verts=g.draw([&]{changed=TypeDrawer::draw_property(p.name.c_str(),h,&c);});CHECK(verts>0);CHECK_FALSE(changed);CHECK(h.reads>0);CHECK(h.writes==0);CHECK(h.value==v);}
void yaml_idle(PropertyType type,const char* yaml){GuiFrame g;auto n=YAML::Load(yaml);auto before=YAML::Dump(n);CHECK(g.draw([&]{TypeDrawer::draw_yaml_property(prop(type),n);})>0);CHECK(YAML::Dump(n)==before);}
}
TEST_SUITE("EditorCRI002_TypeDrawer") {
    TEST_CASE("CRI002 TypeDrawer: integer and read-only integer draw without mutation") {
        idle_draw(prop(PropertyType::Int),7); auto p=prop(PropertyType::Int);p.is_read_only=true;idle_draw(p,12);
    }

    TEST_CASE("CRI002 TypeDrawer: float draw keeps typed value") {
        idle_draw(prop(PropertyType::Float),2.5f);
    }

    TEST_CASE("CRI002 TypeDrawer: boolean draw keeps typed value") {
        idle_draw(prop(PropertyType::Bool),true);
    }

    TEST_CASE("CRI002 TypeDrawer: string modes preserve value without input") {
        idle_draw(prop(PropertyType::String),std::string("hello"));auto p=prop(PropertyType::String);p.hint=UIHint::MultilineText;idle_draw(p,std::string("line one\\nline two"));
    }

    TEST_CASE("CRI002 TypeDrawer: vector two and vector three typed editors") {
        idle_draw(prop(PropertyType::Vector2),Vector2(1,2));idle_draw(prop(PropertyType::Vector3),Vector3(1,2,3));
    }

    TEST_CASE("CRI002 TypeDrawer: color typed editor preserves RGBA") {
        idle_draw(prop(PropertyType::Color),Color(.2f,.3f,.4f,.5f));
    }

    TEST_CASE("CRI002 TypeDrawer: YAML scalar editors preserve properties") {
        yaml_idle(PropertyType::Int,"{Value: 7}");yaml_idle(PropertyType::Float,"{Value: 2.5}");yaml_idle(PropertyType::Bool,"{Value: true}");
    }

    TEST_CASE("CRI002 TypeDrawer: YAML string editor preserves input including long value") {
        GuiFrame g; auto n=YAML::Load("{}");n["Value"]=std::string(300,'x');auto before=YAML::Dump(n);CHECK(g.draw([&]{TypeDrawer::draw_yaml_property(prop(PropertyType::String),n);})>0);CHECK(YAML::Dump(n)==before);
    }

    TEST_CASE("CRI002 TypeDrawer: YAML vector and color editors preserve structured data") {
        yaml_idle(PropertyType::Vector2,"{Value: {x: 1, y: 2}}");yaml_idle(PropertyType::Vector3,"{Value: {x: 1, y: 2, z: 3}}");yaml_idle(PropertyType::Color,"{Value: {r: 0.1, g: 0.2, b: 0.3, a: 1}}");
    }

    TEST_CASE("CRI002 TypeDrawer: unsupported YAML type and registered drawer lookup") {
        GuiFrame g;auto n=YAML::Load("{Value: 3}");auto before=YAML::Dump(n);CHECK(g.draw([&]{TypeDrawer::draw_yaml_property(prop(PropertyType::Rect),n);})>0);CHECK(YAML::Dump(n)==before);TypeDrawer::register_all_type_drawers();CHECK(static_cast<bool>(TypeDrawer::get_drawer(PropertyType::Int)));CHECK(static_cast<bool>(TypeDrawer::get_drawer(PropertyType::Vector3)));CHECK(static_cast<bool>(TypeDrawer::get_drawer(PropertyType::Class)));
    }
}

#include <Salix/reflection/EnumRegistry.h>
#include <Salix/ecs/Camera.h>
namespace {
template<class T> void draw_registered(PropertyType type, T value) {
    GuiFrame g; TypeDrawer::register_all_type_drawers();
    const T original=value; int reads=0,writes=0;
    auto p=prop(type); p.get_data=[&](void*)->void*{++reads;return &value;};
    p.set_data=[&](void*,void* v){++writes;value=*static_cast<T*>(v);};
    CHECK(g.draw([&]{TypeDrawer::get_drawer(type)(p,nullptr);})>0);
    CHECK(reads==1); CHECK(writes==0); CHECK(value==original);
}
}
TEST_SUITE("EditorCRI006_TypeDrawer") {
    using namespace EditorCri;
    TEST_CASE("CRI006 TypeDrawer: registered scalar drawers read without editing") {
        draw_registered(PropertyType::Int,9); draw_registered(PropertyType::Float,3.25f); draw_registered(PropertyType::Bool,true);
    }

    TEST_CASE("CRI006 TypeDrawer: registered vector drawers preserve live coordinates") {
        draw_registered(PropertyType::Vector2,Vector2(3,4)); draw_registered(PropertyType::Vector3,Vector3(1,2,3));
    }

    TEST_CASE("CRI006 TypeDrawer: registered color drawer preserves live channels") {
        draw_registered(PropertyType::Color,Color(.1f,.2f,.3f,.4f));
    }

    TEST_CASE("CRI006 TypeDrawer: registered string drawer safely displays long live value") {
        draw_registered(PropertyType::String,std::string(600,'x'));
    }

    TEST_CASE("CRI006 TypeDrawer: registered matrix drawer reads four columns") {
        draw_registered(PropertyType::GlmMat4,glm::mat4(2.0f));
    }

    TEST_CASE("CRI006 TypeDrawer: plain enum drawer keeps registered projection selection") {
        EnumRegistry::register_all_enums(); TypeInfo info{}; info.type_index=typeid(ProjectionMode); auto p=prop(PropertyType::Enum); p.contained_type_info=&info; idle_draw(p,static_cast<int>(ProjectionMode::Orthographic));
    }

    TEST_CASE("CRI006 TypeDrawer: enum class drawer keeps registered selection") {
        EnumRegistry::register_all_enums(); TypeInfo info{}; info.type_index=typeid(ProjectionMode); auto p=prop(PropertyType::EnumClass); p.contained_type_info=&info; idle_draw(p,static_cast<int>(ProjectionMode::Perspective));
    }

    TEST_CASE("CRI006 TypeDrawer: missing enum metadata does not dereference null") {
        idle_draw(prop(PropertyType::Enum),0); idle_draw(prop(PropertyType::EnumClass),0);
    }

    TEST_CASE("CRI006 TypeDrawer: enum type without type index remains read-only fallback") {
        TypeInfo info{}; auto p=prop(PropertyType::EnumClass); p.contained_type_info=&info; idle_draw(p,1);
    }

    TEST_CASE("CRI006 TypeDrawer: all file hints preserve paths without opening a dialog") {
        for(auto hint:{UIHint::ImageFile,UIHint::AudioFile,UIHint::TextFile,UIHint::SourceFile,UIHint::FilePath}){auto p=prop(PropertyType::String);p.hint=hint;idle_draw(p,std::string("Assets/fixture.txt"));}
    }
}

#include <Salix/math/Point.h>
namespace {
using namespace EditorCri;
template<class F> void click_drawn_item(GuiFrame& g,F draw) {
    ImVec2 center{};
    auto frame=[&]{g.draw([&]{draw(); auto a=ImGui::GetItemRectMin(),b=ImGui::GetItemRectMax(); center=ImVec2((a.x+b.x)*.5f,(a.y+b.y)*.5f);});};
    frame(); frame();
    ImGui::GetIO().AddMousePosEvent(center.x,center.y); frame();
    ImGui::GetIO().AddMouseButtonEvent(0,true); frame();
    ImGui::GetIO().AddMouseButtonEvent(0,false); frame();
}
void nested_draw(PropertyType kind) {
    GuiFrame g; TypeDrawer::register_all_type_drawers();
    int value=17,reads=0,writes=0;
    TypeInfo nested{}; auto child=prop(PropertyType::Int,"Child");
    child.get_data=[&](void*)->void*{++reads;return &value;};
    child.set_data=[&](void*,void*){++writes;};
    nested.properties.push_back(child);
    auto outer=prop(kind,"Nested"); outer.contained_type_info=&nested;
    CHECK(g.draw([&]{TypeDrawer::get_drawer(kind)(outer,nullptr);})>0);
    CHECK(reads==1); CHECK(writes==0); CHECK(value==17);
}
void registered_enum_idle(PropertyType kind) {
    GuiFrame g; EnumRegistry::register_all_enums(); TypeDrawer::register_all_type_drawers();
    TypeInfo info{}; info.type_index=typeid(ProjectionMode);
    int value=static_cast<int>(ProjectionMode::Perspective),writes=0;
    auto p=prop(kind); p.contained_type_info=&info;
    p.get_data=[&](void*)->void*{return &value;};
    p.set_data=[&](void*,void*){++writes;};
    CHECK(g.draw([&]{TypeDrawer::get_drawer(kind)(p,nullptr);})>0);
    CHECK(value==static_cast<int>(ProjectionMode::Perspective)); CHECK(writes==0);
}
} // namespace
TEST_SUITE("EditorCRI007_TypeDrawer") {
    using namespace EditorCri;
    TEST_CASE("CRI007 TypeDrawer: checkbox interaction changes typed handle exactly once") {
        GuiFrame g; EditorContext c; HandleProbe h(prop(PropertyType::Bool),false); int changes=0; click_drawn_item(g,[&]{if(TypeDrawer::draw_property("Value",h,&c))++changes;}); CHECK(std::get<bool>(h.value)); CHECK(h.writes==1); CHECK(changes==1);
    }

    TEST_CASE("CRI007 TypeDrawer: YAML checkbox interaction writes selected value") {
        GuiFrame g; auto n=YAML::Load("{Value: false, other: 7}"); auto p=prop(PropertyType::Bool); click_drawn_item(g,[&]{TypeDrawer::draw_yaml_property(p,n);}); CHECK(n["Value"].as<bool>()); CHECK(n["other"].as<int>()==7);
    }

    TEST_CASE("CRI007 TypeDrawer: registered checkbox setter receives selected value") {
        GuiFrame g; TypeDrawer::register_all_type_drawers(); bool value=false; int writes=0; auto p=prop(PropertyType::Bool); p.get_data=[&](void*)->void*{return &value;}; p.set_data=[&](void*,void* v){value=*static_cast<bool*>(v);++writes;}; click_drawn_item(g,[&]{TypeDrawer::get_drawer(PropertyType::Bool)(p,nullptr);}); CHECK(value); CHECK(writes==1);
    }

    TEST_CASE("CRI007 TypeDrawer: registered Point drawer reads both integer coordinates") {
        draw_registered(PropertyType::Point,Point{5,-3});
    }

    TEST_CASE("CRI007 TypeDrawer: registered Class drawer recurses to reflected child") {
        nested_draw(PropertyType::Class);
    }

    TEST_CASE("CRI007 TypeDrawer: registered Struct drawer recurses to reflected child") {
        nested_draw(PropertyType::Struct);
    }

    TEST_CASE("CRI007 TypeDrawer: registered Enum drawer displays registered names") {
        registered_enum_idle(PropertyType::Enum);
    }

    TEST_CASE("CRI007 TypeDrawer: registered EnumClass drawer displays registered names") {
        registered_enum_idle(PropertyType::EnumClass);
    }

    TEST_CASE("CRI007 TypeDrawer: missing YAML fields do not become persisted defaults without edits") {
        GuiFrame g; auto n=YAML::Load("{Other: 3}"); g.draw([&]{for(auto t:{PropertyType::Int,PropertyType::Float,PropertyType::Bool,PropertyType::String,PropertyType::Vector2,PropertyType::Vector3,PropertyType::Color})TypeDrawer::draw_yaml_property(prop(t,std::to_string((int)t).c_str()),n);}); CHECK(n.size()==1); CHECK(n["Other"].as<int>()==3);
    }

    TEST_CASE("CRI007 TypeDrawer: matrix handle read-only fallback does not call setter") {
        GuiFrame g; EditorContext c; HandleProbe h(prop(PropertyType::GlmMat4),glm::mat4(2)); CHECK(g.draw([&]{CHECK_FALSE(TypeDrawer::draw_property("Matrix",h,&c));})>0); CHECK(h.writes==0); CHECK(std::get<glm::mat4>(h.value)==glm::mat4(2));
    }
}


namespace {
using namespace EditorCri;
template<class F> void drag_widget(GuiFrame& g,F draw) {
    ImVec2 center{};
    auto frame=[&]{g.draw([&]{draw();auto a=ImGui::GetItemRectMin(),b=ImGui::GetItemRectMax();center=ImVec2((a.x+b.x)*.5f,(a.y+b.y)*.5f);});};
    frame();frame();const ImVec2 start=center;
    ImGui::GetIO().AddMousePosEvent(start.x,start.y);frame();
    ImGui::GetIO().AddMouseButtonEvent(0,true);frame();
    ImGui::GetIO().AddMousePosEvent(start.x+60,start.y);frame();
    ImGui::GetIO().AddMouseButtonEvent(0,false);frame();
}
void file_button(UIHint hint){
    GuiFrame g; EditorContext c; auto p=prop(PropertyType::String);p.hint=hint;
    HandleProbe h(p,std::string("Assets/example.txt"));int changes=0;
    // The inspector uses hidden labels; keep the browse button within the allotted width.
    click_drawn_item(g,[&]{if(TypeDrawer::draw_property("##Value",h,&c))++changes;});
    CHECK(changes==1);CHECK(h.writes==0);CHECK(std::get<std::string>(h.value)=="Assets/example.txt");
}
template<class T> void edit_registered_number(PropertyType type,T initial){
    GuiFrame g;TypeDrawer::register_all_type_drawers();T value=initial;int writes=0;
    // The registry uses InputInt/InputFloat. InputFloat has no step button by default.
    auto p=prop(type,"##RegisteredValue");
    p.get_data=[&](void*)->void*{return &value;};
    p.set_data=[&](void*,void* ptr){value=*static_cast<T*>(ptr);++writes;};
    ImVec2 input{};
    auto frame=[&]{g.draw([&]{
        TypeDrawer::get_drawer(type)(p,nullptr);
        auto a=ImGui::GetItemRectMin(),b=ImGui::GetItemRectMax();
        input=ImVec2(a.x+30.f,(a.y+b.y)*.5f);
    });};
    frame();frame();
    auto& io=ImGui::GetIO();
    io.AddMousePosEvent(input.x,input.y);frame();
    io.AddMouseButtonEvent(0,true);frame();
    io.AddMouseButtonEvent(0,false);frame();
    io.AddKeyEvent(ImGuiMod_Ctrl,true);io.AddKeyEvent(ImGuiKey_A,true);frame();
    io.AddKeyEvent(ImGuiKey_A,false);io.AddKeyEvent(ImGuiMod_Ctrl,false);frame();
    io.AddInputCharactersUTF8("42");frame();
    io.AddKeyEvent(ImGuiKey_Enter,true);frame();
    io.AddKeyEvent(ImGuiKey_Enter,false);frame();
    CHECK(value==static_cast<T>(42));CHECK(writes>0);
}
}
TEST_SUITE("EditorCRI009_TypeDrawer") {
    using namespace EditorCri;
    TEST_CASE("CRI009 TypeDrawer: image file button requests selection without rewriting path") {
        file_button(UIHint::ImageFile);
    }

    TEST_CASE("CRI009 TypeDrawer: audio file button requests selection without rewriting path") {
        file_button(UIHint::AudioFile);
    }

    TEST_CASE("CRI009 TypeDrawer: source file button requests selection without rewriting path") {
        file_button(UIHint::SourceFile);
    }

    TEST_CASE("CRI009 TypeDrawer: generic file button requests selection without rewriting path") {
        file_button(UIHint::FilePath);
    }

    TEST_CASE("CRI009 TypeDrawer: text file button requests selection without rewriting path") {
        file_button(UIHint::TextFile);
    }

    TEST_CASE("CRI009 TypeDrawer: integer drag writes typed value") {
        GuiFrame g;EditorContext c;HandleProbe h(prop(PropertyType::Int),7);drag_widget(g,[&]{TypeDrawer::draw_property("Value",h,&c);});CHECK(std::get<int>(h.value)>7);CHECK(h.writes>0);
    }

    TEST_CASE("CRI009 TypeDrawer: float drag writes typed value") {
        GuiFrame g;EditorContext c;HandleProbe h(prop(PropertyType::Float),2.f);drag_widget(g,[&]{TypeDrawer::draw_property("Value",h,&c);});CHECK(std::get<float>(h.value)>2);CHECK(h.writes>0);
    }

    TEST_CASE("CRI009 TypeDrawer: registered integer drag calls live setter") {
        edit_registered_number(PropertyType::Int,3);
    }

    TEST_CASE("CRI009 TypeDrawer: registered float drag calls live setter") {
        edit_registered_number(PropertyType::Float,1.f);
    }

    TEST_CASE("CRI009 TypeDrawer: read-only integer remains unchanged under drag") {
        GuiFrame g;EditorContext c;auto p=prop(PropertyType::Int);p.is_read_only=true;HandleProbe h(p,19);drag_widget(g,[&]{TypeDrawer::draw_property("Value",h,&c);});CHECK(std::get<int>(h.value)==19);CHECK(h.writes==0);
    }
}

#include <Salix/serialization/YamlConverters.h>
namespace {
using namespace EditorCri;
// Select the first component of a composite widget rather than the label/group centre.
template<class F> void drag_first_component(GuiFrame& g,F draw) {
    ImVec2 point{};
    auto frame=[&]{g.draw([&]{draw();auto a=ImGui::GetItemRectMin();point=ImVec2(a.x+20,a.y+ImGui::GetFrameHeight()*.5f);});};
    frame();frame();const auto start=point;
    auto& io=ImGui::GetIO();io.AddMousePosEvent(start.x,start.y);frame();
    io.AddMouseButtonEvent(0,true);frame();io.AddMousePosEvent(start.x+55,start.y);frame();
    io.AddMouseButtonEvent(0,false);frame();
}
template<class F> void replace_text(GuiFrame& g,F draw,const char* text) {
    ImVec2 input{};
    auto frame=[&]{g.draw([&]{draw();auto a=ImGui::GetItemRectMin();input=ImVec2(a.x+20,a.y+ImGui::GetFrameHeight()*.5f);});};
    frame();frame();auto& io=ImGui::GetIO();io.AddMousePosEvent(input.x,input.y);frame();io.AddMouseButtonEvent(0,true);frame();io.AddMouseButtonEvent(0,false);frame();
    io.AddKeyEvent(ImGuiMod_Ctrl,true);io.AddKeyEvent(ImGuiKey_A,true);frame();
    io.AddKeyEvent(ImGuiKey_A,false);io.AddKeyEvent(ImGuiMod_Ctrl,false);frame();
    io.AddInputCharactersUTF8(text);frame();
}
template<class T> T registered_vector(PropertyType type,T value){
    GuiFrame g;TypeDrawer::register_all_type_drawers();int writes=0;
    auto p=prop(type,"##Vector");p.get_data=[&](void*)->void*{return &value;};p.set_data=[&](void*,void* v){value=*static_cast<T*>(v);++writes;};
    drag_first_component(g,[&]{TypeDrawer::get_drawer(type)(p,nullptr);});
    CHECK(writes>0);return value;
}
}
TEST_SUITE("EditorCRI011_TypeDrawer") {
    using namespace EditorCri;
    TEST_CASE("CRI011 TypeDrawer: handle Vector2 drag edits first coordinate only") {
        GuiFrame g;EditorContext c;HandleProbe h(prop(PropertyType::Vector2),Vector2(1,2));drag_first_component(g,[&]{TypeDrawer::draw_property("##Vector",h,&c);});auto v=std::get<Vector2>(h.value);CHECK(v.x>1);CHECK(v.y==2);CHECK(h.writes>0);
    }

    TEST_CASE("CRI011 TypeDrawer: handle Vector3 drag preserves other coordinates") {
        GuiFrame g;EditorContext c;HandleProbe h(prop(PropertyType::Vector3),Vector3(1,2,3));drag_first_component(g,[&]{TypeDrawer::draw_property("##Vector",h,&c);});auto v=std::get<Vector3>(h.value);CHECK(v.x>1);CHECK(v.y==2);CHECK(v.z==3);CHECK(h.writes>0);
    }

    TEST_CASE("CRI011 TypeDrawer: registered Vector2 drag calls typed setter") {
        auto v=registered_vector(PropertyType::Vector2,Vector2(1,2));CHECK(v.x>1);CHECK(v.y==2);
    }

    TEST_CASE("CRI011 TypeDrawer: registered Vector3 drag calls typed setter") {
        auto v=registered_vector(PropertyType::Vector3,Vector3(1,2,3));CHECK(v.x>1);CHECK(v.y==2);CHECK(v.z==3);
    }

    TEST_CASE("CRI011 TypeDrawer: YAML integer drag persists edited scalar") {
        GuiFrame g;auto n=YAML::Load("{Value: 3, other: 8}");auto p=prop(PropertyType::Int);drag_first_component(g,[&]{TypeDrawer::draw_yaml_property(p,n);});CHECK(n["Value"].as<int>()>3);CHECK(n["other"].as<int>()==8);
    }

    TEST_CASE("CRI011 TypeDrawer: YAML float drag persists edited scalar") {
        GuiFrame g;auto n=YAML::Load("{Value: 2.5}");auto p=prop(PropertyType::Float);drag_first_component(g,[&]{TypeDrawer::draw_yaml_property(p,n);});CHECK(n["Value"].as<float>()>2.5f);
    }

    TEST_CASE("CRI011 TypeDrawer: YAML Vector2 drag persists structured coordinates") {
        GuiFrame g;auto n=YAML::Load("{Value: {x: 1,y: 2}}");auto p=prop(PropertyType::Vector2);drag_first_component(g,[&]{TypeDrawer::draw_yaml_property(p,n);});auto v=n["Value"].as<Vector2>();CHECK(v.x>1);CHECK(v.y==2);
    }

    TEST_CASE("CRI011 TypeDrawer: YAML Vector3 drag preserves other coordinates") {
        GuiFrame g;auto n=YAML::Load("{Value: {x: 1,y: 2,z: 3}}");auto p=prop(PropertyType::Vector3);drag_first_component(g,[&]{TypeDrawer::draw_yaml_property(p,n);});auto v=n["Value"].as<Vector3>();CHECK(v.x>1);CHECK(v.y==2);CHECK(v.z==3);
    }

    TEST_CASE("CRI011 TypeDrawer: plain string handle records typed text entry") {
        GuiFrame g;EditorContext c;HandleProbe h(prop(PropertyType::String),std::string("old"));replace_text(g,[&]{TypeDrawer::draw_property("##Text",h,&c);},"new value");CHECK(std::get<std::string>(h.value)=="new value");CHECK(h.writes>0);
    }

    TEST_CASE("CRI011 TypeDrawer: YAML string edit changes only requested field") {
        GuiFrame g;auto n=YAML::Load("{Value: old, other: retained}");auto p=prop(PropertyType::String);replace_text(g,[&]{TypeDrawer::draw_yaml_property(p,n);},"new value");CHECK(n["Value"].as<std::string>()=="new value");CHECK(n["other"].as<std::string>()=="retained");
    }
}

TEST_SUITE("EditorCRI013_TypeDrawer") {
    using namespace EditorCri;
    TEST_CASE("CRI013 TypeDrawer: registered string entry calls reflected setter") {
        GuiFrame g;TypeDrawer::register_all_type_drawers();std::string value="old";int writes=0;auto p=prop(PropertyType::String,"##Text");p.get_data=[&](void*)->void*{return &value;};p.set_data=[&](void*,void* v){value=*static_cast<std::string*>(v);++writes;};replace_text(g,[&]{TypeDrawer::get_drawer(p.type)(p,nullptr);},"new name");CHECK(value=="new name");CHECK(writes>0);
    }

    TEST_CASE("CRI013 TypeDrawer: registered point input updates first integer only") {
        GuiFrame g;TypeDrawer::register_all_type_drawers();Point value{5,-7};int writes=0;auto p=prop(PropertyType::Point,"##Point");p.get_data=[&](void*)->void*{return &value;};p.set_data=[&](void*,void* v){value=*static_cast<Point*>(v);++writes;};replace_text(g,[&]{TypeDrawer::get_drawer(p.type)(p,nullptr);},"42");CHECK(value.x==42);CHECK(value.y==-7);CHECK(writes>0);
    }

    TEST_CASE("CRI013 TypeDrawer: registered matrix edits last column without replacing other columns") {
        GuiFrame g;TypeDrawer::register_all_type_drawers();glm::mat4 value(1);int writes=0;auto p=prop(PropertyType::GlmMat4,"##Matrix");p.get_data=[&](void*)->void*{return &value;};p.set_data=[&](void*,void* v){value=*static_cast<glm::mat4*>(v);++writes;};drag_first_component(g,[&]{TypeDrawer::get_drawer(p.type)(p,nullptr);});CHECK(value[3][0]>0);CHECK(value[0][0]==1);CHECK(value[3][3]==1);CHECK(writes>0);
    }

    TEST_CASE("CRI013 TypeDrawer: multiline text edit updates handle") {
        GuiFrame g;EditorContext c;auto p=prop(PropertyType::String);p.hint=UIHint::MultilineText;HandleProbe h(p,std::string("old"));replace_text(g,[&]{TypeDrawer::draw_property("##Text",h,&c);},"new text");CHECK(std::get<std::string>(h.value)=="new text");CHECK(h.writes>0);
    }

    TEST_CASE("CRI013 TypeDrawer: registered nested class missing metadata draws fallback") {
        GuiFrame g;TypeDrawer::register_all_type_drawers();auto p=prop(PropertyType::Class);CHECK(g.draw([&]{TypeDrawer::get_drawer(p.type)(p,nullptr);})>0);CHECK(g.current->DisabledStackSize==0);
    }

    TEST_CASE("CRI013 TypeDrawer: registered nested struct missing metadata draws fallback") {
        GuiFrame g;TypeDrawer::register_all_type_drawers();auto p=prop(PropertyType::Struct);CHECK(g.draw([&]{TypeDrawer::get_drawer(p.type)(p,nullptr);})>0);CHECK(g.current->DisabledStackSize==0);
    }

    TEST_CASE("CRI013 TypeDrawer: nested unknown drawer does not prevent next supported field") {
        GuiFrame g;TypeDrawer::register_all_type_drawers();int value=9,reads=0;TypeInfo info{};auto p=prop(PropertyType::Int,"Valid");p.get_data=[&](void*)->void*{++reads;return &value;};p.set_data=[](void*,void*){};info.properties={prop(PropertyType::Rect,"Unsupported"),p};auto outer=prop(PropertyType::Class,"Nested");outer.contained_type_info=&info;CHECK(g.draw([&]{TypeDrawer::get_drawer(outer.type)(outer,nullptr);})>0);CHECK(reads==1);CHECK(value==9);
    }

    TEST_CASE("CRI013 TypeDrawer: unsupported handle point renders without setter") {
        GuiFrame g;EditorContext c;HandleProbe h(prop(PropertyType::Point),Point{4,5});CHECK(g.draw([&]{CHECK_FALSE(TypeDrawer::draw_property("Point",h,&c));})>0);CHECK(h.writes==0);CHECK(std::get<Point>(h.value).x==4);
    }

    TEST_CASE("CRI013 TypeDrawer: unsupported handle rect renders without setter") {
        GuiFrame g;EditorContext c;HandleProbe h(prop(PropertyType::Rect),Rect{});CHECK(g.draw([&]{CHECK_FALSE(TypeDrawer::draw_property("Rect",h,&c));})>0);CHECK(h.writes==0);
    }

    TEST_CASE("CRI013 TypeDrawer: file path hover never changes authored value") {
        GuiFrame g;EditorContext c;auto p=prop(PropertyType::String);p.hint=UIHint::FilePath;HandleProbe h(p,std::string("Assets/fixture.txt"));ImVec2 point{};auto frame=[&]{g.draw([&]{auto a=ImGui::GetCursorScreenPos();point=ImVec2(a.x+30,a.y+ImGui::GetFrameHeight()*.5f);CHECK_FALSE(TypeDrawer::draw_property("##Path",h,&c));});};frame();frame();ImGui::GetIO().AddMousePosEvent(point.x,point.y);frame();CHECK(h.writes==0);CHECK(std::get<std::string>(h.value)=="Assets/fixture.txt");
    }
}

namespace {
using namespace EditorCri;
enum class SparseEnum014 { First=10, Second=42 };
enum class UnregisteredEnum014 { First=0 };
template<class F> void select_second_combo(GuiFrame& g,F draw) {
    // Open the actual ImGui combo popup by its ID, then deliver real mouse input.
    auto frame=[&](bool open=false){g.draw([&]{
        if(open) ImGui::OpenPopupEx(ImHashStr("##ComboPopup",0,ImGui::GetID("##Sparse")),ImGuiPopupFlags_None);
        draw();
    });};
    frame();frame(true);frame();frame();
    REQUIRE(g.current->OpenPopupStack.Size==1);
    auto* popup=g.current->OpenPopupStack[0].Window;REQUIRE(popup);
    const float h=ImGui::GetTextLineHeight(), spacing=ImGui::GetStyle().ItemSpacing.y;
    ImVec2 pt(popup->DC.CursorStartPos.x+15,popup->DC.CursorStartPos.y+h+spacing+h*.5f);
    auto& io=ImGui::GetIO();io.AddMousePosEvent(pt.x,pt.y);frame();
    io.AddMouseButtonEvent(0,true);frame();io.AddMouseButtonEvent(0,false);frame();
}
struct SparseEnumFixture {
    GuiFrame gui; EditorContext context; TypeInfo info{}; Property p; int value=10,writes=0;
    explicit SparseEnumFixture(PropertyType type):p(prop(type,"##Sparse")){
        EnumRegistry::EnumData data;data.ordered_names={"First","Second"};data.value_to_string={{10,"First"},{42,"Second"}};
        EnumRegistry::register_enum(typeid(SparseEnum014),std::move(data));
        TypeDrawer::register_all_type_drawers();info.type_index=typeid(SparseEnum014);p.contained_type_info=&info;
        p.get_data=[&](void*)->void*{return &value;};p.set_data=[&](void*,void* v){value=*static_cast<int*>(v);++writes;};
    }
    void select_registered(){select_second_combo(gui,[&]{TypeDrawer::get_drawer(p.type)(p,nullptr);});}
};
void color_options014(){ImGui::SetColorEditOptions(ImGuiColorEditFlags_Float|ImGuiColorEditFlags_DisplayRGB|ImGuiColorEditFlags_InputRGB|ImGuiColorEditFlags_PickerHueBar);}
}
TEST_SUITE("EditorCRI014_TypeDrawer") {
    using namespace EditorCri;
    TEST_CASE("CRI014 TypeDrawer: registered sparse enum selects underlying value rather than index") {
        SparseEnumFixture f(PropertyType::Enum);f.select_registered();CHECK(f.value==42);CHECK(f.writes==1);
    }

    TEST_CASE("CRI014 TypeDrawer: registered sparse enum class selects underlying value rather than index") {
        SparseEnumFixture f(PropertyType::EnumClass);f.select_registered();CHECK(f.value==42);CHECK(f.writes==1);
    }

    TEST_CASE("CRI014 TypeDrawer: enum property handle selects underlying sparse value") {
        SparseEnumFixture f(PropertyType::Enum);HandleProbe h(f.p,10);select_second_combo(f.gui,[&]{TypeDrawer::draw_property("##Sparse",h,&f.context);});CHECK(std::get<int>(h.value)==42);CHECK(h.writes==1);
    }

    TEST_CASE("CRI014 TypeDrawer: enum class property handle selects underlying sparse value") {
        SparseEnumFixture f(PropertyType::EnumClass);HandleProbe h(f.p,10);select_second_combo(f.gui,[&]{TypeDrawer::draw_property("##Sparse",h,&f.context);});CHECK(std::get<int>(h.value)==42);CHECK(h.writes==1);
    }

    TEST_CASE("CRI014 TypeDrawer: registered enum absent registry is handled without exception") {
        SparseEnumFixture f(PropertyType::Enum);f.info.type_index=typeid(UnregisteredEnum014);CHECK_NOTHROW(f.gui.draw([&]{TypeDrawer::get_drawer(f.p.type)(f.p,nullptr);}));CHECK(f.writes==0);CHECK(f.value==10);
    }

    TEST_CASE("CRI014 TypeDrawer: registered enum class absent metadata never reads value") {
        SparseEnumFixture f(PropertyType::EnumClass);f.p.contained_type_info=nullptr;f.p.get_data=[](void*)->void*{FAIL("getter must not run");return nullptr;};CHECK_NOTHROW(f.gui.draw([&]{TypeDrawer::get_drawer(f.p.type)(f.p,nullptr);}));CHECK(f.writes==0);
    }

    TEST_CASE("CRI014 TypeDrawer: registered enum missing live storage cannot dereference null") {
        SparseEnumFixture f(PropertyType::Enum);f.p.get_data=[](void*)->void*{return nullptr;};CHECK_NOTHROW(f.gui.draw([&]{TypeDrawer::get_drawer(f.p.type)(f.p,nullptr);}));CHECK(f.writes==0);
    }

    TEST_CASE("CRI014 TypeDrawer: registered RGBA editor writes modified channel to live setter") {
        GuiFrame g;TypeDrawer::register_all_type_drawers();Color c(.2f,.3f,.4f,.5f);int writes=0;auto p=prop(PropertyType::Color,"##RGBA");p.get_data=[&](void*)->void*{return &c;};p.set_data=[&](void*,void* v){c=*static_cast<Color*>(v);++writes;};color_options014();drag_first_component(g,[&]{TypeDrawer::get_drawer(p.type)(p,nullptr);});CHECK(c.r>.2f);CHECK(c.g==doctest::Approx(.3));CHECK(c.a==doctest::Approx(.5));CHECK(writes>0);
    }

    TEST_CASE("CRI014 TypeDrawer: handle color edit persists typed RGBA without changing alpha") {
        GuiFrame g;EditorContext ctx;HandleProbe h(prop(PropertyType::Color),Color(.2f,.3f,.4f,.5f));color_options014();drag_first_component(g,[&]{TypeDrawer::draw_property("##RGBA",h,&ctx);});auto c=std::get<Color>(h.value);CHECK(c.r>.2f);CHECK(c.a==doctest::Approx(.5));CHECK(h.writes>0);
    }

    TEST_CASE("CRI014 TypeDrawer: YAML color editor writes edited channel and retains sibling fields") {
        GuiFrame g;auto n=YAML::Load("{Value: {r: 0.2,g: 0.3,b: 0.4,a: 0.5}, other: 7}");color_options014();drag_first_component(g,[&]{TypeDrawer::draw_yaml_property(prop(PropertyType::Color),n);});auto c=n["Value"].as<Color>();CHECK(c.r>.2f);CHECK(c.a==doctest::Approx(.5));CHECK(n["other"].as<int>()==7);
    }
}

#include <stdexcept>
namespace {
using namespace EditorCri;

// A live property backend may reject a write. Keep the real drawer and
// widget interaction, and observe propagation at the PropertyHandle boundary.
struct RejectingStringHandle : HandleProbe {
    bool reject=true;
    int rejected_writes=0;
    RejectingStringHandle():HandleProbe(prop(PropertyType::String),std::string(96,'a')){}
    void set_value(const PropertyValue& next) override {
        if(reject) {
            ++rejected_writes;
            throw std::runtime_error("Fixture property write rejected");
        }
        HandleProbe::set_value(next);
    }
};
}

TEST_SUITE("EditorCRI051_TypeDrawer") {
    using namespace EditorCri;

    TEST_CASE("CRI051 TypeDrawer: rejected live string edit propagates and later edit succeeds") {
        GuiFrame g;
        EditorContext context;
        RejectingStringHandle handle;
        const auto original=std::get<std::string>(handle.value);
        int observed_errors=0;
        auto draw=[&] {
            // Catch inside the host frame, so the fixture can always End
            // its own window and complete ImGui's frame normally.
            try {
                TypeDrawer::draw_property("##Text",handle,&context);
            } catch(const std::runtime_error& e) {
                CHECK(std::string(e.what())=="Fixture property write rejected");
                ++observed_errors;
            }
        };
        replace_text(g,draw,"rejected text");
        CHECK(handle.rejected_writes>0);
        CHECK(observed_errors==handle.rejected_writes);
        CHECK(handle.writes==0);
        CHECK(std::get<std::string>(handle.value)==original);
        CHECK(g.current->DisabledStackSize==0);
        CHECK(g.current->StyleVarStack.Size==0);

        handle.reject=false;
        // Release the previous input's focus before starting a fresh edit.
        ImGui::ClearActiveID();
        replace_text(g,draw,"accepted text");
        CHECK(handle.writes>0);
        CHECK(std::get<std::string>(handle.value)=="accepted text");
        CHECK(observed_errors==handle.rejected_writes);
        CHECK(g.current->DisabledStackSize==0);
    }

    TEST_CASE("CRI051 TypeDrawer: malformed YAML string reports conversion failure and repaired field remains editable") {
        GuiFrame g;
        auto data=YAML::Load("{Value: [invalid, text], other: retained}");
        auto p=prop(PropertyType::String);
        const auto before=YAML::Dump(data);
        g.draw([&] {
            CHECK_THROWS_AS(TypeDrawer::draw_yaml_property(p,data),YAML::Exception);
        });
        CHECK(YAML::Dump(data)==before);
        CHECK(g.current->DisabledStackSize==0);
        CHECK(g.current->StyleVarStack.Size==0);

        data["Value"]=std::string(96,'b');
        replace_text(g,[&]{TypeDrawer::draw_yaml_property(p,data);},"repaired text");
        CHECK(data["Value"].as<std::string>()=="repaired text");
        CHECK(data["other"].as<std::string>()=="retained");
        CHECK(g.current->DisabledStackSize==0);
    }
}

TEST_SUITE("EditorCRI053_TypeDrawer") {
    using namespace EditorCri;

    TEST_CASE("CRI053 TypeDrawer: incompatible live string value propagates variant error and recovers") {
        GuiFrame g;
        EditorContext context;
        HandleProbe handle(prop(PropertyType::String),42);
        g.draw([&] {
            CHECK_THROWS_AS(TypeDrawer::draw_property("##Text",handle,&context),std::bad_variant_access);
        });
        CHECK(std::get<int>(handle.value)==42);
        CHECK(handle.writes==0);
        CHECK(g.current->StyleVarStack.Size==0);

        handle.value=std::string(600,'x');
        g.draw([&] {
            CHECK_FALSE(TypeDrawer::draw_property("##Text",handle,&context));
        });
        CHECK(std::get<std::string>(handle.value).size()==600);
        CHECK(handle.writes==0);
        replace_text(g,[&]{TypeDrawer::draw_property("##Text",handle,&context);},"replacement");
        CHECK(std::get<std::string>(handle.value)=="replacement");
        CHECK(handle.writes>0);
        CHECK(g.current->DisabledStackSize==0);
    }

    TEST_CASE("CRI053 TypeDrawer: editing missing YAML string creates only requested field") {
        GuiFrame g;
        auto data=YAML::Load("{other: retained}");
        const auto p=prop(PropertyType::String);
        g.draw([&]{TypeDrawer::draw_yaml_property(p,data);});
        CHECK(data.size()==1);
        const auto& original=data;
        CHECK_FALSE(static_cast<bool>(original["Value"]));
        const std::string replacement(200,'y');
        replace_text(g,[&]{TypeDrawer::draw_yaml_property(p,data);},replacement.c_str());
        REQUIRE(data["Value"]);
        CHECK(data["Value"].as<std::string>()==replacement);
        CHECK(data["other"].as<std::string>()=="retained");
        CHECK(data.size()==2);
        CHECK(g.current->DisabledStackSize==0);
    }
}
