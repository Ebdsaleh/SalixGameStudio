// QA-006: ImGuiThemeData is a snapshot of the deterministic ImGui dark style and a set of named self-referential pointers into its OWN color/float/Vector2 members, not a running ImGui backend or rendered theme.
// Registry bindings (e.g. "Text", "Alpha", "WindowPadding") must point to the corresponding member of THIS instance; copying/moving would leave dangling pointers, so ImGuiThemeData is intentionally noncopyable/nonmovable.
// Named theme identity, icon maps and fallback font metadata are independent value state. No YAML save/load or real font atlas is exercised by this suite.
#include <doctest.h>
#include <Salix/gui/imgui/ImGuiThemeData.h>
#include <Salix/gui/IThemeData.h>
#include <imgui/imgui.h>
#include <algorithm>
#include <string>
#include <set>
#include <type_traits>

namespace {
bool batch1147_has_color_binding(const Salix::ImGuiThemeData& data, const std::string& name, const Salix::Color* address) {
    return std::any_of(data.theme_colors.begin(), data.theme_colors.end(), [&](const auto& item) {
        return item.first == name && item.second == address;
    });
}

bool batch1147_has_float_binding(const Salix::ImGuiThemeData& data, const std::string& name, const float* address) {
    return std::any_of(data.float_style_vars.begin(), data.float_style_vars.end(), [&](const auto& item) {
        return item.first == name && item.second == address;
    });
}

bool batch1147_has_vector_binding(const Salix::ImGuiThemeData& data, const std::string& name, const Salix::Vector2* address) {
    return std::any_of(data.vector2_style_vars.begin(), data.vector2_style_vars.end(), [&](const auto& item) {
        return item.first == name && item.second == address;
    });
}
}

TEST_SUITE("Salix::gui::ImGuiThemeDataBatch1147") {
    // QA-006 teaching: Default theme identity is stable and the GUI backend is explicitly ImGui before style loading.
    TEST_CASE("default theme data exposes stable name and GUI type") {
        Salix::ImGuiThemeData data;
        CHECK(data.get_name() == "New ImGui Theme");
        CHECK(data.get_gui_type() == "ImGui");
    }

    // QA-006 teaching: Named constructor changes the theme label, not the backend implementation type.
    TEST_CASE("named theme data replaces only theme name while keeping ImGui identity") {
        Salix::ImGuiThemeData data("Midnight");
        CHECK(data.get_name() == "Midnight");
        CHECK(data.get_gui_type() == "ImGui");
    }

    // QA-006 teaching: Default RGBA values mirror a freshly created ImGui dark style, rather than depending on global UI state.
    TEST_CASE("theme data color snapshot matches ImGui dark style values") {
        Salix::ImGuiThemeData data;
        ImGuiStyle style;
        ImGui::StyleColorsDark(&style);
        CHECK(data.text_color.r == doctest::Approx(style.Colors[ImGuiCol_Text].x));
        CHECK(data.text_color.g == doctest::Approx(style.Colors[ImGuiCol_Text].y));
        CHECK(data.text_color.b == doctest::Approx(style.Colors[ImGuiCol_Text].z));
        CHECK(data.text_color.a == doctest::Approx(style.Colors[ImGuiCol_Text].w));
        CHECK(data.window_bg_color.r == doctest::Approx(style.Colors[ImGuiCol_WindowBg].x));
        CHECK(data.button_color.r == doctest::Approx(style.Colors[ImGuiCol_Button].x));
    }

    // QA-006 teaching: Window/frame/item padding copy both style vector coordinates, not just scalar width.
    TEST_CASE("theme data vector style snapshot matches current ImGui style") {
        Salix::ImGuiThemeData data;
        ImGuiStyle style;
        ImGui::StyleColorsDark(&style);
        CHECK(data.window_padding.x == doctest::Approx(style.WindowPadding.x));
        CHECK(data.window_padding.y == doctest::Approx(style.WindowPadding.y));
        CHECK(data.frame_padding.x == doctest::Approx(style.FramePadding.x));
        CHECK(data.frame_padding.y == doctest::Approx(style.FramePadding.y));
        CHECK(data.item_spacing.x == doctest::Approx(style.ItemSpacing.x));
        CHECK(data.item_spacing.y == doctest::Approx(style.ItemSpacing.y));
    }

    // QA-006 teaching: Alpha, rounding and related float values are captured as style data, not live pointers to ImGui global style.
    TEST_CASE("theme data scalar style snapshot matches current ImGui style") {
        Salix::ImGuiThemeData data;
        ImGuiStyle style;
        ImGui::StyleColorsDark(&style);
        CHECK(data.alpha == doctest::Approx(style.Alpha));
        CHECK(data.window_rounding == doctest::Approx(style.WindowRounding));
        CHECK(data.frame_rounding == doctest::Approx(style.FrameRounding));
        CHECK(data.scrollbar_size == doctest::Approx(style.ScrollbarSize));
        CHECK(data.mouse_cursor_scale == doctest::Approx(style.MouseCursorScale));
    }

    // QA-006 teaching: Antialiasing choices are reproduced from ImGui defaults independently of font assets.
    TEST_CASE("theme data antialiasing booleans mirror current ImGui defaults") {
        Salix::ImGuiThemeData data;
        ImGuiStyle style;
        ImGui::StyleColorsDark(&style);
        CHECK(data.anti_aliased_lines == style.AntiAliasedLines);
        CHECK(data.anti_aliased_lines_use_tex == style.AntiAliasedLinesUseTex);
        CHECK(data.anti_aliased_fill == style.AntiAliasedFill);
    }

    // QA-006 teaching: Directional and tree-node flags have defined baseline choices for later UI application.
    TEST_CASE("theme data establishes explicit directional and tree flag defaults") {
        Salix::ImGuiThemeData data;
        CHECK(data.window_menu_button_position == ImGuiDir_Left);
        CHECK(data.color_button_position == ImGuiDir_Right);
        CHECK(data.tree_lines_flags == ImGuiTreeNodeFlags_DrawLinesNone);
        CHECK(data.hover_flags_for_tooltip_mouse == ImGuiHoveredFlags_ForTooltip);
        CHECK(data.hover_flags_for_tooltip_nav == ImGuiHoveredFlags_ForTooltip);
    }

    // QA-006 teaching: Fallback font description exists without loading a TTF file or allocating an atlas.
    TEST_CASE("theme data exposes deterministic built-in font fallback without preloading theme YAML") {
        Salix::ImGuiThemeData data;
        CHECK(data.default_font_name == "Roboto-Regular");
        CHECK(data.default_font_path == "Assets/Fonts/Roboto-Regular.ttf");
        CHECK(data.default_font_size == doctest::Approx(20.0f));
        CHECK(data.font_family == "Roboto-Regular");
        CHECK(data.font_size == doctest::Approx(20.0f));
        CHECK(data.font_scale_main == doctest::Approx(1.0f));
        CHECK(data.icon_paths.empty());
    }

    // QA-006 teaching: Named color lookup is a pointer to the actual owned RGBA field, not a disconnected snapshot.
    TEST_CASE("theme color registry binds canonical labels directly to owned color fields") {
        Salix::ImGuiThemeData data;
        CHECK_FALSE(data.theme_colors.empty());
        CHECK(batch1147_has_color_binding(data, "Text", &data.text_color));
        CHECK(batch1147_has_color_binding(data, "WindowBg", &data.window_bg_color));
        CHECK(batch1147_has_color_binding(data, "Button", &data.button_color));
        CHECK(batch1147_has_color_binding(data, "ModalWindowDimBg", &data.modal_window_dim_color));
    }

    // QA-006 teaching: Float and Vector2 registries bind their names to the correct local style field addresses.
    TEST_CASE("float and vector registries bind canonical labels to owned style fields") {
        Salix::ImGuiThemeData data;
        CHECK_FALSE(data.float_style_vars.empty());
        CHECK_FALSE(data.vector2_style_vars.empty());
        CHECK(batch1147_has_float_binding(data, "Alpha", &data.alpha));
        CHECK(batch1147_has_float_binding(data, "WindowRounding", &data.window_rounding));
        CHECK(batch1147_has_vector_binding(data, "WindowPadding", &data.window_padding));
        CHECK(batch1147_has_vector_binding(data, "ButtonTextAlign", &data.button_text_align));
    }
}

TEST_SUITE("Salix::gui::ImGuiThemeDataBatch2547") {
    // QA-006 teaching: Theme names with spaces must remain literal authored labels.
    TEST_CASE("batch2547 named theme constructor preserves exact theme name including spaces") {
        Salix::ImGuiThemeData data("Midnight Blue 2547"); CHECK(data.get_name()=="Midnight Blue 2547"); CHECK(data.get_gui_type()=="ImGui");
    }
    // QA-006 teaching: Additional disabled and popup colors must match deterministic dark-style channels.
    TEST_CASE("batch2547 default theme copies disabled and popup colors from dark style") {
        Salix::ImGuiThemeData data; ImGuiStyle style; ImGui::StyleColorsDark(&style);
        CHECK(data.text_disabled_color.r==doctest::Approx(style.Colors[ImGuiCol_TextDisabled].x));
        CHECK(data.popup_bg_color.g==doctest::Approx(style.Colors[ImGuiCol_PopupBg].y));
        CHECK(data.popup_bg_color.a==doctest::Approx(style.Colors[ImGuiCol_PopupBg].w));
    }
    // QA-006 teaching: Hovered and active frame colors are separate values, not aliases to normal frame background.
    TEST_CASE("batch2547 default theme copies hovered and active frame colors") {
        Salix::ImGuiThemeData data; ImGuiStyle style; ImGui::StyleColorsDark(&style);
        CHECK(data.frame_bg_hovered_color.r==doctest::Approx(style.Colors[ImGuiCol_FrameBgHovered].x));
        CHECK(data.frame_bg_active_color.b==doctest::Approx(style.Colors[ImGuiCol_FrameBgActive].z));
    }
    // QA-006 teaching: Table and keyboard-navigation colors belong to distinct dark-style entries.
    TEST_CASE("batch2547 default theme copies table and navigation colors") {
        Salix::ImGuiThemeData data; ImGuiStyle style; ImGui::StyleColorsDark(&style);
        CHECK(data.table_header_bg_color.r==doctest::Approx(style.Colors[ImGuiCol_TableHeaderBg].x));
        CHECK(data.nav_highlight_color.g==doctest::Approx(style.Colors[ImGuiCol_NavHighlight].y));
        CHECK(data.modal_window_dim_color.a==doctest::Approx(style.Colors[ImGuiCol_ModalWindowDimBg].w));
    }
    // QA-006 teaching: Border/tab scalar metrics are retained without being inferred from theme name.
    TEST_CASE("batch2547 scalar style snapshot includes border and tab metrics") {
        Salix::ImGuiThemeData data; ImGuiStyle style; ImGui::StyleColorsDark(&style);
        CHECK(data.window_border_size==doctest::Approx(style.WindowBorderSize)); CHECK(data.popup_border_size==doctest::Approx(style.PopupBorderSize));
        CHECK(data.tab_rounding==doctest::Approx(style.TabRounding)); CHECK(data.tab_bar_border_size==doctest::Approx(style.TabBarBorderSize));
    }
    // QA-006 teaching: Table/separator alignment vectors require both axes and correct dark-style defaults.
    TEST_CASE("batch2547 vector style snapshot includes table and separator alignments") {
        Salix::ImGuiThemeData data; ImGuiStyle style; ImGui::StyleColorsDark(&style);
        CHECK(data.table_angled_headers_text_align.x==doctest::Approx(style.TableAngledHeadersTextAlign.x));
        CHECK(data.separator_text_align.y==doctest::Approx(style.SeparatorTextAlign.y));
        CHECK(data.display_safe_area_padding.x==doctest::Approx(style.DisplaySafeAreaPadding.x));
    }
    // QA-006 teaching: Additional named color bindings must refer to the correct owned endpoints.
    TEST_CASE("batch2547 theme color registry binds additional canonical endpoints") {
        Salix::ImGuiThemeData data;
        CHECK(batch1147_has_color_binding(data,"TextDisabled",&data.text_disabled_color));
        CHECK(batch1147_has_color_binding(data,"DockingPreview",&data.docking_preview_color));
        CHECK(batch1147_has_color_binding(data,"NavWindowingDimBg",&data.nav_windowing_dim_color));
    }
    // QA-006 teaching: Newer style metrics remain registered by name to the member they actually control.
    TEST_CASE("batch2547 float registry binds newer style metrics to owned storage") {
        Salix::ImGuiThemeData data;
        CHECK(batch1147_has_float_binding(data,"WindowBorderHoverPadding",&data.window_border_hover_padding));
        CHECK(batch1147_has_float_binding(data,"TabBarOverlineSize",&data.tab_bar_overline_size));
        CHECK(batch1147_has_float_binding(data,"HoverDelayNormal",&data.hover_delay_normal));
    }
    // QA-006 teaching: Separator and display padding entries must point into this instance's vector members.
    TEST_CASE("batch2547 vector registry binds separator and display padding fields") {
        Salix::ImGuiThemeData data;
        CHECK(batch1147_has_vector_binding(data,"SeparatorTextPadding",&data.separator_text_padding));
        CHECK(batch1147_has_vector_binding(data,"DisplayWindowPadding",&data.display_window_padding));
        CHECK(batch1147_has_vector_binding(data,"DisplaySafeAreaPadding",&data.display_safe_area_padding));
    }
    // QA-006 teaching: Constructing a second theme cannot alias the first theme's mutable metadata strings.
    TEST_CASE("batch2547 constructor never aliases mutable metadata between separate themes") {
        Salix::ImGuiThemeData first("First"),second("Second"); first.font_family="Changed"; first.icon_paths["Play"]="play.svg";
        CHECK(second.font_family=="Roboto-Regular"); CHECK(second.icon_paths.empty()); CHECK(first.get_name()=="First"); CHECK(second.get_name()=="Second");
    }
}

TEST_SUITE("Salix::gui::ImGuiThemeDataBatch3347") {
    // QA-006 teaching: Punctuation in a theme name is not normalized or treated as a file path.
    TEST_CASE("batch3347 named constructor preserves punctuation rich name and ImGui identity") {
        Salix::ImGuiThemeData data("Theme #3347 / Dark"); CHECK(data.get_name()=="Theme #3347 / Dark"); CHECK(data.get_gui_type()=="ImGui");
    }
    // QA-006 teaching: Title and menu colors copy their own dark-style states, including focused variants.
    TEST_CASE("batch3347 title and menu colors match deterministic dark style snapshot") {
        Salix::ImGuiThemeData data; ImGuiStyle style; ImGui::StyleColorsDark(&style);
        CHECK(data.title_bg_color.r==doctest::Approx(style.Colors[ImGuiCol_TitleBg].x)); CHECK(data.title_bg_active_color.g==doctest::Approx(style.Colors[ImGuiCol_TitleBgActive].y)); CHECK(data.menu_bar_bg_color.b==doctest::Approx(style.Colors[ImGuiCol_MenuBarBg].z));
    }
    // QA-006 teaching: Scrollbar and slider channels have distinct background/hover/active values.
    TEST_CASE("batch3347 scrollbar and slider colors match dark style snapshot") {
        Salix::ImGuiThemeData data; ImGuiStyle style; ImGui::StyleColorsDark(&style);
        CHECK(data.scrollbar_bg_color.r==doctest::Approx(style.Colors[ImGuiCol_ScrollbarBg].x)); CHECK(data.scrollbar_grab_active_color.a==doctest::Approx(style.Colors[ImGuiCol_ScrollbarGrabActive].w)); CHECK(data.slider_grab_color.g==doctest::Approx(style.Colors[ImGuiCol_SliderGrab].y));
    }
    // QA-006 teaching: Header, separator and resize-grip channels must keep the correct interactive-state identities.
    TEST_CASE("batch3347 header separator and resize colors match dark style snapshot") {
        Salix::ImGuiThemeData data; ImGuiStyle style; ImGui::StyleColorsDark(&style);
        CHECK(data.header_hovered_color.r==doctest::Approx(style.Colors[ImGuiCol_HeaderHovered].x)); CHECK(data.separator_active_color.b==doctest::Approx(style.Colors[ImGuiCol_SeparatorActive].z)); CHECK(data.resize_grip_hovered_color.a==doctest::Approx(style.Colors[ImGuiCol_ResizeGripHovered].w));
    }
    // QA-006 teaching: Tab and docking colors preserve both focused and unfocused style variants.
    TEST_CASE("batch3347 tab and docking colors match dark style snapshot") {
        Salix::ImGuiThemeData data; ImGuiStyle style; ImGui::StyleColorsDark(&style);
        CHECK(data.tab_active_color.r==doctest::Approx(style.Colors[ImGuiCol_TabActive].x)); CHECK(data.tab_unfocused_color.g==doctest::Approx(style.Colors[ImGuiCol_TabUnfocused].y)); CHECK(data.docking_preview_color.a==doctest::Approx(style.Colors[ImGuiCol_DockingPreview].w));
    }
    // QA-006 teaching: Plot and table colors are independent from unrelated widget backgrounds.
    TEST_CASE("batch3347 plot and table colors match dark style snapshot") {
        Salix::ImGuiThemeData data; ImGuiStyle style; ImGui::StyleColorsDark(&style);
        CHECK(data.plot_lines_hovered_color.r==doctest::Approx(style.Colors[ImGuiCol_PlotLinesHovered].x)); CHECK(data.plot_histogram_color.g==doctest::Approx(style.Colors[ImGuiCol_PlotHistogram].y)); CHECK(data.table_border_strong_color.b==doctest::Approx(style.Colors[ImGuiCol_TableBorderStrong].z));
    }
    // QA-006 teaching: Selection/navigation/modal colors match specific dark-style slots, not one generic highlight.
    TEST_CASE("batch3347 selection navigation and modal colors match dark style snapshot") {
        Salix::ImGuiThemeData data; ImGuiStyle style; ImGui::StyleColorsDark(&style);
        CHECK(data.text_selected_bg_color.a==doctest::Approx(style.Colors[ImGuiCol_TextSelectedBg].w)); CHECK(data.nav_windowing_highlight_color.r==doctest::Approx(style.Colors[ImGuiCol_NavWindowingHighlight].x)); CHECK(data.modal_window_dim_color.a==doctest::Approx(style.Colors[ImGuiCol_ModalWindowDimBg].w));
    }
    // QA-006 teaching: Child, popup and frame scalar settings retain the intended rounding and border metrics.
    TEST_CASE("batch3347 child popup and frame scalar metrics match style snapshot") {
        Salix::ImGuiThemeData data; ImGuiStyle style; ImGui::StyleColorsDark(&style);
        CHECK(data.child_rounding==doctest::Approx(style.ChildRounding)); CHECK(data.popup_rounding==doctest::Approx(style.PopupRounding)); CHECK(data.frame_border_size==doctest::Approx(style.FrameBorderSize));
    }
    // QA-006 teaching: Spacing vectors carry their distinct ImGui defaults without overwriting each other.
    TEST_CASE("batch3347 spacing vectors match deterministic style snapshot") {
        Salix::ImGuiThemeData data; ImGuiStyle style; ImGui::StyleColorsDark(&style);
        CHECK(data.item_inner_spacing.x==doctest::Approx(style.ItemInnerSpacing.x)); CHECK(data.cell_padding.y==doctest::Approx(style.CellPadding.y)); CHECK(data.touch_extra_padding.x==doctest::Approx(style.TouchExtraPadding.x));
    }
    // QA-006 teaching: Changing Alpha through its named registry pointer must update the actual theme's alpha member.
    TEST_CASE("batch3347 registry pointer mutation updates the exact owned alpha field") {
        Salix::ImGuiThemeData data; auto it=std::find_if(data.float_style_vars.begin(),data.float_style_vars.end(),[](const auto& item){return item.first=="Alpha";});
        REQUIRE(it!=data.float_style_vars.end()); REQUIRE(it->second==&data.alpha); *it->second=0.3347f; CHECK(data.alpha==doctest::Approx(0.3347f));
    }
}
TEST_SUITE("Salix::gui::ImGuiThemeDataBatch3847") {
    // QA-006 teaching: All color registry names must be unique and each bound pointer valid for this instance.
    TEST_CASE("batch3847 color registry labels are unique and every pointer is nonnull") {
        Salix::ImGuiThemeData data;
        std::set<std::string> names;
        for (const auto& entry : data.theme_colors) {
            CHECK(entry.second != nullptr);
            CHECK(names.insert(entry.first).second);
        }
        CHECK(names.size() == data.theme_colors.size());
    }

    // QA-006 teaching: All float style registry names must be unique and must point to real owned scalar storage.
    TEST_CASE("batch3847 float registry labels are unique and every pointer is nonnull") {
        Salix::ImGuiThemeData data;
        std::set<std::string> names;
        for (const auto& entry : data.float_style_vars) {
            CHECK(entry.second != nullptr);
            CHECK(names.insert(entry.first).second);
        }
        CHECK(names.size() == data.float_style_vars.size());
    }

    // QA-006 teaching: All vector registry names must be unique and reference valid owned Vector2 members.
    TEST_CASE("batch3847 vector registry labels are unique and every pointer is nonnull") {
        Salix::ImGuiThemeData data;
        std::set<std::string> names;
        for (const auto& entry : data.vector2_style_vars) {
            CHECK(entry.second != nullptr);
            CHECK(names.insert(entry.first).second);
        }
        CHECK(names.size() == data.vector2_style_vars.size());
    }

    // QA-006 teaching: Text color registry is a direct pointer into owned text_color; edits must be visible immediately.
    TEST_CASE("batch3847 Text color binding mutates the owned text color field") {
        Salix::ImGuiThemeData data;
        const auto it = std::find_if(data.theme_colors.begin(), data.theme_colors.end(),
            [](const auto& entry) { return entry.first == "Text"; });
        REQUIRE(it != data.theme_colors.end());
        REQUIRE(it->second == &data.text_color);
        *it->second = Salix::Color(0.11f, 0.22f, 0.33f, 0.44f);
        CHECK(data.text_color == Salix::Color(0.11f, 0.22f, 0.33f, 0.44f));
    }

    // QA-006 teaching: Alpha float binding must expose the same member rather than a copied local variable.
    TEST_CASE("batch3847 Alpha float binding mutates the owned alpha field") {
        Salix::ImGuiThemeData data;
        const auto it = std::find_if(data.float_style_vars.begin(), data.float_style_vars.end(),
            [](const auto& entry) { return entry.first == "Alpha"; });
        REQUIRE(it != data.float_style_vars.end());
        REQUIRE(it->second == &data.alpha);
        *it->second = 0.3847f;
        CHECK(data.alpha == doctest::Approx(0.3847f));
    }

    // QA-006 teaching: WindowPadding binding is a mutable pointer to the theme's vector only.
    TEST_CASE("batch3847 WindowPadding vector binding mutates only the owned vector") {
        Salix::ImGuiThemeData data;
        const auto it = std::find_if(data.vector2_style_vars.begin(), data.vector2_style_vars.end(),
            [](const auto& entry) { return entry.first == "WindowPadding"; });
        REQUIRE(it != data.vector2_style_vars.end());
        REQUIRE(it->second == &data.window_padding);
        const auto frame_before = data.frame_padding;
        *it->second = Salix::Vector2(38.f, 47.f);
        CHECK(data.window_padding == Salix::Vector2(38.f, 47.f));
        CHECK(data.frame_padding == frame_before);
    }

    // QA-006 teaching: Separate theme instances use separate color member addresses for identical registry labels.
    TEST_CASE("batch3847 separate instances bind corresponding color labels to separate storage") {
        Salix::ImGuiThemeData first;
        Salix::ImGuiThemeData second;
        const auto first_it = std::find_if(first.theme_colors.begin(), first.theme_colors.end(),
            [](const auto& entry) { return entry.first == "Button"; });
        const auto second_it = std::find_if(second.theme_colors.begin(), second.theme_colors.end(),
            [](const auto& entry) { return entry.first == "Button"; });
        REQUIRE(first_it != first.theme_colors.end());
        REQUIRE(second_it != second.theme_colors.end());
        CHECK(first_it->second == &first.button_color);
        CHECK(second_it->second == &second.button_color);
        CHECK(first_it->second != second_it->second);
    }

    // QA-006 teaching: std::string name retains embedded NUL bytes as part of its exact length.
    TEST_CASE("batch3847 named constructor preserves embedded null bytes in theme name") {
        const std::string name("Theme\0Data3847", 14);
        Salix::ImGuiThemeData data(name);
        CHECK(data.get_name() == name);
        CHECK(data.get_name().size() == name.size());
        CHECK(data.get_gui_type() == "ImGui");
    }

    // QA-006 teaching: Icon maps are per-theme owned data, not shared global resources.
    TEST_CASE("batch3847 icon maps remain independent between separate theme data instances") {
        Salix::ImGuiThemeData first;
        Salix::ImGuiThemeData second;
        first.icon_paths["Entity"] = "first3847.png";
        second.icon_paths["Entity"] = "second3847.png";
        first.icon_paths["Camera"] = "camera3847.png";
        CHECK(first.icon_paths.at("Entity") == "first3847.png");
        CHECK(second.icon_paths.at("Entity") == "second3847.png");
        CHECK(first.icon_paths.count("Camera") == 1);
        CHECK(second.icon_paths.count("Camera") == 0);
    }

    // QA-006 teaching: Self-referential registry pointers make shallow copying unsafe; type must forbid copying.
    TEST_CASE("batch3847 self-referential theme data is explicitly noncopyable") {
        CHECK_FALSE((std::is_copy_constructible<Salix::ImGuiThemeData>::value));
        CHECK_FALSE((std::is_copy_assignable<Salix::ImGuiThemeData>::value));
        CHECK_FALSE((std::is_move_constructible<Salix::ImGuiThemeData>::value));
        CHECK_FALSE((std::is_move_assignable<Salix::ImGuiThemeData>::value));
    }
}

TEST_SUITE("Salix::gui::ImGuiThemeDataBatch5347") {
    // QA-006 teaching: Default identity and GUI backend remain consistent in later construction variants.
    TEST_CASE("batch5347 default theme identity and GUI type remain canonical") {
        Salix::ImGuiThemeData data;
        CHECK(data.get_name() == "New ImGui Theme");
        CHECK(data.get_gui_type() == "ImGui");
    }

    // QA-006 teaching: Whitespace-heavy named theme labels remain exact, without trimming.
    TEST_CASE("batch5347 named constructor preserves whitespace rich name exactly") {
        const std::string name = "  Theme 5347\t ";
        Salix::ImGuiThemeData data(name);
        CHECK(data.get_name() == name);
        CHECK(data.get_gui_type() == "ImGui");
    }

    // QA-006 teaching: Fallback font metadata must remain internally consistent with the theme's default font choice.
    TEST_CASE("batch5347 font fallback metadata remains internally consistent") {
        Salix::ImGuiThemeData data;
        CHECK(data.default_font_name == "Roboto-Regular");
        CHECK(data.font_family == data.default_font_name);
        CHECK(data.default_font_size == doctest::Approx(20.0f));
        CHECK(data.font_size == doctest::Approx(data.default_font_size));
        CHECK(data.font_scale_main == doctest::Approx(1.0f));
    }

    // QA-006 teaching: Icon map starts empty and admits independent author-specified mappings.
    TEST_CASE("batch5347 icon map begins empty and accepts independent entries") {
        Salix::ImGuiThemeData data;
        REQUIRE(data.icon_paths.empty());
        data.icon_paths["Entity"] = "entity5347.png";
        data.icon_paths["Camera"] = "camera5347.png";
        CHECK(data.icon_paths.size() == 2);
        CHECK(data.icon_paths.at("Entity") == "entity5347.png");
        CHECK(data.icon_paths.at("Camera") == "camera5347.png");
    }

    // QA-006 teaching: Every style binding is required to point to valid instance-owned storage.
    TEST_CASE("batch5347 every style registry entry owns a nonnull pointer") {
        Salix::ImGuiThemeData data;
        for (const auto& entry : data.theme_colors) CHECK(entry.second != nullptr);
        for (const auto& entry : data.float_style_vars) CHECK(entry.second != nullptr);
        for (const auto& entry : data.vector2_style_vars) CHECK(entry.second != nullptr);
    }

    // QA-006 teaching: The Text registry label must resolve to that theme's actual text_color field.
    TEST_CASE("batch5347 Text color registry entry points directly at owned text color") {
        Salix::ImGuiThemeData data;
        const auto it = std::find_if(data.theme_colors.begin(), data.theme_colors.end(),
            [](const auto& entry) { return entry.first == "Text"; });
        REQUIRE(it != data.theme_colors.end());
        CHECK(it->second == &data.text_color);
    }

    // QA-006 teaching: Alpha edits via registry must update the owned float, not a stale snapshot.
    TEST_CASE("batch5347 Alpha registry mutation updates owned scalar field") {
        Salix::ImGuiThemeData data;
        const auto it = std::find_if(data.float_style_vars.begin(), data.float_style_vars.end(),
            [](const auto& entry) { return entry.first == "Alpha"; });
        REQUIRE(it != data.float_style_vars.end());
        REQUIRE(it->second == &data.alpha);
        *it->second = 0.5347f;
        CHECK(data.alpha == doctest::Approx(0.5347f));
    }

    // QA-006 teaching: WindowPadding edits via registry must change exactly that vector member.
    TEST_CASE("batch5347 WindowPadding registry mutation updates owned vector field") {
        Salix::ImGuiThemeData data;
        const auto it = std::find_if(data.vector2_style_vars.begin(), data.vector2_style_vars.end(),
            [](const auto& entry) { return entry.first == "WindowPadding"; });
        REQUIRE(it != data.vector2_style_vars.end());
        REQUIRE(it->second == &data.window_padding);
        *it->second = Salix::Vector2(53.0f, 47.0f);
        CHECK(data.window_padding == Salix::Vector2(53.0f, 47.0f));
    }

    // QA-006 teaching: Two theme objects bind the same label to two different member addresses.
    TEST_CASE("batch5347 separate instances bind same labels to different storage") {
        Salix::ImGuiThemeData first, second;
        const auto a = std::find_if(first.theme_colors.begin(), first.theme_colors.end(),
            [](const auto& entry) { return entry.first == "Button"; });
        const auto b = std::find_if(second.theme_colors.begin(), second.theme_colors.end(),
            [](const auto& entry) { return entry.first == "Button"; });
        REQUIRE(a != first.theme_colors.end());
        REQUIRE(b != second.theme_colors.end());
        CHECK(a->second == &first.button_color);
        CHECK(b->second == &second.button_color);
        CHECK(a->second != b->second);
    }

    // QA-006 teaching: Both copy and move are forbidden because either could invalidate internal registry pointers.
    TEST_CASE("batch5347 self referential theme data remains noncopyable and nonmovable") {
        CHECK_FALSE((std::is_copy_constructible_v<Salix::ImGuiThemeData>));
        CHECK_FALSE((std::is_copy_assignable_v<Salix::ImGuiThemeData>));
        CHECK_FALSE((std::is_move_constructible_v<Salix::ImGuiThemeData>));
        CHECK_FALSE((std::is_move_assignable_v<Salix::ImGuiThemeData>));
    }
}

TEST_SUITE("Salix::gui::ImGuiThemeDataBatch5747") {
    // QA-006 teaching: A fresh default theme retains canonical name/type irrespective of other instances.
    TEST_CASE("batch5747 default identity and GUI type remain canonical") {
        Salix::ImGuiThemeData data;
        CHECK(data.get_name() == "New ImGui Theme");
        CHECK(data.get_gui_type() == "ImGui");
    }

    // QA-006 teaching: Embedded NUL in a custom theme name is stored exactly as std::string data.
    TEST_CASE("batch5747 named constructor preserves embedded null bytes") {
        const std::string name("Theme\0Data5747", 14);
        Salix::ImGuiThemeData data(name);
        CHECK(data.get_name() == name);
        CHECK(data.get_name().size() == name.size());
        CHECK(data.get_gui_type() == "ImGui");
    }

    // QA-006 teaching: Fallback font metadata remains a coherent default without font loading.
    TEST_CASE("batch5747 font fallback metadata remains internally consistent") {
        Salix::ImGuiThemeData data;
        CHECK(data.default_font_name == "Roboto-Regular");
        CHECK(data.default_font_path == "Assets/Fonts/Roboto-Regular.ttf");
        CHECK(data.default_font_size == doctest::Approx(20.0f));
        CHECK(data.font_family == data.default_font_name);
        CHECK(data.font_size == doctest::Approx(data.default_font_size));
        CHECK(data.font_scale_main == doctest::Approx(1.0f));
    }

    // QA-006 teaching: Every registry pointer must be non-null before it is accessed by theme editor.
    TEST_CASE("batch5747 every registry binding pointer is nonnull") {
        Salix::ImGuiThemeData data;
        for (const auto& entry : data.theme_colors) CHECK(entry.second != nullptr);
        for (const auto& entry : data.float_style_vars) CHECK(entry.second != nullptr);
        for (const auto& entry : data.vector2_style_vars) CHECK(entry.second != nullptr);
    }

    // QA-006 teaching: Labels within each of the three registries are unique so UI lookup is unambiguous.
    TEST_CASE("batch5747 registry labels remain unique within each registry") {
        Salix::ImGuiThemeData data;
        std::set<std::string> colors;
        std::set<std::string> floats;
        std::set<std::string> vectors;
        for (const auto& entry : data.theme_colors) CHECK(colors.insert(entry.first).second);
        for (const auto& entry : data.float_style_vars) CHECK(floats.insert(entry.first).second);
        for (const auto& entry : data.vector2_style_vars) CHECK(vectors.insert(entry.first).second);
    }

    // QA-006 teaching: Button color binding addresses the correct owned RGBA field.
    TEST_CASE("batch5747 Button color binding points directly at owned field") {
        Salix::ImGuiThemeData data;
        const auto it = std::find_if(data.theme_colors.begin(), data.theme_colors.end(),
            [](const auto& entry) { return entry.first == "Button"; });
        REQUIRE(it != data.theme_colors.end());
        REQUIRE(it->second == &data.button_color);
        *it->second = Salix::Color(0.57f, 0.47f, 0.25f, 0.75f);
        CHECK(data.button_color == Salix::Color(0.57f, 0.47f, 0.25f, 0.75f));
    }

    // QA-006 teaching: WindowRounding binding edits the owned scalar used for later style application.
    TEST_CASE("batch5747 WindowRounding binding mutates owned scalar field") {
        Salix::ImGuiThemeData data;
        const auto it = std::find_if(data.float_style_vars.begin(), data.float_style_vars.end(),
            [](const auto& entry) { return entry.first == "WindowRounding"; });
        REQUIRE(it != data.float_style_vars.end());
        REQUIRE(it->second == &data.window_rounding);
        *it->second = 5.747f;
        CHECK(data.window_rounding == doctest::Approx(5.747f));
    }

    // QA-006 teaching: ItemSpacing binding edits the owned vector without mutating other spacing members.
    TEST_CASE("batch5747 ItemSpacing binding mutates owned vector field only") {
        Salix::ImGuiThemeData data;
        const auto frame_before = data.frame_padding;
        const auto it = std::find_if(data.vector2_style_vars.begin(), data.vector2_style_vars.end(),
            [](const auto& entry) { return entry.first == "ItemSpacing"; });
        REQUIRE(it != data.vector2_style_vars.end());
        REQUIRE(it->second == &data.item_spacing);
        *it->second = Salix::Vector2(57.0f, 47.0f);
        CHECK(data.item_spacing == Salix::Vector2(57.0f, 47.0f));
        CHECK(data.frame_padding == frame_before);
    }

    // QA-006 teaching: Per-theme icon maps remain independent even when populated with similar keys.
    TEST_CASE("batch5747 icon maps remain independent across instances") {
        Salix::ImGuiThemeData first, second;
        first.icon_paths["Entity"] = "first5747.png";
        second.icon_paths["Entity"] = "second5747.png";
        first.icon_paths["Camera"] = "camera5747.png";
        CHECK(first.icon_paths.at("Entity") == "first5747.png");
        CHECK(second.icon_paths.at("Entity") == "second5747.png");
        CHECK(first.icon_paths.count("Camera") == 1);
        CHECK(second.icon_paths.count("Camera") == 0);
    }

    // QA-006 teaching: Type remains noncopyable and nonmovable to preserve all self-referential bindings.
    TEST_CASE("batch5747 self referential theme data remains noncopyable and nonmovable") {
        CHECK_FALSE((std::is_copy_constructible_v<Salix::ImGuiThemeData>));
        CHECK_FALSE((std::is_copy_assignable_v<Salix::ImGuiThemeData>));
        CHECK_FALSE((std::is_move_constructible_v<Salix::ImGuiThemeData>));
        CHECK_FALSE((std::is_move_assignable_v<Salix::ImGuiThemeData>));
    }
}

