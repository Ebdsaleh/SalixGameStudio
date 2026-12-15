// QA-006 educational contract: EditorCamera owns view/projection state, an editable Transform and optional ImGuiInputManager movement policy.
// Fixture-driven input and SDL resize notifications exercise authored camera behavior without asserting GPU pixel output.
// Planar authoring explicitly constrains editing to XY while preserving spatial pose for later restoration; invalid viewport height must not produce NaNs.
// Tests for Editor/camera/EditorCamera.
#ifndef IMGUI_DEFINE_MATH_OPERATORS
#define IMGUI_DEFINE_MATH_OPERATORS
#endif
#include "../fixtures/ArchetypeFixtures.h"
#include <Editor/camera/EditorCamera.h>
#include <Salix/ecs/Transform.h>
#include <Salix/events/sdl/SDLEvent.h>
#include <Salix/core/InitContext.h>
#include <cmath>
#include "../fixtures/RealmFixtures.h"
#include <Salix/input/ImGuiInputManager.h>

namespace {
namespace coverage_batch_001 {
namespace {
using namespace EditorCri;
bool finite_matrix(const glm::mat4& m){for(int c=0;c<4;++c)for(int r=0;r<4;++r)if(!std::isfinite(m[c][r]))return false;return true;}
}
TEST_SUITE("EditorCRI001_EditorCamera") {
    // QA-006 teaching: Initial perspective projection uses stable near/far clip defaults and finite matrix entries before any editor context exists.
    TEST_CASE("CRI001 EditorCamera: default clip planes and perspective") {
        EditorCamera c; CHECK(c.get_near_plane()==doctest::Approx(.1)); CHECK(c.get_far_plane()==doctest::Approx(1000)); CHECK(c.get_projection_mode()==ProjectionMode::Perspective); CHECK(finite_matrix(c.get_projection_matrix()));
    }

    // QA-006 teaching: Changing the near plane invalidates the cached perspective projection; the next getter must recalculate coefficients.
    TEST_CASE("CRI001 EditorCamera: near plane update invalidates projection") {
        EditorCamera c; auto a=c.get_projection_matrix(); c.set_near_plane(2); CHECK(c.get_near_plane()==2); CHECK(c.get_projection_matrix()[3][2]!=a[3][2]);
    }

    // QA-006 teaching: Near clip must remain strictly below far clip; rejecting a collision preserves the previous valid near value.
    TEST_CASE("CRI001 EditorCamera: far plane update and invalid near rejected") {
        EditorCamera c; c.set_far_plane(50); c.set_near_plane(50); CHECK(c.get_far_plane()==50); CHECK(c.get_near_plane()==doctest::Approx(.1));
    }

    // QA-006 teaching: Reject a far clip below the configured near value, keeping a usable original far plane.
    TEST_CASE("CRI001 EditorCamera: far plane below near rejected") {
        EditorCamera c; c.set_near_plane(2); c.set_far_plane(1); CHECK(c.get_far_plane()==1000); CHECK(c.get_near_plane()==2);
    }

    // QA-006 teaching: Orthographic size and viewport aspect must affect projection scale; doubling authored height halves the projected scale.
    TEST_CASE("CRI001 EditorCamera: orthographic mode and size alter matrix") {
        EditorCamera c; c.set_projection_mode(ProjectionMode::Orthographic); c.set_viewport_size(100,100); c.set_orthographic_size(10); CHECK(c.get_projection_mode()==ProjectionMode::Orthographic); CHECK(c.get_projection_matrix()[1][1]==doctest::Approx(.2)); c.set_orthographic_size(20); CHECK(c.get_projection_matrix()[1][1]==doctest::Approx(.1));
    }

    // QA-006 teaching: A zero-height offscreen viewport cannot define an aspect ratio, so preserve previous finite projection until a valid resize.
    TEST_CASE("CRI001 EditorCamera: viewport zero height preserves prior projection") {
        EditorCamera c; c.set_viewport_size(100,100); auto a=c.get_projection_matrix(); c.set_viewport_size(200,0); CHECK(c.get_projection_matrix()[0][0]==a[0][0]); c.set_viewport_size(200,100); CHECK(c.get_projection_matrix()[0][0]==doctest::Approx(a[0][0]/2));
    }

    // QA-006 teaching: WindowResizeEvent dispatch updates the aspect-driven projection without explicit direct setter calls.
    TEST_CASE("CRI001 EditorCamera: resize event updates aspect ratio") {
        EditorCamera c; c.set_viewport_size(100,100); auto a=c.get_projection_matrix(); WindowResizeEvent e(300,100); c.on_event(e); CHECK(c.get_projection_matrix()[0][0]==doctest::Approx(a[0][0]/3));
    }

    // QA-006 teaching: Repeated activate/deactivate calls must be idempotent and use the same active-state flag.
    TEST_CASE("CRI001 EditorCamera: activation transitions are idempotent") {
        EditorCamera c; CHECK(c.get_is_active()); c.deactivate(); c.deactivate(); CHECK_FALSE(c.get_is_active()); c.activate(); c.activate(); CHECK(c.get_is_active()); c.set_is_active(false); CHECK_FALSE(c.get_is_active());
    }

    // QA-006 teaching: Movement outside editor boundary limits clamps the camera and records which direction caused warning feedback.
    TEST_CASE("CRI001 EditorCamera: bounds clamp position and warning direction") {
        InitContext init{}; EditorContext ctx; ctx.init_context=&init; ctx.realm_settings.use_realm_bounds=true; ctx.realm_settings.realm_size=10; EditorCamera c; c.initialize(&ctx); c.get_transform()->set_position(20,2,-20); c.check_scene_bounds(); CHECK(c.get_should_draw_boundary_warning()); CHECK(c.get_boundary_violation_direction().x==1); CHECK(c.get_boundary_violation_direction().z==-1); CHECK(c.get_transform()->get_position().x==doctest::Approx(9)); CHECK(c.get_transform()->get_position().z==doctest::Approx(-9)); CHECK(c.get_transform()->get_position().y==2); c.check_scene_bounds(); CHECK_FALSE(c.get_should_draw_boundary_warning());
    }

    // QA-006 teaching: Focus establishes a reproducible camera position one unit away from the target without corrupting orientation.
    TEST_CASE("CRI001 EditorCamera: focus positions camera one unit from target") {
        EditorCamera c; c.get_transform()->set_position(0,0,0); c.focus_on(glm::vec3(0,0,10)); CHECK(c.get_transform()->get_position().z==doctest::Approx(9)); CHECK(finite_matrix(c.get_view_matrix())); c.focus_on(c.get_transform()->get_position().to_glm()); CHECK(c.get_transform()->get_position().z==doctest::Approx(9));
    }
}
} // namespace coverage_batch_001
} // namespace

namespace {
namespace coverage_batch_003 {
namespace {
using namespace EditorCri;
struct CameraInput:ImGuiInputManager {
    bool right=false,middle=false,shift=false,w=false,s=false,a=false,d=false,space=false,c=false,forward=false,backward=false;
    bool is_held_down(MouseButton b)const override{return b==MouseButton::Right?right:b==MouseButton::Middle?middle:false;}
    bool is_held_down(KeyCode k)const override{switch(k){case KeyCode::LeftShift:return shift;case KeyCode::W:return w;case KeyCode::S:return s;case KeyCode::A:return a;case KeyCode::D:return d;case KeyCode::Space:return space;case KeyCode::C:return c;default:return false;}}
    bool did_scroll(MouseScroll direction)override{return direction==MouseScroll::Forward?forward:backward;}
};
struct CameraFixture {GuiFrame gui; CameraInput input; InitContext init{};EditorContext ctx;EditorCamera cam;
    CameraFixture(){init.input_manager=&input;ctx.init_context=&init;cam.initialize(&ctx);cam.set_mouse_inside_scene(true);cam.set_2D_mode(true);cam.get_transform()->set_position(0,0,0);}
    void step(float x=100,float y=100){ImGui::GetIO().AddMousePosEvent(x,y);gui.frame([&]{cam.on_update(.016f);});}
    glm::vec3 pos(){return cam.get_transform()->get_position().to_glm();}
};
}
TEST_SUITE("EditorCRI003_EditorCamera") {
    // QA-006 teaching: Without initializing the context, calling update must not translate the camera or dereference an input service.
    TEST_CASE("CRI003 EditorCamera: update before initialize preserves position") {
        EditorCamera c;c.get_transform()->set_position(1,2,3);c.set_mouse_inside_scene(true);c.on_update(.1f);CHECK(c.get_transform()->get_position().x==1);
    }

    // QA-006 teaching: A missing ImGuiInputManager leaves camera movement unchanged rather than crashing.
    TEST_CASE("CRI003 EditorCamera: missing input safely skips movement") {
        InitContext i{};EditorContext ctx;ctx.init_context=&i;EditorCamera c;c.initialize(&ctx);c.set_mouse_inside_scene(true);c.get_transform()->set_position(1,2,3);c.on_update(.1f);CHECK(c.get_transform()->get_position().y==2);
    }

    // QA-006 teaching: Mouse outside the scene suppresses held movement keys and wheel zoom despite synthetic input state.
    TEST_CASE("CRI003 EditorCamera: mouse outside scene ignores held movement and zoom") {
        CameraFixture f;f.cam.set_mouse_inside_scene(false);f.input.right=true;f.input.w=true;f.input.forward=true;auto before=f.pos();f.step();CHECK(glm::length(f.pos()-before)==doctest::Approx(0));
    }

    // QA-006 teaching: In 2D editing, vertical up/down input moves in the intended planar direction.
    TEST_CASE("CRI003 EditorCamera: 2D movement follows up and down") {
        CameraFixture f;f.input.right=true;f.input.w=true;auto up=f.cam.get_transform()->get_up();f.step();CHECK(glm::dot(f.pos(),up)>0);f.input.w=false;f.input.s=true;f.step();CHECK(glm::length(f.pos())==doctest::Approx(0));
    }

    // QA-006 teaching: Held Shift multiplies horizontal navigation speed while the axis interpretation remains the same.
    TEST_CASE("CRI003 EditorCamera: shift accelerates horizontal movement") {
        CameraFixture f;f.input.right=true;f.input.d=true;f.step();float normal=glm::length(f.pos());REQUIRE(normal>0);f.cam.get_transform()->set_position(0,0,0);f.input.shift=true;f.step();CHECK(glm::length(f.pos())==doctest::Approx(normal*3));
    }

    // QA-006 teaching: Forward and reverse 3D navigation cancel when supplied equal elapsed movement, not leave cumulative drift.
    TEST_CASE("CRI003 EditorCamera: 3D forward and reverse movement cancel") {
        CameraFixture f;f.cam.set_2D_mode(false);f.input.right=true;f.input.w=true;f.step();CHECK(glm::length(f.pos())>0);f.input.w=false;f.input.s=true;f.step();CHECK(glm::length(f.pos())==doctest::Approx(0).epsilon(.001));
    }

    // QA-006 teaching: Perspective mouse wheel translates the camera toward/away from its target; opposite scroll should undo it.
    TEST_CASE("CRI003 EditorCamera: perspective wheel moves camera then reverses") {
        CameraFixture f;f.input.forward=true;f.step();float d=glm::length(f.pos());CHECK(d==doctest::Approx(.2));f.input.forward=false;f.input.backward=true;f.step();CHECK(glm::length(f.pos())==doctest::Approx(0));
    }

    // QA-006 teaching: Orthographic wheel input changes projection zoom rather than moving the Transform position.
    TEST_CASE("CRI003 EditorCamera: orthographic wheel changes projection without translation") {
        CameraFixture f;f.cam.set_projection_mode(ProjectionMode::Orthographic);f.cam.set_orthographic_size(10);auto before=f.cam.get_projection_matrix()[1][1];f.input.forward=true;f.step();CHECK(f.cam.get_projection_matrix()[1][1]==doctest::Approx(before/.9f));CHECK(glm::length(f.pos())==doctest::Approx(0));f.input.forward=false;f.input.backward=true;f.step();CHECK(f.cam.get_projection_matrix()[1][1]==doctest::Approx(before/(.9f*1.1f)));
    }

    // QA-006 teaching: First middle-mouse sample establishes a panning origin; later delta moves the scene without a jump.
    TEST_CASE("CRI003 EditorCamera: middle mouse first event establishes origin then pans") {
        CameraFixture f;f.input.middle=true;f.step(100,100);CHECK(glm::length(f.pos())==doctest::Approx(0));f.step(120,100);CHECK(glm::length(f.pos())==doctest::Approx(1));f.input.middle=false;f.step(300,300);auto p=f.pos();f.input.middle=true;f.step(500,500);CHECK(glm::length(f.pos()-p)==doctest::Approx(0));
    }

    // QA-006 teaching: Different focus overloads honor their requested view distances rather than forcing a fixed unit offset.
    TEST_CASE("CRI003 EditorCamera: focus overloads place camera at requested distance") {
        EditorCamera c;Transform t;t.set_position(3,4,5);auto target=t.get_world_position().to_glm();c.focus_on(&t,4);CHECK(glm::length(c.get_transform()->get_position().to_glm()-target)==doctest::Approx(4));c.simple_focus_on(&t,2);CHECK(glm::length(c.get_transform()->get_position().to_glm()-target)==doctest::Approx(2));auto p=c.get_transform()->get_position();c.focus_on(nullptr,2);c.simple_focus_on(nullptr,2);CHECK(c.get_transform()->get_position()==p);
    }
}
} // namespace coverage_batch_003
} // namespace


namespace {
namespace cri007_camera {
using namespace EditorCri;
using coverage_batch_003::CameraFixture;

TEST_SUITE("EditorCRI007_EditorCamera") {
    // QA-006 teaching: Left strafe is the negative local-right axis; it must not use world X blindly when camera rotates.
    TEST_CASE("CRI007 EditorCamera: left strafe moves opposite right axis") {
        CameraFixture f; f.input.right=true; f.input.a=true; auto axis=f.cam.get_transform()->get_right(); f.step(); CHECK(glm::dot(f.pos(),axis)<0);
    }

    // QA-006 teaching: Space navigation uses camera-local up rather than forcing global Y.
    TEST_CASE("CRI007 EditorCamera: space moves along local up axis") {
        CameraFixture f; f.input.right=true; f.input.space=true; auto axis=f.cam.get_transform()->get_up(); f.step(); CHECK(glm::dot(f.pos(),axis)>0);
    }

    // QA-006 teaching: C navigation uses the opposite local-up direction and retains its own keybinding semantics.
    TEST_CASE("CRI007 EditorCamera: C moves along negative local up axis") {
        CameraFixture f; f.input.right=true; f.input.c=true; auto axis=f.cam.get_transform()->get_up(); f.step(); CHECK(glm::dot(f.pos(),axis)<0);
    }

    // QA-006 teaching: Orthographic zoom is bounded below so repeated scroll cannot produce zero or negative visible area.
    TEST_CASE("CRI007 EditorCamera: orthographic zoom clamps to minimum height") {
        CameraFixture f; f.cam.set_projection_mode(ProjectionMode::Orthographic); f.cam.set_orthographic_size(.1f); f.input.forward=true; f.step(); CHECK(f.cam.get_projection_matrix()[1][1]==doctest::Approx(20));
    }

    // QA-006 teaching: Shift modifies panning displacement, not camera rotation while dragging.
    TEST_CASE("CRI007 EditorCamera: shift accelerates panning rather than camera rotation") {
        CameraFixture f; f.input.middle=true; f.input.shift=true; f.step(100,100); f.step(120,100); CHECK(glm::length(f.pos())==doctest::Approx(3));
    }

    // QA-006 teaching: Shift accelerates perspective wheel translation without altering the projection mode.
    TEST_CASE("CRI007 EditorCamera: shift perspective scroll accelerates translation") {
        CameraFixture f; f.input.shift=true; f.input.forward=true; f.step(); CHECK(glm::length(f.pos())==doctest::Approx(1));
    }

    // QA-006 teaching: Releasing the rotation mouse interaction resets the last-mouse origin so the next drag starts fresh.
    TEST_CASE("CRI007 EditorCamera: releasing rotation resets mouse origin") {
        CameraFixture f; f.cam.set_2D_mode(false); f.input.right=true; f.step(100,100); f.step(120,110); auto rot=f.cam.get_transform()->get_rotation(); f.input.right=false; f.step(200,200); f.input.right=true; f.step(400,400); CHECK(f.cam.get_transform()->get_rotation()==rot);
    }

    // QA-006 teaching: Initialize with no EditorContext must still leave safe accessible camera state and matrices.
    TEST_CASE("CRI007 EditorCamera: initialization without context leaves camera usable") {
        EditorCamera c; c.initialize(nullptr); c.on_update(.1f); CHECK(c.get_transform()!=nullptr); CHECK(c.get_is_active());
    }

    // QA-006 teaching: Missing InitContext cannot leak a stale input pointer or process input without a valid provider.
    TEST_CASE("CRI007 EditorCamera: missing InitContext does not access input") {
        EditorContext ctx; EditorCamera c; c.initialize(&ctx); c.set_mouse_inside_scene(true); c.on_update(.1f); CHECK(c.get_transform()!=nullptr);
    }

    // QA-006 teaching: Bounds checking can be disabled deliberately, allowing authored positions outside the usual limits.
    TEST_CASE("CRI007 EditorCamera: disabled bounds preserve outlying position") {
        CameraFixture f; f.ctx.realm_settings.use_realm_bounds=false; f.cam.get_transform()->set_position(4000,3,-4000); f.cam.check_scene_bounds(); CHECK_FALSE(f.cam.get_should_draw_boundary_warning()); CHECK(f.pos().x==4000); CHECK(f.pos().z==-4000);
    }
}
}
}


TEST_SUITE("CRI077d3") {
    // QA-006 teaching: Enabling planar authoring frames the target descriptor and later restores stored 3D position, orientation and projection.
    TEST_CASE("Explicit planar authoring mode frames descriptor and restores spatial pose") {
        Salix::InitContext init{};
        Salix::EditorContext ctx;ctx.init_context=&init;
        Salix::EditorCamera cam;cam.initialize(&ctx);
        cam.get_transform()->set_position(1,2,3);
        cam.get_transform()->set_rotation(10,20,30);
        const auto view=cam.get_view_matrix();
        const auto proj=cam.get_projection_matrix();
        cam.set_planar_authoring_mode(true);
        CHECK_FALSE(cam.is_planar_authoring_mode());
        auto& settings=ctx.project_config.rendering_settings;
        settings.intent=Salix::ProjectRenderingIntent::Planar2D;
        settings.logical_width=640;settings.logical_height=480;settings.pixels_per_unit=80;
        cam.set_planar_authoring_mode(true);
        REQUIRE(cam.is_planar_authoring_mode());
        CHECK(cam.get_projection_mode()==Salix::ProjectionMode::Orthographic);
        CHECK(cam.get_transform()->get_position().x==doctest::Approx(4));
        CHECK(cam.get_transform()->get_position().y==doctest::Approx(3));
        CHECK(cam.get_transform()->get_position().z==10);
        CHECK(cam.get_projection_matrix()[1][1]==doctest::Approx(1.0/3));
        const auto center=cam.get_view_matrix()*glm::vec4(4,3,0,1);
        CHECK(center.x==doctest::Approx(0));
        CHECK(center.y==doctest::Approx(0));
        cam.focus_on(glm::vec3(7,8,123));
        cam.set_planar_authoring_mode(true);
        CHECK(cam.get_transform()->get_position().x==7);
        CHECK(cam.get_transform()->get_position().y==8);
        CHECK(cam.get_transform()->get_position().z==10);
        CHECK(cam.get_transform()->get_rotation()==Salix::Vector3::Zero);
        cam.set_planar_authoring_mode(false);
        CHECK_FALSE(cam.is_planar_authoring_mode());
        CHECK(cam.get_view_matrix()==view);
        CHECK(cam.get_projection_matrix()==proj);
    }

    // QA-006 teaching: Planar focus and boundary checks use XY and avoid injecting camera pitch or changing depth.
    TEST_CASE("Planar focus and bounds use XY without tilting or moving along Z") {
        Salix::InitContext init{};
        Salix::EditorContext ctx;ctx.init_context=&init;
        ctx.project_config.rendering_settings.intent=Salix::ProjectRenderingIntent::Planar2D;
        ctx.realm_settings.use_realm_bounds=true;ctx.realm_settings.realm_size=10;
        Salix::EditorCamera cam;cam.initialize(&ctx);cam.set_planar_authoring_mode(true);
        REQUIRE(cam.is_planar_authoring_mode());
        Salix::Transform target;target.set_position(20,-20,5);target.set_rotation(20,30,40);
        cam.focus_on(&target,3);
        CHECK(cam.get_transform()->get_position().x==20);
        CHECK(cam.get_transform()->get_position().y==-20);
        CHECK(cam.get_transform()->get_position().z==10);
        cam.check_scene_bounds();
        CHECK(cam.get_should_draw_boundary_warning());
        CHECK(cam.get_boundary_violation_direction().x==1);
        CHECK(cam.get_boundary_violation_direction().y==-1);
        CHECK(cam.get_boundary_violation_direction().z==0);
        CHECK(cam.get_transform()->get_position().x==doctest::Approx(9));
        CHECK(cam.get_transform()->get_position().y==doctest::Approx(-9));
        CHECK(cam.get_transform()->get_position().z==10);
        cam.simple_focus_on(&target,1);
        CHECK(cam.get_transform()->get_position().x==20);
        CHECK(cam.get_transform()->get_position().y==-20);
        CHECK(cam.get_transform()->get_rotation()==Salix::Vector3::Zero);
        cam.set_projection_mode(Salix::ProjectionMode::Perspective);
        CHECK_FALSE(cam.is_planar_authoring_mode());
    }
}


TEST_SUITE("CRI077d3") {
    // QA-006 teaching: In explicit XY authoring mode movement/zoom affects the plane without invoking orbit controls or Z translation.
    TEST_CASE("Explicit XY authoring navigation pans and zooms without orbit or Z translation") {
        coverage_batch_003::CameraFixture f;
        f.cam.set_2D_mode(false); // New mode must not rely on legacy flag.
        f.ctx.project_config.rendering_settings.intent=Salix::ProjectRenderingIntent::Planar2D;
        f.cam.set_planar_authoring_mode(true);
        REQUIRE(f.cam.is_planar_authoring_mode());
        const auto initial=f.pos();
        f.input.right=true;f.input.w=true;
        f.step(100,100);f.step(120,115);
        CHECK(f.pos().x==doctest::Approx(initial.x));
        CHECK(f.pos().y>initial.y);
        CHECK(f.pos().z==initial.z);
        CHECK(f.cam.get_transform()->get_rotation()==Salix::Vector3::Zero);
        f.input.right=false;f.input.w=false;
        f.input.middle=true;
        f.step(150,150);
        const auto pan_start=f.pos();
        f.step(170,160);
        CHECK(f.pos().x<pan_start.x);
        CHECK(f.pos().y>pan_start.y);
        CHECK(f.pos().z==initial.z);
        f.input.middle=false;
        const auto before=f.cam.get_projection_matrix()[1][1];
        const auto position=f.pos();
        f.input.forward=true;f.step();
        CHECK(f.cam.get_projection_matrix()[1][1]==doctest::Approx(before/.9f));
        CHECK(f.pos()==position);
        const auto projection=f.cam.get_projection_matrix();
        f.cam.set_viewport_size(0,100);
        CHECK(f.cam.get_projection_matrix()==projection);
        f.cam.set_viewport_size(200,100);
        CHECK(f.cam.get_projection_matrix()[0][0]==doctest::Approx(projection[1][1]/2));
    }
}


TEST_SUITE("CRI077d5b") {
    // QA-006 teaching: Designer viewport aspect must survive unrelated window-resize and mode transitions, keeping offscreen framing stable.
    TEST_CASE("Planar camera keeps offscreen aspect across window resize and mode transitions") {
        using namespace Salix;
        InitContext init{};
        EditorContext ctx;ctx.init_context=&init;
        ctx.project_config.rendering_settings.intent=ProjectRenderingIntent::Planar2D;
        EditorCamera cam;cam.initialize(&ctx);
        cam.set_viewport_size(800,400);
        const auto spatial=cam.get_projection_matrix();
        WindowResizeEvent wide(1200,300);
        cam.on_event(wide);
        CHECK(cam.get_projection_matrix()[0][0]==doctest::Approx(spatial[0][0]/2));
        cam.set_planar_authoring_mode(true);
        REQUIRE(cam.is_planar_authoring_mode());
        const auto planar=cam.get_projection_matrix();
        CHECK(planar[1][1]/planar[0][0]==doctest::Approx(2));
        const auto position=cam.get_transform()->get_position();
        WindowResizeEvent tall(300,1200);
        cam.on_event(tall);
        CHECK(cam.get_projection_matrix()==planar);
        CHECK(cam.get_transform()->get_position()==position);
        cam.set_viewport_size(300,600);
        const auto resized=cam.get_projection_matrix();
        CHECK(resized[1][1]/resized[0][0]==doctest::Approx(.5));
        CHECK(resized[1][1]==planar[1][1]);
        cam.set_viewport_size(-100,600);
        cam.set_viewport_size(300,0);
        cam.on_event(wide);
        CHECK(cam.get_projection_matrix()==resized);
        cam.set_projection_mode(ProjectionMode::Perspective);
        CHECK_FALSE(cam.is_planar_authoring_mode());
        cam.on_event(wide);
        const auto perspective=cam.get_projection_matrix();
        CHECK(perspective[1][1]/perspective[0][0]==doctest::Approx(4));
        cam.set_planar_authoring_mode(true);
        REQUIRE(cam.is_planar_authoring_mode());
        CHECK(cam.get_projection_matrix()==resized);
    }
}
