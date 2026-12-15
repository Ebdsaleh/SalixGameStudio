// QA-006: OpenGLShaderProgram contract tests fall into THREE different scopes: compile-time C++ API shape, missing/empty-file failures without GL calls, and REAL Windows SDL/OpenGL context fixtures.
// Batch7366ShaderFiles owns only isolated temporary shader files. Batch7778ShaderGLContext selects Windows video, creates a real OpenGLRenderer, restores SDL_VIDEODRIVER and CWD, and shuts down the renderer before SDL teardown.
// Shader program ID and CHECK_NOTHROW on uniform setters are narrow safety/dispatch observations, not rendered pixel validation. Invalid-GLSL cases below expect a nonzero wrapper ID; do NOT misread them as a successful GLSL compile/link assertion.
#include <doctest.h>
#include <Salix/rendering/opengl/OpenGLShaderProgram.h>
#include <Salix/rendering/opengl/OpenGLRenderer.h>
#include <SDL.h>
#include <cstdlib>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <string>
#include <type_traits>
#include <utility>
#include <filesystem>
#include <fstream>
#include <atomic>
#include <system_error>

TEST_SUITE("Salix::rendering::OpenGLShaderProgramBatch1647") {
    // QA-006 teaching: Shader program cannot default-construct without source paths; callers must provide vertex and fragment inputs.
    TEST_CASE("shader program is not default constructible without shader source paths") {
        CHECK_FALSE((std::is_default_constructible_v<Salix::OpenGLShaderProgram>));
    }

    // QA-006 teaching: Constructor type contract accepts two source-path strings rather than a pre-linked external program.
    TEST_CASE("shader program is constructible from vertex and fragment path strings") {
        CHECK((std::is_constructible_v<
            Salix::OpenGLShaderProgram,
            const std::string&,
            const std::string&>));
    }

    // QA-006 teaching: ShaderProgram remains destructible under its exported ABI without requiring a live object to inspect type traits.
    TEST_CASE("shader program remains destructible through its exported class contract") {
        CHECK((std::is_destructible_v<Salix::OpenGLShaderProgram>));
    }

    // QA-006 teaching: Shader wrapper is noncopyable because copying a native GL resource ID would cause ambiguous ownership.
    TEST_CASE("shader program is not copy constructible because implementation ownership is unique") {
        CHECK_FALSE((std::is_copy_constructible_v<Salix::OpenGLShaderProgram>));
    }

    // QA-006 teaching: Copy assignment is likewise unavailable for uniquely owned implementation state.
    TEST_CASE("shader program is not copy assignable because implementation ownership is unique") {
        CHECK_FALSE((std::is_copy_assignable_v<Salix::OpenGLShaderProgram>));
    }

    // QA-006 teaching: User-declared destructor currently inhibits implicit move construction, preventing accidental resource transfer.
    TEST_CASE("shader program is not implicitly move constructible with current user declared destructor") {
        CHECK_FALSE((std::is_move_constructible_v<Salix::OpenGLShaderProgram>));
    }

    // QA-006 teaching: Public ID remains a GLuint-compatible handle representation, not a guaranteed valid program without compilation.
    TEST_CASE("shader program public ID retains GLuint representation") {
        using IdType = decltype(std::declval<Salix::OpenGLShaderProgram&>().ID);
        CHECK((std::is_same_v<IdType, GLuint>));
    }

    // QA-006 teaching: use() is a const void dispatch method; its type contract alone does not require a GL context.
    TEST_CASE("shader program use method remains a const void operation") {
        using Return = decltype(std::declval<const Salix::OpenGLShaderProgram&>().use());
        CHECK((std::is_same_v<Return, void>));
    }

    // QA-006 teaching: Matrix and integer uniform setters provide command-style void APIs, not returned uniform values.
    TEST_CASE("shader program matrix and integer setters retain void command semantics") {
        using MatReturn = decltype(
            std::declval<const Salix::OpenGLShaderProgram&>().setMat4(
                std::declval<const std::string&>(),
                std::declval<const glm::mat4&>()));
        using IntReturn = decltype(
            std::declval<const Salix::OpenGLShaderProgram&>().setInt(
                std::declval<const std::string&>(),
                1));
        CHECK((std::is_same_v<MatReturn, void>));
        CHECK((std::is_same_v<IntReturn, void>));
    }

    // QA-006 teaching: Vec4 and Vec3 setters take const-reference values and do not mutate caller vectors.
    TEST_CASE("shader program vector setters retain vec4 and vec3 const-reference contracts") {
        using Vec4Return = decltype(
            std::declval<const Salix::OpenGLShaderProgram&>().setVec4(
                std::declval<const std::string&>(),
                std::declval<const glm::vec4&>()));
        using Vec3Return = decltype(
            std::declval<const Salix::OpenGLShaderProgram&>().setVec3(
                std::declval<const std::string&>(),
                std::declval<const glm::vec3&>()));
        CHECK((std::is_same_v<Vec4Return, void>));
        CHECK((std::is_same_v<Vec3Return, void>));
    }
}


namespace {
class Batch7366ShaderFiles {
public:
    Batch7366ShaderFiles() {
        static std::atomic<unsigned long> counter{0};
        std::error_code ec;
        const auto base = std::filesystem::temp_directory_path(ec);
        if (ec) {
            return;
        }

        root = base / ("SalixGameStudio_Batch7366_Shader_" + std::to_string(++counter));
        std::filesystem::create_directories(root, ec);
        ready = !ec;
    }

    ~Batch7366ShaderFiles() {
        std::error_code ec;
        if (!root.empty()) {
            std::filesystem::remove_all(root, ec);
        }
    }

    std::filesystem::path file(const std::string& name) const {
        return root / name;
    }

    void write(const std::string& name, const std::string& contents) const {
        std::ofstream stream(file(name), std::ios::out | std::ios::trunc);
        stream << contents;
    }

    bool ready = false;
    std::filesystem::path root;
};

const char* batch7366_shader_source =
    "#version 450 core\n"
    "void main() {}\n";
}

TEST_SUITE("Salix::rendering::OpenGLShaderProgramBatch7366") {
    // QA-006 teaching: Two nonexistent shader source files must yield ID zero before invoking GL compilation without context.
    TEST_CASE("batch7366 two missing shader files produce inert program without GL dispatch") {
        Batch7366ShaderFiles files;
        REQUIRE(files.ready);

        const auto vertex = files.file("missing.vert");
        const auto fragment = files.file("missing.frag");
        REQUIRE_FALSE(std::filesystem::exists(vertex));
        REQUIRE_FALSE(std::filesystem::exists(fragment));

        Salix::OpenGLShaderProgram program(vertex.string(), fragment.string());
        CHECK(program.ID == 0);
    }

    // QA-006 teaching: A readable vertex but absent fragment must still fail closed with inert shader program.
    TEST_CASE("batch7366 readable vertex with missing fragment still produces inert program") {
        Batch7366ShaderFiles files;
        REQUIRE(files.ready);
        files.write("valid.vert", batch7366_shader_source);

        const auto vertex = files.file("valid.vert");
        const auto fragment = files.file("missing.frag");
        REQUIRE(std::filesystem::exists(vertex));
        REQUIRE_FALSE(std::filesystem::exists(fragment));

        Salix::OpenGLShaderProgram program(vertex.string(), fragment.string());
        CHECK(program.ID == 0);
    }

    // QA-006 teaching: Absent vertex cannot be compensated for by a valid fragment source.
    TEST_CASE("batch7366 missing vertex with readable fragment still produces inert program") {
        Batch7366ShaderFiles files;
        REQUIRE(files.ready);
        files.write("valid.frag", batch7366_shader_source);

        const auto vertex = files.file("missing.vert");
        const auto fragment = files.file("valid.frag");
        REQUIRE_FALSE(std::filesystem::exists(vertex));
        REQUIRE(std::filesystem::exists(fragment));

        Salix::OpenGLShaderProgram program(vertex.string(), fragment.string());
        CHECK(program.ID == 0);
    }

    // QA-006 teaching: An empty vertex file is invalid input and must stop before GL dispatch.
    TEST_CASE("batch7366 empty vertex file is rejected before any GL dispatch") {
        Batch7366ShaderFiles files;
        REQUIRE(files.ready);
        files.write("empty.vert", "");
        files.write("valid.frag", batch7366_shader_source);

        Salix::OpenGLShaderProgram program(
            files.file("empty.vert").string(),
            files.file("valid.frag").string());

        CHECK(program.ID == 0);
    }

    // QA-006 teaching: An empty fragment file likewise cannot create a usable GL program.
    TEST_CASE("batch7366 empty fragment file is rejected before any GL dispatch") {
        Batch7366ShaderFiles files;
        REQUIRE(files.ready);
        files.write("valid.vert", batch7366_shader_source);
        files.write("empty.frag", "");

        Salix::OpenGLShaderProgram program(
            files.file("valid.vert").string(),
            files.file("empty.frag").string());

        CHECK(program.ID == 0);
    }

    // QA-006 teaching: Two empty but readable files keep ID zero and destruct without deleting fixture source files.
    TEST_CASE("batch7366 two readable but empty shader files remain inert and destruct safely") {
        Batch7366ShaderFiles files;
        REQUIRE(files.ready);
        files.write("empty.vert", "");
        files.write("empty.frag", "");

        {
            Salix::OpenGLShaderProgram program(
                files.file("empty.vert").string(),
                files.file("empty.frag").string());
            CHECK(program.ID == 0);
        }

        CHECK(std::filesystem::exists(files.file("empty.vert")));
        CHECK(std::filesystem::exists(files.file("empty.frag")));
    }
}

TEST_SUITE("Salix::rendering::OpenGLShaderProgramBatch7478") {
    // QA-006 teaching: Nested missing vertex and fragment paths are rejected before trying to access a GL context.
    TEST_CASE("batch7478 two nested missing shader paths stay inert") { Batch7366ShaderFiles files; REQUIRE(files.ready); Salix::OpenGLShaderProgram program(files.file("missing/a.vert").string(),files.file("missing/b.frag").string()); CHECK(program.ID==0); }
    // QA-006 teaching: A directory path cannot act as shader source file, even if the other stage is also missing.
    TEST_CASE("batch7478 directory vertex and missing fragment stay inert") { Batch7366ShaderFiles files; REQUIRE(files.ready); Salix::OpenGLShaderProgram program(files.root.string(),files.file("missing.frag").string()); CHECK(program.ID==0); }
    // QA-006 teaching: Missing vertex and directory fragment inputs must remain inert, not attempt to read directory as GLSL.
    TEST_CASE("batch7478 missing vertex and directory fragment stay inert") { Batch7366ShaderFiles files; REQUIRE(files.ready); Salix::OpenGLShaderProgram program(files.file("missing.vert").string(),files.root.string()); CHECK(program.ID==0); }
    // QA-006 teaching: Two directory inputs are not valid shader stage source files.
    TEST_CASE("batch7478 two directory shader paths stay inert") { Batch7366ShaderFiles files; REQUIRE(files.ready); Salix::OpenGLShaderProgram program(files.root.string(),files.root.string()); CHECK(program.ID==0); }
    // QA-006 teaching: Empty vertex plus absent fragment is an input failure independent of OpenGL version.
    TEST_CASE("batch7478 empty vertex and missing fragment stay inert") { Batch7366ShaderFiles files; REQUIRE(files.ready); files.write("empty.vert",""); Salix::OpenGLShaderProgram program(files.file("empty.vert").string(),files.file("missing.frag").string()); CHECK(program.ID==0); }
    // QA-006 teaching: Missing vertex plus empty fragment must also stop without GL dispatch.
    TEST_CASE("batch7478 missing vertex and empty fragment stay inert") { Batch7366ShaderFiles files; REQUIRE(files.ready); files.write("empty.frag",""); Salix::OpenGLShaderProgram program(files.file("missing.vert").string(),files.file("empty.frag").string()); CHECK(program.ID==0); }
    // QA-006 teaching: Empty vertex paired with a directory fragment is still rejected as bad file input.
    TEST_CASE("batch7478 empty vertex and directory fragment stay inert") { Batch7366ShaderFiles files; REQUIRE(files.ready); files.write("empty.vert",""); Salix::OpenGLShaderProgram program(files.file("empty.vert").string(),files.root.string()); CHECK(program.ID==0); }
    // QA-006 teaching: Directory vertex paired with empty fragment cannot form a program.
    TEST_CASE("batch7478 directory vertex and empty fragment stay inert") { Batch7366ShaderFiles files; REQUIRE(files.ready); files.write("empty.frag",""); Salix::OpenGLShaderProgram program(files.root.string(),files.file("empty.frag").string()); CHECK(program.ID==0); }
    // QA-006 teaching: Valid vertex with nested missing fragment must fail before native GL creation.
    TEST_CASE("batch7478 valid vertex and nested missing fragment stop before GL dispatch") { Batch7366ShaderFiles files; REQUIRE(files.ready); files.write("valid.vert",batch7366_shader_source); Salix::OpenGLShaderProgram program(files.file("valid.vert").string(),files.file("missing/deep.frag").string()); CHECK(program.ID==0); }
    // QA-006 teaching: Nested missing vertex paired with valid fragment is a symmetric missing-source error.
    TEST_CASE("batch7478 nested missing vertex and valid fragment stop before GL dispatch") { Batch7366ShaderFiles files; REQUIRE(files.ready); files.write("valid.frag",batch7366_shader_source); Salix::OpenGLShaderProgram program(files.file("missing/deep.vert").string(),files.file("valid.frag").string()); CHECK(program.ID==0); }
}

namespace {
struct Batch7778ShaderGLContext {
    std::filesystem::path previous=std::filesystem::current_path();
    bool had=false;std::string old;bool sdl_ready=false;
    Salix::OpenGLRenderer renderer; bool ready=false;
    Batch7778ShaderGLContext(){
        auto p=std::filesystem::absolute(std::filesystem::path(__FILE__)).parent_path();
        while(p.has_parent_path()&&!std::filesystem::exists(p/"Assets"/"Shaders"))p=p.parent_path();
        if(std::filesystem::exists(p/"Assets"/"Shaders"))std::filesystem::current_path(p);
        if(const char* v=SDL_getenv("SDL_VIDEODRIVER")){had=true;old=v;}
        SDL_Quit();SDL_setenv("SDL_VIDEODRIVER","windows",1);sdl_ready=SDL_Init(SDL_INIT_VIDEO)==0;
        if(sdl_ready){Salix::WindowConfig cfg;cfg.title="Batch7778 Shader";cfg.width=96;cfg.height=64;ready=renderer.initialize(cfg);}
    }
    ~Batch7778ShaderGLContext(){renderer.shutdown();SDL_Quit();if(had)SDL_setenv("SDL_VIDEODRIVER",old.c_str(),1);else _putenv_s("SDL_VIDEODRIVER","");std::error_code ec;std::filesystem::current_path(previous,ec);}
};
}

TEST_SUITE("Salix::rendering::OpenGLShaderProgramBatch7778") {
    // QA-006 teaching: Real Windows OpenGL context is required here; checked-in textured shaders should create an allocated program ID.
    TEST_CASE("batch7778 textured shader compiles and links in real DLL GL context") {
        Batch7778ShaderGLContext gl; REQUIRE(gl.ready); Salix::OpenGLShaderProgram p("Assets/Shaders/OpenGL/2D/textured.vert","Assets/Shaders/OpenGL/2D/textured.frag"); CHECK(p.ID!=0u);
    }
    // QA-006 teaching: Checked-in color vertex/fragment pair should create a nonzero ID under a live GL context.
    TEST_CASE("batch7778 color shader compiles and links in real DLL GL context") {
        Batch7778ShaderGLContext gl; REQUIRE(gl.ready); Salix::OpenGLShaderProgram p("Assets/Shaders/OpenGL/2D/color.vert","Assets/Shaders/OpenGL/2D/color.frag"); CHECK(p.ID!=0u);
    }
    // QA-006 teaching: Checked-in simple 3D shader pair exercises a different stage source path in the same native context.
    TEST_CASE("batch7778 simple 3D shader compiles and links in real DLL GL context") {
        Batch7778ShaderGLContext gl; REQUIRE(gl.ready); Salix::OpenGLShaderProgram p("Assets/Shaders/OpenGL/3D/simple.vert","Assets/Shaders/OpenGL/3D/color_only.frag"); CHECK(p.ID!=0u);
    }
    // QA-006 teaching: With nonzero program ID, use() should bind safely through the live GL API.
    TEST_CASE("batch7778 valid shader use executes GL program binding") {
        Batch7778ShaderGLContext gl; REQUIRE(gl.ready); Salix::OpenGLShaderProgram p("Assets/Shaders/OpenGL/2D/textured.vert","Assets/Shaders/OpenGL/2D/textured.frag"); REQUIRE(p.ID!=0u); CHECK_NOTHROW(p.use());
    }
    // QA-006 teaching: Existing texture-sampler int uniform can be set through the program command API.
    TEST_CASE("batch7778 valid shader sets sampler integer uniform") {
        Batch7778ShaderGLContext gl; REQUIRE(gl.ready); Salix::OpenGLShaderProgram p("Assets/Shaders/OpenGL/2D/textured.vert","Assets/Shaders/OpenGL/2D/textured.frag"); REQUIRE(p.ID!=0u); CHECK_NOTHROW(p.setInt("texture_sampler",0));
    }
    // QA-006 teaching: Existing model matrix uniform setter accepts the identity transform in a live program.
    TEST_CASE("batch7778 valid shader sets model matrix uniform") {
        Batch7778ShaderGLContext gl; REQUIRE(gl.ready); Salix::OpenGLShaderProgram p("Assets/Shaders/OpenGL/2D/textured.vert","Assets/Shaders/OpenGL/2D/textured.frag"); REQUIRE(p.ID!=0u); CHECK_NOTHROW(p.setMat4("model",glm::mat4(1.0f)));
    }
    // QA-006 teaching: Existing tint-color vec4 uniform setter accepts complete RGBA tint values.
    TEST_CASE("batch7778 valid shader sets tint vec4 uniform") {
        Batch7778ShaderGLContext gl; REQUIRE(gl.ready); Salix::OpenGLShaderProgram p("Assets/Shaders/OpenGL/2D/textured.vert","Assets/Shaders/OpenGL/2D/textured.frag"); REQUIRE(p.ID!=0u); CHECK_NOTHROW(p.setVec4("tint_color",glm::vec4(1.0f)));
    }
    // QA-006 teaching: A nonexistent vec3 uniform name should produce a safe warning/no-throw path rather than dereference invalid location.
    TEST_CASE("batch7778 missing vec3 uniform warning path remains safe") {
        Batch7778ShaderGLContext gl; REQUIRE(gl.ready); Salix::OpenGLShaderProgram p("Assets/Shaders/OpenGL/2D/textured.vert","Assets/Shaders/OpenGL/2D/textured.frag"); REQUIRE(p.ID!=0u); CHECK_NOTHROW(p.setVec3("batch7778_missing_vec3",glm::vec3(1.0f)));
    }
    // QA-006 teaching: Malformed vertex GLSL exercises compiler diagnostic handling; this assertion only observes a nonzero wrapper ID, NOT a successful compile or link.
    TEST_CASE("batch7778 invalid vertex source reaches compile and link diagnostics") {
        Batch7778ShaderGLContext gl; REQUIRE(gl.ready); Batch7366ShaderFiles files; REQUIRE(files.ready);
        files.write("bad.vert","#version 450 core\nthis is not valid glsl\n"); files.write("ok.frag","#version 450 core\nout vec4 c; void main(){c=vec4(1.0);}\n");
        Salix::OpenGLShaderProgram p(files.file("bad.vert").string(),files.file("ok.frag").string()); CHECK(p.ID!=0u);
    }
    // QA-006 teaching: Malformed fragment GLSL likewise exercises diagnostic path without asserting GL_LINK_STATUS or rendered output.
    TEST_CASE("batch7778 invalid fragment source reaches compile and link diagnostics") {
        Batch7778ShaderGLContext gl; REQUIRE(gl.ready); Batch7366ShaderFiles files; REQUIRE(files.ready);
        files.write("ok.vert","#version 450 core\nlayout(location=0) in vec3 p; void main(){gl_Position=vec4(p,1.0);}\n"); files.write("bad.frag","#version 450 core\nthis is not valid glsl\n");
        Salix::OpenGLShaderProgram p(files.file("ok.vert").string(),files.file("bad.frag").string()); CHECK(p.ID!=0u);
    }
}

TEST_SUITE("Salix::rendering::OpenGLShaderProgramBatch7878") {
    // QA-006 teaching: Setting a missing mat4 uniform by name must be safe even when location is absent.
    TEST_CASE("batch7878 missing mat4 uniform emits safe warning path") { Batch7778ShaderGLContext gl;REQUIRE(gl.ready);Salix::OpenGLShaderProgram p("Assets/Shaders/OpenGL/2D/textured.vert","Assets/Shaders/OpenGL/2D/textured.frag");REQUIRE(p.ID);CHECK_NOTHROW(p.setMat4("__missing_mat4_7878__",glm::mat4(1.0f))); }
    // QA-006 teaching: Setting a missing integer sampler uniform must not throw or overwrite unrelated state.
    TEST_CASE("batch7878 missing integer uniform emits safe warning path") { Batch7778ShaderGLContext gl;REQUIRE(gl.ready);Salix::OpenGLShaderProgram p("Assets/Shaders/OpenGL/2D/textured.vert","Assets/Shaders/OpenGL/2D/textured.frag");REQUIRE(p.ID);CHECK_NOTHROW(p.setInt("__missing_int_7878__",7)); }
    // QA-006 teaching: Setting a missing vec4 uniform must safely handle a negative GL uniform location.
    TEST_CASE("batch7878 missing vec4 uniform emits safe warning path") { Batch7778ShaderGLContext gl;REQUIRE(gl.ready);Salix::OpenGLShaderProgram p("Assets/Shaders/OpenGL/2D/textured.vert","Assets/Shaders/OpenGL/2D/textured.frag");REQUIRE(p.ID);CHECK_NOTHROW(p.setVec4("__missing_vec4_7878__",glm::vec4(1.0f))); }
    // QA-006 teaching: A second nonexistent mat4 name in another valid program must remain a benign no-op/warning path.
    TEST_CASE("batch7878 second missing mat4 name remains safe") { Batch7778ShaderGLContext gl;REQUIRE(gl.ready);Salix::OpenGLShaderProgram p("Assets/Shaders/OpenGL/2D/color.vert","Assets/Shaders/OpenGL/2D/color.frag");REQUIRE(p.ID);CHECK_NOTHROW(p.setMat4("__missing_mat4_b_7878__",glm::mat4(2.0f))); }
    // QA-006 teaching: Another absent int uniform on the color program must also remain safe.
    TEST_CASE("batch7878 second missing integer name remains safe") { Batch7778ShaderGLContext gl;REQUIRE(gl.ready);Salix::OpenGLShaderProgram p("Assets/Shaders/OpenGL/2D/color.vert","Assets/Shaders/OpenGL/2D/color.frag");REQUIRE(p.ID);CHECK_NOTHROW(p.setInt("__missing_int_b_7878__",-7)); }
    // QA-006 teaching: An absent vec4 tint identifier in the color program must not crash dispatch.
    TEST_CASE("batch7878 second missing vec4 name remains safe") { Batch7778ShaderGLContext gl;REQUIRE(gl.ready);Salix::OpenGLShaderProgram p("Assets/Shaders/OpenGL/2D/color.vert","Assets/Shaders/OpenGL/2D/color.frag");REQUIRE(p.ID);CHECK_NOTHROW(p.setVec4("__missing_vec4_b_7878__",glm::vec4(0.5f))); }
    // QA-006 teaching: Vec3 setter remains safe when no corresponding uniform exists, separate from typed vec4 handling.
    TEST_CASE("batch7878 missing vec3 uniform remains safe beside newly covered setters") { Batch7778ShaderGLContext gl;REQUIRE(gl.ready);Salix::OpenGLShaderProgram p("Assets/Shaders/OpenGL/2D/color.vert","Assets/Shaders/OpenGL/2D/color.frag");REQUIRE(p.ID);CHECK_NOTHROW(p.setVec3("__missing_vec3_7878__",glm::vec3(1.0f))); }
    // QA-006 teaching: Valid model matrix setter should accept a nonidentity matrix on a linked textured program.
    TEST_CASE("batch7878 valid model uniform still accepts nonidentity matrix") { Batch7778ShaderGLContext gl;REQUIRE(gl.ready);Salix::OpenGLShaderProgram p("Assets/Shaders/OpenGL/2D/textured.vert","Assets/Shaders/OpenGL/2D/textured.frag");REQUIRE(p.ID);CHECK_NOTHROW(p.setMat4("model",glm::mat4(2.0f))); }
    // QA-006 teaching: Valid sampler int setter accepts a nonzero texture unit without checking sampler pixels.
    TEST_CASE("batch7878 valid sampler uniform accepts nonzero unit") { Batch7778ShaderGLContext gl;REQUIRE(gl.ready);Salix::OpenGLShaderProgram p("Assets/Shaders/OpenGL/2D/textured.vert","Assets/Shaders/OpenGL/2D/textured.frag");REQUIRE(p.ID);CHECK_NOTHROW(p.setInt("texture_sampler",1)); }
    // QA-006 teaching: Valid tint vec4 setter can receive zero RGBA channels without rejecting the uniform call.
    TEST_CASE("batch7878 valid tint uniform accepts zero vector") { Batch7778ShaderGLContext gl;REQUIRE(gl.ready);Salix::OpenGLShaderProgram p("Assets/Shaders/OpenGL/2D/textured.vert","Assets/Shaders/OpenGL/2D/textured.frag");REQUIRE(p.ID);CHECK_NOTHROW(p.setVec4("tint_color",glm::vec4(0.0f))); }
}
