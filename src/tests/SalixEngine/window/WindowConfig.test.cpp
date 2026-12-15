// QA-006 teaching: WindowConfig is a plain value struct; these tests exercise string/int copy and mutation, not SDL window creation.
// Zero/negative dimensions, embedded NULs and control characters remain representable here; native window validation is a separate responsibility.
#include <doctest.h>
#include <Salix/window/WindowConfig.h>
#include <string>
#include <algorithm>
#include <limits>
#include <utility>
#include <vector>

TEST_SUITE("Salix::window::WindowConfigBatch1247") {
    // QA-006 teaching: The new config title defaults to the public SalixGameStudio identity before any native title is set.
    TEST_CASE("window config default title is SalixGameStudio") {
        Salix::WindowConfig config;
        CHECK(config.title == "SalixGameStudio");
    }

    // QA-006 teaching: Default 1280x720 dimensions are configuration values, not proof a display supports that mode.
    TEST_CASE("window config default dimensions are 1280 by 720") {
        Salix::WindowConfig config;
        CHECK(config.width == 1280);
        CHECK(config.height == 720);
    }

    // QA-006 teaching: Changing the title must not reset default width or height.
    TEST_CASE("window config title mutation does not alter dimensions") {
        Salix::WindowConfig config;
        config.title = "Editor Preview";
        CHECK(config.title == "Editor Preview");
        CHECK(config.width == 1280);
        CHECK(config.height == 720);
    }

    // QA-006 teaching: Width and height are independently assignable integers with no aspect ratio enforced by this struct.
    TEST_CASE("window config width and height remain independently assignable") {
        Salix::WindowConfig config;
        config.width = 1920;
        CHECK(config.width == 1920);
        CHECK(config.height == 720);
        config.height = 1080;
        CHECK(config.width == 1920);
        CHECK(config.height == 1080);
    }

    // QA-006 teaching: Zero dimensions remain stored exactly for minimized/unconfigured window scenarios.
    TEST_CASE("window config preserves explicit zero sized surfaces") {
        Salix::WindowConfig config;
        config.width = 0;
        config.height = 0;
        CHECK(config.width == 0);
        CHECK(config.height == 0);
    }

    // QA-006 teaching: Negative dimensions are retained as metadata so downstream validation can reject them explicitly.
    TEST_CASE("window config stores negative dimensions without hidden clamping") {
        Salix::WindowConfig config;
        config.width = -640;
        config.height = -480;
        CHECK(config.width == -640);
        CHECK(config.height == -480);
    }

    // QA-006 teaching: Copy construction must carry title and both dimensions as one independent value.
    TEST_CASE("window config copy construction preserves complete value state") {
        Salix::WindowConfig source;
        source.title = "Copied";
        source.width = 800;
        source.height = 600;
        Salix::WindowConfig copy(source);
        CHECK(copy.title == "Copied");
        CHECK(copy.width == 800);
        CHECK(copy.height == 600);
    }

    // QA-006 teaching: Two configs must not share mutable std::string title storage after a copy.
    TEST_CASE("window config copied title storage is independent") {
        Salix::WindowConfig source;
        source.title = "Original";
        Salix::WindowConfig copy = source;
        copy.title = "Copy";
        CHECK(source.title == "Original");
        CHECK(copy.title == "Copy");
    }

    // QA-006 teaching: Assignment replaces title, width and height together without leaving stale fields.
    TEST_CASE("window config copy assignment replaces all fields together") {
        Salix::WindowConfig source;
        source.title = "Assigned";
        source.width = 3440;
        source.height = 1440;
        Salix::WindowConfig destination;
        destination.title = "Old";
        destination.width = 1;
        destination.height = 2;
        destination = source;
        CHECK(destination.title == "Assigned");
        CHECK(destination.width == 3440);
        CHECK(destination.height == 1440);
    }

    // QA-006 teaching: Independent configs must not share any mutable value state.
    TEST_CASE("separate window config instances never share mutable state") {
        Salix::WindowConfig first;
        Salix::WindowConfig second;
        first.title = "First";
        first.width = 1024;
        second.title = "Second";
        second.height = 900;
        CHECK(first.title == "First");
        CHECK(first.width == 1024);
        CHECK(first.height == 720);
        CHECK(second.title == "Second");
        CHECK(second.width == 1280);
        CHECK(second.height == 900);
    }
}

TEST_SUITE("Salix::window::WindowConfigClosure1747") {
    // QA-006 teaching: Explicit empty title is stored literally rather than substituted with a default.
    TEST_CASE("batch1747 window config preserves an empty title without modifying dimensions") {
        Salix::WindowConfig config;
        config.title.clear();
        CHECK(config.title.empty());
        CHECK(config.width == 1280);
        CHECK(config.height == 720);
    }

    // QA-006 teaching: Embedded NUL bytes are preserved in C++ title storage, even if an OS API later truncates them.
    TEST_CASE("batch1747 window config preserves embedded NUL bytes in title storage") {
        Salix::WindowConfig config;
        config.title = std::string("Main\0Preview", 12);
        CHECK(config.title.size() == 12);
        CHECK(config.title[4] == '\0');
        CHECK(config.width == 1280);
    }

    // QA-006 teaching: UTF-8 title bytes are transported unchanged; native window encoding is beyond this struct.
    TEST_CASE("batch1747 window config preserves UTF8 title bytes exactly") {
        Salix::WindowConfig config;
        config.title = u8"Salix Ω 世界";
        CHECK(config.title == u8"Salix Ω 世界");
    }

    // QA-006 teaching: Integer minimum/maximum extremes are representable and should not be clamped at the value layer.
    TEST_CASE("batch1747 window config stores integer dimension extrema without clamping") {
        Salix::WindowConfig config;
        config.width = std::numeric_limits<int>::min();
        config.height = std::numeric_limits<int>::max();
        CHECK(config.width == std::numeric_limits<int>::min());
        CHECK(config.height == std::numeric_limits<int>::max());
    }

    // QA-006 teaching: Assigning a config to itself must preserve all three fields.
    TEST_CASE("batch1747 window config self assignment preserves all fields") {
        Salix::WindowConfig config;
        config.title = "Self";
        config.width = -1;
        config.height = 9999;
        config = config;
        CHECK(config.title == "Self");
        CHECK(config.width == -1);
        CHECK(config.height == 9999);
    }

    // QA-006 teaching: Move construction transfers the configured title and dimensions without requiring SDL.
    TEST_CASE("batch1747 window config move construction transfers title and dimensions") {
        Salix::WindowConfig source;
        source.title = "Moved";
        source.width = 800;
        source.height = 450;
        Salix::WindowConfig moved(std::move(source));
        CHECK(moved.title == "Moved");
        CHECK(moved.width == 800);
        CHECK(moved.height == 450);
    }

    // QA-006 teaching: Move assignment replaces the destination with the latest source values.
    TEST_CASE("batch1747 window config move assignment replaces destination state") {
        Salix::WindowConfig source;
        source.title = "MoveAssigned";
        source.width = 5120;
        source.height = 1440;
        Salix::WindowConfig destination;
        destination.title = "Old";
        destination = std::move(source);
        CHECK(destination.title == "MoveAssigned");
        CHECK(destination.width == 5120);
        CHECK(destination.height == 1440);
    }

    // QA-006 teaching: Swapping two configs must exchange title, width and height as a complete record.
    TEST_CASE("batch1747 window config swapping values exchanges title width and height together") {
        Salix::WindowConfig a, b;
        a.title = "A"; a.width = 1; a.height = 2;
        b.title = "B"; b.width = 3; b.height = 4;
        std::swap(a, b);
        CHECK(a.title == "B");
        CHECK(a.width == 3);
        CHECK(a.height == 4);
        CHECK(b.title == "A");
        CHECK(b.width == 1);
        CHECK(b.height == 2);
    }

    // QA-006 teaching: Copies stored in a vector preserve ordering and independent title ownership.
    TEST_CASE("batch1747 window config vector copies preserve ordering and independent titles") {
        Salix::WindowConfig a, b;
        a.title = "First";
        b.title = "Second";
        std::vector<Salix::WindowConfig> values{a, b};
        REQUIRE(values.size() == 2);
        values[0].title = "Changed";
        CHECK(values[0].title == "Changed");
        CHECK(values[1].title == "Second");
        CHECK(a.title == "First");
    }

    // QA-006 teaching: A reference to one config's title mutates that object only, not another copied config.
    TEST_CASE("batch1747 window config retained title reference mutates only its owning object") {
        Salix::WindowConfig first, second;
        std::string& title = first.title;
        title = "Referenced";
        CHECK(first.title == "Referenced");
        CHECK(second.title == "SalixGameStudio");
    }
}


TEST_SUITE("Salix::window::WindowConfigBatch2047") {
    // QA-006 teaching: Aggregate initialization must map supplied title/width/height to the expected fields.
    TEST_CASE("aggregate initialization accepts title width and height together") {
        Salix::WindowConfig config{"Preview", 1600, 900}; CHECK(config.title == "Preview"); CHECK(config.width == 1600); CHECK(config.height == 900);
    }
    // QA-006 teaching: Control characters such as newline or tab are retained as bytes, not sanitized by WindowConfig.
    TEST_CASE("window title preserves newline and tab characters exactly") {
        Salix::WindowConfig config; config.title = "Line1\nLine2\tTabbed"; CHECK(config.title == "Line1\nLine2\tTabbed");
    }
    // QA-006 teaching: Long titles remain owned strings and cannot silently alter width or height.
    TEST_CASE("window title supports long owned strings without altering dimensions") {
        Salix::WindowConfig config; config.title.assign(4096, 'x'); CHECK(config.title.size() == 4096); CHECK(config.width == 1280); CHECK(config.height == 720);
    }
    // QA-006 teaching: After copy assignment, source changes must not affect the destination title or dimensions.
    TEST_CASE("copy assigned config remains independent after source title and dimensions mutate") {
        Salix::WindowConfig source{"Source", 800, 600}; Salix::WindowConfig destination; destination = source;
        source.title = "Changed"; source.width = 1; source.height = 2;
        CHECK(destination.title == "Source"); CHECK(destination.width == 800); CHECK(destination.height == 600);
    }
    // QA-006 teaching: A retained width reference changes only width, leaving height and title alone.
    TEST_CASE("retained width reference mutates only width") {
        Salix::WindowConfig config; int& width = config.width; width = 2048;
        CHECK(config.width == 2048); CHECK(config.height == 720); CHECK(config.title == "SalixGameStudio");
    }
    // QA-006 teaching: A retained height reference changes only height, leaving width and title intact.
    TEST_CASE("retained height reference mutates only height") {
        Salix::WindowConfig config; int& height = config.height; height = 1152;
        CHECK(config.height == 1152); CHECK(config.width == 1280); CHECK(config.title == "SalixGameStudio");
    }
    // QA-006 teaching: Minimum width and maximum height coexist without forced positive range normalization.
    TEST_CASE("minimum width and maximum height integers are stored independently") {
        Salix::WindowConfig config; config.width = (std::numeric_limits<int>::min)(); config.height = (std::numeric_limits<int>::max)();
        CHECK(config.width == (std::numeric_limits<int>::min)()); CHECK(config.height == (std::numeric_limits<int>::max)());
    }
    // QA-006 teaching: A custom title and positive height may coexist with zero width in a transient config.
    TEST_CASE("zero width can coexist with a positive height and custom title") {
        Salix::WindowConfig config{"ZeroWidth", 0, 1080}; CHECK(config.title == "ZeroWidth"); CHECK(config.width == 0); CHECK(config.height == 1080);
    }
    // QA-006 teaching: Repeating full assignments should retain the final exact state, without blending earlier fields.
    TEST_CASE("repeated complete field assignments preserve the final exact state") {
        Salix::WindowConfig config; config.title = "First"; config.width = 1; config.height = 2;
        config.title = "Second"; config.width = -3; config.height = 4;
        config.title = "Final"; config.width = 5120; config.height = 1440;
        CHECK(config.title == "Final"); CHECK(config.width == 5120); CHECK(config.height == 1440);
    }
    // QA-006 teaching: Changing one instance must never alter a separately default-constructed configuration.
    TEST_CASE("mutating one config never changes a freshly constructed default config") {
        Salix::WindowConfig mutated; mutated.title = "Mutated"; mutated.width = -1; mutated.height = -2; Salix::WindowConfig fresh;
        CHECK(fresh.title == "SalixGameStudio"); CHECK(fresh.width == 1280); CHECK(fresh.height == 720);
    }
}

TEST_SUITE("Salix::window::WindowConfigBatch6347") {
    // QA-006 teaching: Another explicit empty-title case pins independent dimension fields under construction.
    TEST_CASE("batch6347 empty title preserves configured dimensions") {
        Salix::WindowConfig config{"", 1920, 1080};
        CHECK(config.title.empty());
        CHECK(config.width == 1920);
        CHECK(config.height == 1080);
    }

    // QA-006 teaching: Embedded NUL handling remains byte-oriented for titles and does not imply native OS title compatibility.
    TEST_CASE("batch6347 title preserves embedded null bytes") {
        Salix::WindowConfig config;
        config.title = std::string("A\0B", 3);
        CHECK(config.title.size() == 3);
        CHECK(config.title[0] == 'A');
        CHECK(config.title[1] == '\0');
        CHECK(config.title[2] == 'B');
    }

    // QA-006 teaching: Both width and height may be zero; the plain struct does not create a live framebuffer.
    TEST_CASE("batch6347 both dimensions may be zero simultaneously") {
        Salix::WindowConfig config{"Zero", 0, 0};
        CHECK(config.width == 0);
        CHECK(config.height == 0);
        CHECK(config.title == "Zero");
    }

    // QA-006 teaching: Negative width/height remain as assigned for validation at the window backend boundary.
    TEST_CASE("batch6347 negative dimensions are stored without normalization") {
        Salix::WindowConfig config{"Negative", -6347, -7436};
        CHECK(config.width == -6347);
        CHECK(config.height == -7436);
    }

    // QA-006 teaching: Copying then mutating the source must leave the copy's fields independent.
    TEST_CASE("batch6347 copy construction remains independent after source mutation") {
        Salix::WindowConfig source{"Source6347", 1600, 900};
        const Salix::WindowConfig copy = source;
        source.title = "Changed";
        source.width = 1;
        source.height = 2;
        CHECK(copy.title == "Source6347");
        CHECK(copy.width == 1600);
        CHECK(copy.height == 900);
    }

    // QA-006 teaching: Move construction must preserve the configured title and dimensions on the destination.
    TEST_CASE("batch6347 move construction transfers complete configured value") {
        Salix::WindowConfig source{"Move6347", 2560, 1440};
        Salix::WindowConfig moved = std::move(source);
        CHECK(moved.title == "Move6347");
        CHECK(moved.width == 2560);
        CHECK(moved.height == 1440);
    }

    // QA-006 teaching: Swapping the same two objects twice must restore the complete original configurations.
    TEST_CASE("batch6347 swapping twice restores both complete configurations") {
        Salix::WindowConfig a{"A6347", 1, 2};
        Salix::WindowConfig b{"B6347", 3, 4};
        std::swap(a, b);
        std::swap(a, b);
        CHECK(a.title == "A6347");
        CHECK(a.width == 1);
        CHECK(a.height == 2);
        CHECK(b.title == "B6347");
        CHECK(b.width == 3);
        CHECK(b.height == 4);
    }

    // QA-006 teaching: Mutating one config inside a vector must not alias its neighbors.
    TEST_CASE("batch6347 vector element mutation never aliases neighboring config") {
        std::vector<Salix::WindowConfig> configs{
            {"First6347", 1, 2},
            {"Second6347", 3, 4}
        };
        configs[0].title = "Changed6347";
        configs[0].width = 99;
        CHECK(configs[1].title == "Second6347");
        CHECK(configs[1].width == 3);
        CHECK(configs[1].height == 4);
    }

    // QA-006 teaching: Self-assignment preserves the complete current configured state.
    TEST_CASE("batch6347 self assignment preserves complete state") {
        Salix::WindowConfig config{"Self6347", -6, 347};
        config = config;
        CHECK(config.title == "Self6347");
        CHECK(config.width == -6);
        CHECK(config.height == 347);
    }

    // QA-006 teaching: Width/height references must mutate only their owning object's respective field.
    TEST_CASE("batch6347 retained dimension references mutate only owning fields") {
        Salix::WindowConfig config{"Refs6347", 1280, 720};
        int& width = config.width;
        int& height = config.height;
        width = 6347;
        height = 7436;
        CHECK(config.width == 6347);
        CHECK(config.height == 7436);
        CHECK(config.title == "Refs6347");
    }
}
