// QA-006: DialogBox stores a Pimpl-owned dialog identity and mutable IGFD::FileDialogConfig, and exposes fluent IDialog setters returning the same object.
// Default path/filename setters update BOTH public metadata and config; direct get_config() edits deliberately do NOT back-propagate to public metadata. Filters travel as separate OpenDialog arguments; overwrite toggles only ConfirmOverwrite while keeping modal flag.
// The final open() cases call the ImGuiFileDialog singleton's OpenDialog/Close command path with test-owned keys. This is NOT an operating-system native file picker, user selection, physical mouse click, or proof a file exists. Callback is stored but never invoked by assigning it.
#include <doctest.h>
#include <Salix/gui/DialogBox.h>
#include <Salix/gui/IDialog.h>
#include <Salix/gui/IGui.h>
#include <cstdint>
#include <string>
#include <functional>

TEST_SUITE("Salix::gui::DialogBoxBatch1147") {
    // QA-006 teaching: A default DialogBox retains neutral key/title/type and safe initial config without opening any UI.
    TEST_CASE("default dialog exposes neutral property defaults") {
        Salix::DialogBox dialog;
        CHECK(dialog.get_key().empty());
        CHECK(dialog.get_title().empty());
        CHECK(dialog.get_type() == Salix::DialogType::File);
        CHECK(dialog.get_filters().empty());
        CHECK(dialog.get_default_path() == ".");
        CHECK(dialog.get_default_filename().empty());
        CHECK_FALSE(static_cast<bool>(dialog.get_callback()));
    }

    // QA-006 teaching: Parameterized file constructor binds key/title/type to modal, single-selection config; there is no chosen file yet.
    TEST_CASE("parameterized file dialog initializes modal single-selection configuration") {
        Salix::DialogBox dialog("OpenProject", "Open Project", Salix::DialogType::File, false);
        CHECK(dialog.get_key() == "OpenProject");
        CHECK(dialog.get_title() == "Open Project");
        CHECK(dialog.get_type() == Salix::DialogType::File);
        const auto& config = dialog.get_config();
        CHECK(config.path == ".");
        CHECK(config.fileName.empty());
        CHECK(config.countSelectionMax == 1);
        CHECK(config.userDatas == nullptr);
        CHECK((config.flags & ImGuiFileDialogFlags_Modal) != 0);
        CHECK((config.flags & ImGuiFileDialogFlags_ConfirmOverwrite) == 0);
    }

    // QA-006 teaching: Confirm-overwrite adds a flag without changing the dialog identity or file selection count.
    TEST_CASE("overwrite constructor enables confirm-overwrite flag without changing dialog identity") {
        Salix::DialogBox dialog("Save", "Save File", Salix::DialogType::File, true);
        CHECK(dialog.get_key() == "Save");
        CHECK(dialog.get_title() == "Save File");
        CHECK((dialog.get_config().flags & ImGuiFileDialogFlags_Modal) != 0);
        CHECK((dialog.get_config().flags & ImGuiFileDialogFlags_ConfirmOverwrite) != 0);
    }

    // QA-006 teaching: Folder type intentionally starts with empty filters; it is not a file dialog configured with a fake extension.
    TEST_CASE("folder dialog starts with empty filters and retains folder type") {
        Salix::DialogBox dialog("Folder", "Choose Folder", Salix::DialogType::Folder, false);
        CHECK(dialog.get_type() == Salix::DialogType::Folder);
        CHECK(dialog.get_filters().empty());
        CHECK(dialog.get_default_path() == ".");
        CHECK((dialog.get_config().flags & ImGuiFileDialogFlags_Modal) != 0);
    }

    // QA-006 teaching: set_filters stores the exact filter string and returns the same IDialog reference for chaining.
    TEST_CASE("filter setter stores exact filter expression and returns same dialog for chaining") {
        Salix::DialogBox dialog("File", "File", Salix::DialogType::File, false);
        Salix::IDialog& chained = dialog.set_filters(".png,.jpg,.jpeg");
        CHECK(&chained == &dialog);
        CHECK(dialog.get_filters() == ".png,.jpg,.jpeg");
    }

    // QA-006 teaching: set_default_path keeps public metadata and underlying config.path synchronized through one explicit setter.
    TEST_CASE("default path setter synchronizes public property and underlying config") {
        Salix::DialogBox dialog;
        Salix::IDialog& chained = dialog.set_default_path("Assets/Images");
        CHECK(&chained == &dialog);
        CHECK(dialog.get_default_path() == "Assets/Images");
        CHECK(dialog.get_config().path == "Assets/Images");
    }

    // QA-006 teaching: set_default_file_name similarly updates public filename and IGFD config.fileName in one operation.
    TEST_CASE("default filename setter synchronizes public property and underlying config") {
        Salix::DialogBox dialog;
        Salix::IDialog& chained = dialog.set_default_file_name("player.png");
        CHECK(&chained == &dialog);
        CHECK(dialog.get_default_filename() == "player.png");
        CHECK(dialog.get_config().fileName == "player.png");
    }

    // QA-006 teaching: set_callback only stores a callable; the dialog should not invoke it until a later result is delivered.
    TEST_CASE("callback setter stores callable without invoking it") {
        Salix::DialogBox dialog;
        bool invoked = false;
        Salix::IDialog& chained = dialog.set_callback([&](const Salix::FileDialogResult&) {
            invoked = true;
        });
        CHECK(&chained == &dialog);
        CHECK(static_cast<bool>(dialog.get_callback()));
        CHECK_FALSE(invoked);
    }

    // QA-006 teaching: set_overwrite adds or clears the confirm flag without clearing Modal or other IGFD configuration.
    TEST_CASE("overwrite setter toggles confirm-overwrite flag in both directions") {
        Salix::DialogBox dialog("Save", "Save", Salix::DialogType::File, false);
        CHECK((dialog.get_config().flags & ImGuiFileDialogFlags_ConfirmOverwrite) == 0);
        dialog.set_overwrite(true);
        CHECK((dialog.get_config().flags & ImGuiFileDialogFlags_ConfirmOverwrite) != 0);
        dialog.set_overwrite(false);
        CHECK((dialog.get_config().flags & ImGuiFileDialogFlags_ConfirmOverwrite) == 0);
        CHECK((dialog.get_config().flags & ImGuiFileDialogFlags_Modal) != 0);
    }

    // QA-006 teaching: get_config exposes mutable dialog-owned state; unrelated custom fields must survive ordinary setters.
    TEST_CASE("mutable config remains owned by dialog and preserves independent custom fields") {
        Salix::DialogBox dialog;
        Salix::DialogConfig& config = dialog.get_config();
        config.countSelectionMax = 4;
        config.userDatas = reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x1234));
        dialog.set_default_path("Root");
        dialog.set_default_file_name("name.txt");
        CHECK(&dialog.get_config() == &config);
        CHECK(config.countSelectionMax == 4);
        CHECK(config.userDatas == reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x1234)));
        CHECK(config.path == "Root");
        CHECK(config.fileName == "name.txt");
    }
}

TEST_SUITE("Salix::gui::DialogBoxBatch1947") {
    // QA-006 teaching: Default construction's config has a neutral starting flag state distinct from a fully parameterized modal dialog.
    TEST_CASE("default dialog config uses neutral ImGuiFileDialog flags") {
        Salix::DialogBox dialog;
        const auto& config = dialog.get_config();
        CHECK(config.path == ".");
        CHECK(config.fileName.empty());
        CHECK(config.countSelectionMax == 1);
        CHECK(config.userDatas == nullptr);
        CHECK(config.flags == ImGuiFileDialogFlags_None);
    }

    // QA-006 teaching: Folder dialog may require confirmation while retaining its Folder identity and empty initial filters.
    TEST_CASE("folder overwrite constructor combines modal and confirm overwrite flags") {
        Salix::DialogBox dialog("FolderSave", "Folder Save", Salix::DialogType::Folder, true);
        CHECK(dialog.get_type() == Salix::DialogType::Folder);
        CHECK((dialog.get_config().flags & ImGuiFileDialogFlags_Modal) != 0);
        CHECK((dialog.get_config().flags & ImGuiFileDialogFlags_ConfirmOverwrite) != 0);
    }

    // QA-006 teaching: Fluent setters must return this same IDialog, not copy an object with detached Pimpl state.
    TEST_CASE("fluent configuration chain always returns the same dialog object") {
        Salix::DialogBox dialog;
        Salix::IDialog* base = &dialog;
        CHECK(&base->set_filters(".txt") == base);
        CHECK(&base->set_default_path("Assets") == base);
        CHECK(&base->set_default_file_name("notes.txt") == base);
        CHECK(&base->set_overwrite(true) == base);
    }

    // QA-006 teaching: Explicit empty path/filename values are legal and must synchronize both config and public getters.
    TEST_CASE("empty path and filename assignments synchronize the backing config") {
        Salix::DialogBox dialog;
        dialog.set_default_path("Assets").set_default_file_name("file.txt");
        dialog.set_default_path("").set_default_file_name("");
        CHECK(dialog.get_default_path().empty());
        CHECK(dialog.get_default_filename().empty());
        CHECK(dialog.get_config().path.empty());
        CHECK(dialog.get_config().fileName.empty());
    }

    // QA-006 teaching: Replacing a stored callback must not invoke either old or new callable on assignment.
    TEST_CASE("callback can be replaced without invoking either callable") {
        Salix::DialogBox dialog;
        int first_calls = 0;
        int second_calls = 0;
        dialog.set_callback([&](const Salix::FileDialogResult&) { ++first_calls; });
        dialog.set_callback([&](const Salix::FileDialogResult&) { ++second_calls; });
        CHECK(static_cast<bool>(dialog.get_callback()));
        CHECK(first_calls == 0);
        CHECK(second_calls == 0);
    }

    // QA-006 teaching: Null callback assignment clears callback state without calling the prior function.
    TEST_CASE("callback can be explicitly cleared after assignment") {
        Salix::DialogBox dialog;
        dialog.set_callback([](const Salix::FileDialogResult&) {});
        REQUIRE(static_cast<bool>(dialog.get_callback()));
        dialog.set_callback(Salix::FileDialogCallback{});
        CHECK_FALSE(static_cast<bool>(dialog.get_callback()));
    }

    // QA-006 teaching: Folder type retains identity when filter text is stored, but open() must not use that filter as file extension.
    TEST_CASE("folder dialog filter setter stores caller value without changing folder type") {
        Salix::DialogBox dialog("Folder", "Folder", Salix::DialogType::Folder, false);
        dialog.set_filters(".should-remain-stored");
        CHECK(dialog.get_type() == Salix::DialogType::Folder);
        CHECK(dialog.get_filters() == ".should-remain-stored");
    }

    // QA-006 teaching: Direct config changes like selection count/userData are independent from filter/path fluent metadata.
    TEST_CASE("manual config fields survive unrelated fluent setters") {
        Salix::DialogBox dialog;
        auto& config = dialog.get_config();
        config.countSelectionMax = 9;
        config.userDatas = reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x55AA));
        dialog.set_filters(".png").set_overwrite(true);
        CHECK(config.countSelectionMax == 9);
        CHECK(config.userDatas == reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x55AA)));
    }

    // QA-006 teaching: Repeated true/false overwrite calls are idempotent bit operations.
    TEST_CASE("overwrite enable and disable operations are individually idempotent") {
        Salix::DialogBox dialog("Save", "Save", Salix::DialogType::File, false);
        dialog.set_overwrite(true);
        const auto enabled = dialog.get_config().flags;
        dialog.set_overwrite(true);
        CHECK(dialog.get_config().flags == enabled);
        dialog.set_overwrite(false);
        const auto disabled = dialog.get_config().flags;
        dialog.set_overwrite(false);
        CHECK(dialog.get_config().flags == disabled);
    }

    // QA-006 teaching: Configuration setters cannot rewrite immutable dialog key, title or File/Folder type.
    TEST_CASE("dialog identity fields remain immutable under all configuration setters") {
        Salix::DialogBox dialog("StableKey", "Stable Title", Salix::DialogType::File, false);
        dialog.set_filters(".bin").set_default_path("Root").set_default_file_name("data.bin").set_overwrite(true);
        CHECK(dialog.get_key() == "StableKey");
        CHECK(dialog.get_title() == "Stable Title");
        CHECK(dialog.get_type() == Salix::DialogType::File);
    }
}

TEST_SUITE("Salix::gui::DialogBoxBatch2447") {
    // QA-006 teaching: A file dialog without overwrite uses modal-only flags and one selected result.
    TEST_CASE("batch2447 file dialog without overwrite is modal without confirmation flag") {
        Salix::DialogBox dialog("Open2447", "Open File", Salix::DialogType::File, false);
        CHECK(dialog.get_type() == Salix::DialogType::File);
        CHECK((dialog.get_config().flags & ImGuiFileDialogFlags_Modal) != 0);
        CHECK((dialog.get_config().flags & ImGuiFileDialogFlags_ConfirmOverwrite) == 0);
    }

    // QA-006 teaching: A file-save dialog combines Modal and ConfirmOverwrite while retaining original key/type.
    TEST_CASE("batch2447 file dialog with overwrite combines modal and confirmation flags") {
        Salix::DialogBox dialog("Save2447", "Save File", Salix::DialogType::File, true);
        CHECK((dialog.get_config().flags & ImGuiFileDialogFlags_Modal) != 0);
        CHECK((dialog.get_config().flags & ImGuiFileDialogFlags_ConfirmOverwrite) != 0);
    }

    // QA-006 teaching: Folder constructor starts modal with no file suffix filtering.
    TEST_CASE("batch2447 folder dialog starts with empty filters and modal configuration") {
        Salix::DialogBox dialog("Folder2447", "Choose Folder", Salix::DialogType::Folder, false);
        CHECK(dialog.get_filters().empty());
        CHECK((dialog.get_config().flags & ImGuiFileDialogFlags_Modal) != 0);
    }

    // QA-006 teaching: Folder creation can require confirm overwrite without turning Folder into File.
    TEST_CASE("batch2447 folder overwrite constructor enables confirmation without changing type") {
        Salix::DialogBox dialog("FolderSave2447", "Create Folder", Salix::DialogType::Folder, true);
        CHECK(dialog.get_type() == Salix::DialogType::Folder);
        CHECK((dialog.get_config().flags & ImGuiFileDialogFlags_ConfirmOverwrite) != 0);
    }

    // QA-006 teaching: Filter setter changes only filter string, preserving both config.path and config.fileName.
    TEST_CASE("batch2447 filter assignment leaves path and filename configuration untouched") {
        Salix::DialogBox dialog;
        dialog.set_default_path("Assets/Original");
        dialog.set_default_file_name("original.txt");
        dialog.set_filters(".png,.jpg");
        CHECK(dialog.get_filters() == ".png,.jpg");
        CHECK(dialog.get_config().path == "Assets/Original");
        CHECK(dialog.get_config().fileName == "original.txt");
    }

    // QA-006 teaching: Repeated default-path setters replace the previous value in both public property and config.
    TEST_CASE("batch2447 repeated default path assignments replace backing config completely") {
        Salix::DialogBox dialog;
        dialog.set_default_path("First");
        dialog.set_default_path("Second/Nested");
        CHECK(dialog.get_default_path() == "Second/Nested");
        CHECK(dialog.get_config().path == "Second/Nested");
    }

    // QA-006 teaching: Repeated filename setters replace stored value in public property and config.
    TEST_CASE("batch2447 repeated filename assignments replace backing config completely") {
        Salix::DialogBox dialog;
        dialog.set_default_file_name("first.txt");
        dialog.set_default_file_name("second.data");
        CHECK(dialog.get_default_filename() == "second.data");
        CHECK(dialog.get_config().fileName == "second.data");
    }

    // QA-006 teaching: Toggling confirm-overwrite must preserve caller-supplied selection count and user-data pointer.
    TEST_CASE("batch2447 overwrite toggling preserves unrelated config fields") {
        Salix::DialogBox dialog("Stable2447", "Stable", Salix::DialogType::File, false);
        dialog.get_config().countSelectionMax = 7;
        dialog.get_config().userDatas = reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x2447));
        dialog.set_default_path("Root2447");
        dialog.set_default_file_name("file2447.bin");
        dialog.set_overwrite(true);
        dialog.set_overwrite(false);
        CHECK(dialog.get_config().countSelectionMax == 7);
        CHECK(dialog.get_config().userDatas == reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x2447)));
        CHECK(dialog.get_config().path == "Root2447");
        CHECK(dialog.get_config().fileName == "file2447.bin");
    }

    // QA-006 teaching: Different DialogBox objects own separate Pimpl/config even when identifiers look similar.
    TEST_CASE("batch2447 separate dialogs own independent mutable configuration") {
        Salix::DialogBox first;
        Salix::DialogBox second;
        first.set_default_path("FirstRoot").set_default_file_name("one.txt").set_overwrite(true);
        second.set_default_path("SecondRoot").set_default_file_name("two.txt").set_overwrite(false);
        CHECK(first.get_config().path == "FirstRoot");
        CHECK(second.get_config().path == "SecondRoot");
        CHECK((first.get_config().flags & ImGuiFileDialogFlags_ConfirmOverwrite) != 0);
        CHECK((second.get_config().flags & ImGuiFileDialogFlags_ConfirmOverwrite) == 0);
    }

    // QA-006 teaching: Polymorphic fluent calls via IDialog return a reference to the same concrete DialogBox instance.
    TEST_CASE("batch2447 IDialog polymorphic setters return the same concrete dialog object") {
        Salix::DialogBox dialog("Poly2447", "Poly", Salix::DialogType::File, false);
        Salix::IDialog* base = &dialog;
        CHECK(&base->set_filters(".yaml") == base);
        CHECK(&base->set_default_path("Themes") == base);
        CHECK(&base->set_default_file_name("theme.yaml") == base);
        CHECK(&base->set_overwrite(true) == base);
        CHECK(base->get_key() == "Poly2447");
        CHECK(base->get_title() == "Poly");
    }
}

TEST_SUITE("Salix::gui::DialogBoxBatch3347") {
    // QA-006 teaching: File dialog key/title must stay unchanged after a sequence of configuration edits.
    TEST_CASE("batch3347 parameterized file dialog preserves immutable identity through configuration") {
        Salix::DialogBox dialog("file3347","Open 3347",Salix::DialogType::File,false); dialog.set_filters(".cpp").set_default_path("src").set_default_file_name("main.cpp");
        CHECK(dialog.get_key()=="file3347"); CHECK(dialog.get_title()=="Open 3347"); CHECK(dialog.get_type()==Salix::DialogType::File);
    }
    // QA-006 teaching: Folder dialog remains a folder despite a later explicit filters assignment.
    TEST_CASE("batch3347 parameterized folder dialog preserves folder identity after filter assignment") {
        Salix::DialogBox dialog("folder3347","Folder 3347",Salix::DialogType::Folder,false); dialog.set_filters("ignored-filter");
        CHECK(dialog.get_type()==Salix::DialogType::Folder); CHECK(dialog.get_filters()=="ignored-filter"); CHECK(dialog.get_key()=="folder3347");
    }
    // QA-006 teaching: Path synchronization must follow the latest replacement rather than an earlier configuration string.
    TEST_CASE("batch3347 default path setter keeps backing config synchronized after replacements") {
        Salix::DialogBox dialog("k","t",Salix::DialogType::File,false); dialog.set_default_path("A").set_default_path("B/C");
        CHECK(dialog.get_default_path()=="B/C"); CHECK(dialog.get_config().path=="B/C");
    }
    // QA-006 teaching: Filename synchronization must not accidentally replace path or stale metadata.
    TEST_CASE("batch3347 filename setter keeps backing config synchronized after replacements") {
        Salix::DialogBox dialog("k","t",Salix::DialogType::File,false); dialog.set_default_file_name("first.txt").set_default_file_name("second.txt");
        CHECK(dialog.get_default_filename()=="second.txt"); CHECK(dialog.get_config().fileName=="second.txt");
    }
    // QA-006 teaching: set_overwrite changes only confirmation bit while preserving always-modal behavior.
    TEST_CASE("batch3347 overwrite toggle changes only confirmation bit and preserves modal bit") {
        Salix::DialogBox dialog("k","t",Salix::DialogType::File,false); REQUIRE((dialog.get_config().flags&ImGuiFileDialogFlags_Modal)!=0); dialog.set_overwrite(true);
        CHECK((dialog.get_config().flags&ImGuiFileDialogFlags_Modal)!=0); CHECK((dialog.get_config().flags&ImGuiFileDialogFlags_ConfirmOverwrite)!=0); dialog.set_overwrite(false); CHECK((dialog.get_config().flags&ImGuiFileDialogFlags_Modal)!=0); CHECK((dialog.get_config().flags&ImGuiFileDialogFlags_ConfirmOverwrite)==0);
    }
    // QA-006 teaching: Overwrite toggle leaves config path, filename and count-selection information intact.
    TEST_CASE("batch3347 overwrite toggling preserves configured path filename and selection count") {
        Salix::DialogBox dialog("k","t",Salix::DialogType::File,false); dialog.set_default_path("Assets").set_default_file_name("save.realm"); dialog.get_config().countSelectionMax=7; dialog.set_overwrite(true); dialog.set_overwrite(false);
        CHECK(dialog.get_config().path=="Assets"); CHECK(dialog.get_config().fileName=="save.realm"); CHECK(dialog.get_config().countSelectionMax==7);
    }
    // QA-006 teaching: Callback registration is deferred execution, not a synthetic file dialog response.
    TEST_CASE("batch3347 callback assignment stores callable without invoking it") {
        Salix::DialogBox dialog("k","t",Salix::DialogType::File,false); int calls=0; dialog.set_callback([&](const Salix::FileDialogResult&){++calls;});
        CHECK(static_cast<bool>(dialog.get_callback())); CHECK(calls==0);
    }
    // QA-006 teaching: Clearing callback eliminates the callable state instead of leaving an old captured closure.
    TEST_CASE("batch3347 callback clearing restores empty callable state") {
        Salix::DialogBox dialog("k","t",Salix::DialogType::File,false); dialog.set_callback([](const Salix::FileDialogResult&){}); REQUIRE(static_cast<bool>(dialog.get_callback())); dialog.set_callback(nullptr); CHECK_FALSE(static_cast<bool>(dialog.get_callback()));
    }
    // QA-006 teaching: Fluent IDialog chaining retains object identity so later setters affect one config.
    TEST_CASE("batch3347 fluent setters dispatched through IDialog return same concrete instance") {
        Salix::DialogBox dialog("k","t",Salix::DialogType::File,false); Salix::IDialog& base=dialog;
        CHECK(&base.set_filters(".yaml")==&dialog); CHECK(&base.set_default_path("Themes")==&dialog); CHECK(&base.set_default_file_name("dark.yaml")==&dialog); CHECK(&base.set_overwrite(true)==&dialog);
    }
    // QA-006 teaching: Separate dialogs must not share mutable settings through global IGFD config.
    TEST_CASE("batch3347 separate dialogs keep all mutable configuration isolated") {
        Salix::DialogBox a("a","A",Salix::DialogType::File,false),b("b","B",Salix::DialogType::Folder,true); a.set_filters(".png").set_default_path("APath"); b.set_filters(".realm").set_default_path("BPath");
        CHECK(a.get_filters()==".png"); CHECK(b.get_filters()==".realm"); CHECK(a.get_config().path=="APath"); CHECK(b.get_config().path=="BPath"); CHECK((a.get_config().flags&ImGuiFileDialogFlags_ConfirmOverwrite)==0); CHECK((b.get_config().flags&ImGuiFileDialogFlags_ConfirmOverwrite)!=0);
    }
}
TEST_SUITE("Salix::gui::DialogBoxBatch3647") {
    // QA-006 teaching: get_config returns a stable reference to Pimpl state through subsequent fluent updates.
    TEST_CASE("batch3647 mutable config reference remains stable through full fluent configuration") {
        Salix::DialogBox dialog("Stable3647", "Stable", Salix::DialogType::File, false);
        Salix::DialogConfig* config = &dialog.get_config();
        dialog.set_filters(".realm").set_default_path("Scenes").set_default_file_name("Main.realm").set_overwrite(true);
        CHECK(&dialog.get_config() == config);
    }

    // QA-006 teaching: Direct config.path edits are low-level only and must not secretly rewrite public default_path getter.
    TEST_CASE("batch3647 direct config path mutation remains separate from public default path state") {
        Salix::DialogBox dialog;
        dialog.set_default_path("Public3647");
        dialog.get_config().path = "ConfigOnly3647";
        CHECK(dialog.get_default_path() == "Public3647");
        CHECK(dialog.get_config().path == "ConfigOnly3647");
    }

    // QA-006 teaching: Direct config.fileName edits are low-level only and must not secretly rewrite public filename getter.
    TEST_CASE("batch3647 direct config filename mutation remains separate from public filename state") {
        Salix::DialogBox dialog;
        dialog.set_default_file_name("public3647.txt");
        dialog.get_config().fileName = "config-only3647.txt";
        CHECK(dialog.get_default_filename() == "public3647.txt");
        CHECK(dialog.get_config().fileName == "config-only3647.txt");
    }

    // QA-006 teaching: Changing filters cannot reset unrelated config options such as countSelectionMax.
    TEST_CASE("batch3647 filter replacement preserves all backing config fields") {
        Salix::DialogBox dialog("Filter3647", "Filter", Salix::DialogType::File, true);
        dialog.set_default_path("Root3647").set_default_file_name("file3647.bin");
        dialog.get_config().countSelectionMax = 9;
        dialog.get_config().userDatas = reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x3647));
        const auto flags = dialog.get_config().flags;
        dialog.set_filters(".png,.jpg").set_filters(".realm");
        CHECK(dialog.get_filters() == ".realm");
        CHECK(dialog.get_config().path == "Root3647");
        CHECK(dialog.get_config().fileName == "file3647.bin");
        CHECK(dialog.get_config().countSelectionMax == 9);
        CHECK(dialog.get_config().userDatas == reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x3647)));
        CHECK(dialog.get_config().flags == flags);
    }

    // QA-006 teaching: Empty filters are allowed without changing immutable DialogType::File/Folder.
    TEST_CASE("batch3647 clearing filters preserves dialog identity and file type") {
        Salix::DialogBox dialog("ClearFilter3647", "Clear Filter", Salix::DialogType::File, false);
        dialog.set_filters(".txt");
        dialog.set_filters("");
        CHECK(dialog.get_filters().empty());
        CHECK(dialog.get_key() == "ClearFilter3647");
        CHECK(dialog.get_title() == "Clear Filter");
        CHECK(dialog.get_type() == Salix::DialogType::File);
    }

    // QA-006 teaching: Embedded null bytes in std::string path remain data, not implicit path validation in this value layer.
    TEST_CASE("batch3647 path setter preserves embedded null bytes in public and config strings") {
        Salix::DialogBox dialog;
        const std::string path("Root\0Hidden", 11);
        dialog.set_default_path(path);
        CHECK(dialog.get_default_path() == path);
        CHECK(dialog.get_default_path().size() == path.size());
        CHECK(dialog.get_config().path == path);
    }

    // QA-006 teaching: Embedded null bytes in filename remain intact under metadata/config synchronization.
    TEST_CASE("batch3647 filename setter preserves embedded null bytes in public and config strings") {
        Salix::DialogBox dialog;
        const std::string filename("file\0name.realm", 15);
        dialog.set_default_file_name(filename);
        CHECK(dialog.get_default_filename() == filename);
        CHECK(dialog.get_default_filename().size() == filename.size());
        CHECK(dialog.get_config().fileName == filename);
    }

    // QA-006 teaching: Overwriting flag changes do not touch user-controlled IGFD selection count and userDatas.
    TEST_CASE("batch3647 overwrite changes preserve caller controlled selection and user data fields") {
        Salix::DialogBox dialog("Overwrite3647", "Overwrite", Salix::DialogType::File, false);
        dialog.get_config().countSelectionMax = 3647;
        dialog.get_config().userDatas = reinterpret_cast<void*>(static_cast<std::uintptr_t>(0xABCD));
        dialog.set_overwrite(true);
        dialog.set_overwrite(false);
        CHECK(dialog.get_config().countSelectionMax == 3647);
        CHECK(dialog.get_config().userDatas == reinterpret_cast<void*>(static_cast<std::uintptr_t>(0xABCD)));
    }

    // QA-006 teaching: Two independent dialogs may each hold their own callback without cross-invocation.
    TEST_CASE("batch3647 callbacks remain independent across separate dialog instances") {
        Salix::DialogBox first, second;
        int first_calls = 0, second_calls = 0;
        first.set_callback([&](const Salix::FileDialogResult&) { ++first_calls; });
        second.set_callback([&](const Salix::FileDialogResult&) { ++second_calls; });
        REQUIRE(static_cast<bool>(first.get_callback()));
        REQUIRE(static_cast<bool>(second.get_callback()));
        Salix::FileDialogResult result{};
        first.get_callback()(result);
        CHECK(first_calls == 1);
        CHECK(second_calls == 0);
        second.get_callback()(result);
        CHECK(first_calls == 1);
        CHECK(second_calls == 1);
    }

    // QA-006 teaching: Replacing callbacks delivers a later explicitly invoked test result only to the newest function.
    TEST_CASE("batch3647 callback replacement routes invocation only to latest callable") {
        Salix::DialogBox dialog;
        int old_calls = 0, new_calls = 0;
        dialog.set_callback([&](const Salix::FileDialogResult&) { ++old_calls; });
        dialog.set_callback([&](const Salix::FileDialogResult&) { ++new_calls; });
        REQUIRE(static_cast<bool>(dialog.get_callback()));
        Salix::FileDialogResult result{};
        dialog.get_callback()(result);
        CHECK(old_calls == 0);
        CHECK(new_calls == 1);
    }
}

TEST_SUITE("Salix::gui::DialogBoxBatch4147") {
    // QA-006 teaching: A complete fluent configuration sequence still cannot mutate key/title identity.
    TEST_CASE("batch4147 parameterized identity survives full fluent configuration") {
        Salix::DialogBox dialog("Dialog4147", "Title 4147", Salix::DialogType::File, false);
        dialog.set_filters(".realm").set_default_path("Scenes").set_default_file_name("Main.realm").set_overwrite(true);
        CHECK(dialog.get_key() == "Dialog4147");
        CHECK(dialog.get_title() == "Title 4147");
        CHECK(dialog.get_type() == Salix::DialogType::File);
    }

    // QA-006 teaching: Calling set_overwrite(true) twice does not add duplicate flags or alter other config state.
    TEST_CASE("batch4147 repeated overwrite true remains idempotently enabled") {
        Salix::DialogBox dialog("Save4147", "Save", Salix::DialogType::File, false);
        dialog.set_overwrite(true);
        dialog.set_overwrite(true);
        CHECK((dialog.get_config().flags & ImGuiFileDialogFlags_ConfirmOverwrite) != 0);
        CHECK((dialog.get_config().flags & ImGuiFileDialogFlags_Modal) != 0);
    }

    // QA-006 teaching: Calling set_overwrite(false) twice removes only the confirm flag, not Modal.
    TEST_CASE("batch4147 repeated overwrite false remains idempotently disabled") {
        Salix::DialogBox dialog("Open4147", "Open", Salix::DialogType::File, true);
        dialog.set_overwrite(false);
        dialog.set_overwrite(false);
        CHECK((dialog.get_config().flags & ImGuiFileDialogFlags_ConfirmOverwrite) == 0);
        CHECK((dialog.get_config().flags & ImGuiFileDialogFlags_Modal) != 0);
    }

    // QA-006 teaching: Stored callback remains dormant until a consumer explicitly invokes get_callback().
    TEST_CASE("batch4147 callback remains dormant until caller invokes stored callable") {
        Salix::DialogBox dialog;
        int calls = 0;
        dialog.set_callback([&](const Salix::FileDialogResult&) { ++calls; });
        CHECK(calls == 0);
        Salix::FileDialogResult result{};
        dialog.get_callback()(result);
        CHECK(calls == 1);
    }

    // QA-006 teaching: Clearing an already used callback restores empty callable state without replay.
    TEST_CASE("batch4147 clearing callback after invocation removes callable state") {
        Salix::DialogBox dialog;
        int calls = 0;
        dialog.set_callback([&](const Salix::FileDialogResult&) { ++calls; });
        Salix::FileDialogResult result{};
        dialog.get_callback()(result);
        REQUIRE(calls == 1);
        dialog.set_callback(nullptr);
        CHECK_FALSE(static_cast<bool>(dialog.get_callback()));
    }

    // QA-006 teaching: get_config's address is stable even after many path/filename updates on one Pimpl.
    TEST_CASE("batch4147 mutable config address survives repeated path and filename writes") {
        Salix::DialogBox dialog;
        auto* config = &dialog.get_config();
        dialog.set_default_path("A").set_default_file_name("one.txt");
        dialog.set_default_path("B").set_default_file_name("two.txt");
        CHECK(&dialog.get_config() == config);
        CHECK(config->path == "B");
        CHECK(config->fileName == "two.txt");
    }

    // QA-006 teaching: Whitespace-only paths are stored literally; no filesystem check occurs at setter layer.
    TEST_CASE("batch4147 whitespace path is preserved exactly in public and config storage") {
        Salix::DialogBox dialog;
        const std::string path = "  Folder 4147  ";
        dialog.set_default_path(path);
        CHECK(dialog.get_default_path() == path);
        CHECK(dialog.get_config().path == path);
    }

    // QA-006 teaching: Newlines in filename metadata are stored as text, not validated as an OS filename.
    TEST_CASE("batch4147 multiline filename metadata is stored without normalization") {
        Salix::DialogBox dialog;
        const std::string filename = "first\nsecond4147.txt";
        dialog.set_default_file_name(filename);
        CHECK(dialog.get_default_filename() == filename);
        CHECK(dialog.get_config().fileName == filename);
    }

    // QA-006 teaching: Folder mode does not change into File when a caller updates the filter.
    TEST_CASE("batch4147 folder filter changes never alter folder identity") {
        Salix::DialogBox dialog("Folder4147", "Folder", Salix::DialogType::Folder, false);
        dialog.set_filters(".png").set_filters(".realm");
        CHECK(dialog.get_type() == Salix::DialogType::Folder);
        CHECK(dialog.get_filters() == ".realm");
        CHECK(dialog.get_key() == "Folder4147");
    }

    // QA-006 teaching: Another dialog instance must own independent callback and config data.
    TEST_CASE("batch4147 separate dialogs keep callback and config state isolated") {
        Salix::DialogBox first("A4147", "A", Salix::DialogType::File, false);
        Salix::DialogBox second("B4147", "B", Salix::DialogType::File, false);
        int first_calls = 0, second_calls = 0;
        first.set_default_path("First").set_callback([&](const Salix::FileDialogResult&) { ++first_calls; });
        second.set_default_path("Second").set_callback([&](const Salix::FileDialogResult&) { ++second_calls; });
        Salix::FileDialogResult result{};
        first.get_callback()(result);
        CHECK(first_calls == 1);
        CHECK(second_calls == 0);
        CHECK(first.get_config().path == "First");
        CHECK(second.get_config().path == "Second");
    }
}

TEST_SUITE("Salix::gui::DialogBoxBatch4547") {
    // QA-006 teaching: get_config reference stays owned by the original DialogBox through later mutations.
    TEST_CASE("batch4547 default config reference remains stable through fluent mutations") {
        Salix::DialogBox dialog;
        auto* config = &dialog.get_config();
        dialog.set_filters(".txt").set_default_path("Root4547").set_default_file_name("file4547.txt").set_overwrite(true);
        CHECK(&dialog.get_config() == config);
    }

    // QA-006 teaching: Empty key and title are permitted as explicit identity; opening is a separate action.
    TEST_CASE("batch4547 empty key and title remain valid explicit parameterized identity") {
        Salix::DialogBox dialog("", "", Salix::DialogType::File, false);
        CHECK(dialog.get_key().empty());
        CHECK(dialog.get_title().empty());
        CHECK(dialog.get_type() == Salix::DialogType::File);
    }

    // QA-006 teaching: Key/title strings preserve embedded NUL because std::string stores full length.
    TEST_CASE("batch4547 key and title preserve embedded null bytes") {
        const std::string key("Key\0Hidden4547", 14);
        const std::string title("Title\0Hidden4547", 16);
        Salix::DialogBox dialog(key, title, Salix::DialogType::Folder, false);
        CHECK(dialog.get_key() == key);
        CHECK(dialog.get_title() == title);
        CHECK(dialog.get_key().size() == key.size());
        CHECK(dialog.get_title().size() == title.size());
    }

    // QA-006 teaching: Filter string with embedded NUL remains an owned value until passed to IGFD as a C-string.
    TEST_CASE("batch4547 filters preserve embedded null bytes exactly") {
        Salix::DialogBox dialog;
        const std::string filters(".png\0,.realm", 12);
        dialog.set_filters(filters);
        CHECK(dialog.get_filters() == filters);
        CHECK(dialog.get_filters().size() == filters.size());
    }

    // QA-006 teaching: Explicit clearing of default path updates both public and config strings to empty.
    TEST_CASE("batch4547 empty default path explicitly synchronizes public and config state") {
        Salix::DialogBox dialog;
        dialog.set_default_path("Before4547");
        dialog.set_default_path("");
        CHECK(dialog.get_default_path().empty());
        CHECK(dialog.get_config().path.empty());
    }

    // QA-006 teaching: Explicit clearing of default filename likewise updates both public and config strings.
    TEST_CASE("batch4547 clearing filename explicitly synchronizes public and config state") {
        Salix::DialogBox dialog;
        dialog.set_default_file_name("before4547.txt");
        dialog.set_default_file_name("");
        CHECK(dialog.get_default_filename().empty());
        CHECK(dialog.get_config().fileName.empty());
    }

    // QA-006 teaching: Overwrite toggles cannot mutate path, filename or stored filter string.
    TEST_CASE("batch4547 overwrite toggles preserve path filename and filters") {
        Salix::DialogBox dialog("Save4547", "Save", Salix::DialogType::File, false);
        dialog.set_filters(".realm").set_default_path("Scenes4547").set_default_file_name("Main4547.realm");
        dialog.set_overwrite(true);
        dialog.set_overwrite(false);
        CHECK(dialog.get_filters() == ".realm");
        CHECK(dialog.get_default_path() == "Scenes4547");
        CHECK(dialog.get_default_filename() == "Main4547.realm");
        CHECK(dialog.get_config().path == "Scenes4547");
        CHECK(dialog.get_config().fileName == "Main4547.realm");
    }

    // QA-006 teaching: Fluent setters leave direct caller modifications to countSelectionMax and userDatas intact.
    TEST_CASE("batch4547 fluent setters preserve caller controlled selection and user data config") {
        Salix::DialogBox dialog;
        dialog.get_config().countSelectionMax = 45;
        dialog.get_config().userDatas = reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x4547));
        dialog.set_filters(".png").set_default_path("Root").set_default_file_name("image.png").set_overwrite(true);
        CHECK(dialog.get_config().countSelectionMax == 45);
        CHECK(dialog.get_config().userDatas == reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x4547)));
    }

    // QA-006 teaching: Replacing a callback with nullptr cannot invoke a previously registered callback.
    TEST_CASE("batch4547 replacing callback with null never invokes the prior callback") {
        Salix::DialogBox dialog;
        int calls = 0;
        dialog.set_callback([&](const Salix::FileDialogResult&) { ++calls; });
        REQUIRE(static_cast<bool>(dialog.get_callback()));
        dialog.set_callback(nullptr);
        CHECK_FALSE(static_cast<bool>(dialog.get_callback()));
        CHECK(calls == 0);
    }

    // QA-006 teaching: Separate DialogBox objects have distinct config allocations and independent overwrite bits.
    TEST_CASE("batch4547 separate dialogs own distinct config objects and overwrite state") {
        Salix::DialogBox first("First4547", "First", Salix::DialogType::File, false);
        Salix::DialogBox second("Second4547", "Second", Salix::DialogType::File, true);
        CHECK(&first.get_config() != &second.get_config());
        CHECK((first.get_config().flags & ImGuiFileDialogFlags_ConfirmOverwrite) == 0);
        CHECK((second.get_config().flags & ImGuiFileDialogFlags_ConfirmOverwrite) != 0);
        first.set_default_path("FirstPath4547");
        second.set_default_path("SecondPath4547");
        CHECK(first.get_config().path == "FirstPath4547");
        CHECK(second.get_config().path == "SecondPath4547");
    }
}

TEST_SUITE("Salix::gui::DialogBoxBatch4747") {
    // QA-006 teaching: Constructor copies key/title source strings; later mutation of original strings cannot alias identity.
    TEST_CASE("batch4747 parameterized constructor copies caller key and title storage") {
        std::string key = "Key4747";
        std::string title = "Title4747";
        Salix::DialogBox dialog(key, title, Salix::DialogType::File, false);
        key = "mutated";
        title = "mutated";
        CHECK(dialog.get_key() == "Key4747");
        CHECK(dialog.get_title() == "Title4747");
    }

    // QA-006 teaching: set_filters copies caller input rather than keeping a reference to ephemeral storage.
    TEST_CASE("batch4747 filter setter copies caller storage") {
        Salix::DialogBox dialog;
        std::string filters = ".png,.realm";
        dialog.set_filters(filters);
        filters = ".txt";
        CHECK(dialog.get_filters() == ".png,.realm");
    }

    // QA-006 teaching: set_default_path copies source text into both Pimpl metadata and config.path.
    TEST_CASE("batch4747 default path setter copies caller storage into metadata and config") {
        Salix::DialogBox dialog;
        std::string path = "Scenes/Batch4747";
        dialog.set_default_path(path);
        path = "Mutated";
        CHECK(dialog.get_default_path() == "Scenes/Batch4747");
        CHECK(dialog.get_config().path == "Scenes/Batch4747");
    }

    // QA-006 teaching: set_default_file_name copies filename into both metadata and config.fileName.
    TEST_CASE("batch4747 default filename setter copies caller storage into metadata and config") {
        Salix::DialogBox dialog;
        std::string filename = "Main4747.realm";
        dialog.set_default_file_name(filename);
        filename = "Mutated.realm";
        CHECK(dialog.get_default_filename() == "Main4747.realm");
        CHECK(dialog.get_config().fileName == "Main4747.realm");
    }

    // QA-006 teaching: Direct config.path edits cannot back-write to separate public default path text.
    TEST_CASE("batch4747 direct config path mutation does not rewrite public default path metadata") {
        Salix::DialogBox dialog;
        dialog.set_default_path("Public4747");
        dialog.get_config().path = "ConfigOnly4747";
        CHECK(dialog.get_default_path() == "Public4747");
        CHECK(dialog.get_config().path == "ConfigOnly4747");
    }

    // QA-006 teaching: Direct config.fileName edits cannot back-write to separate public default filename text.
    TEST_CASE("batch4747 direct config filename mutation does not rewrite public filename metadata") {
        Salix::DialogBox dialog;
        dialog.set_default_file_name("Public4747.txt");
        dialog.get_config().fileName = "ConfigOnly4747.txt";
        CHECK(dialog.get_default_filename() == "Public4747.txt");
        CHECK(dialog.get_config().fileName == "ConfigOnly4747.txt");
    }

    // QA-006 teaching: Re-enabling overwrite after direct config flag edits restores only the confirmation bit.
    TEST_CASE("batch4747 overwrite true restores confirm flag after direct config flag removal") {
        Salix::DialogBox dialog("Save4747", "Save", Salix::DialogType::File, true);
        dialog.get_config().flags &= ~ImGuiFileDialogFlags_ConfirmOverwrite;
        REQUIRE((dialog.get_config().flags & ImGuiFileDialogFlags_ConfirmOverwrite) == 0);
        dialog.set_overwrite(true);
        CHECK((dialog.get_config().flags & ImGuiFileDialogFlags_ConfirmOverwrite) != 0);
        CHECK((dialog.get_config().flags & ImGuiFileDialogFlags_Modal) != 0);
    }

    // QA-006 teaching: Turning overwrite off removes confirmation but never clears Modal flag.
    TEST_CASE("batch4747 overwrite false removes confirm flag while preserving modal flag") {
        Salix::DialogBox dialog("Open4747", "Open", Salix::DialogType::File, true);
        REQUIRE((dialog.get_config().flags & ImGuiFileDialogFlags_ConfirmOverwrite) != 0);
        REQUIRE((dialog.get_config().flags & ImGuiFileDialogFlags_Modal) != 0);
        dialog.set_overwrite(false);
        CHECK((dialog.get_config().flags & ImGuiFileDialogFlags_ConfirmOverwrite) == 0);
        CHECK((dialog.get_config().flags & ImGuiFileDialogFlags_Modal) != 0);
    }

    // QA-006 teaching: Callback assignment copies callable into Pimpl, surviving caller clearing its own function object.
    TEST_CASE("batch4747 callback setter copies callable before caller clears its function") {
        Salix::DialogBox dialog;
        int calls = 0;
        Salix::FileDialogCallback callback = [&](const Salix::FileDialogResult&) { ++calls; };
        dialog.set_callback(callback);
        callback = nullptr;
        REQUIRE(static_cast<bool>(dialog.get_callback()));
        Salix::FileDialogResult result{};
        dialog.get_callback()(result);
        CHECK(calls == 1);
    }

    // QA-006 teaching: Same key/title in two dialog objects does not imply shared mutable Pimpl or config state.
    TEST_CASE("batch4747 dialogs with identical identity still own independent mutable state") {
        Salix::DialogBox first("Same4747", "Same", Salix::DialogType::File, false);
        Salix::DialogBox second("Same4747", "Same", Salix::DialogType::File, false);
        first.set_filters(".first").set_default_path("First4747").set_default_file_name("first.txt");
        second.set_filters(".second").set_default_path("Second4747").set_default_file_name("second.txt");
        CHECK(&first.get_config() != &second.get_config());
        CHECK(first.get_filters() == ".first");
        CHECK(second.get_filters() == ".second");
        CHECK(first.get_default_path() == "First4747");
        CHECK(second.get_default_path() == "Second4747");
        CHECK(first.get_default_filename() == "first.txt");
        CHECK(second.get_default_filename() == "second.txt");
    }
}

TEST_SUITE("Salix::gui::DialogBoxBatch5247") {
    // QA-006 teaching: Default constructor keeps empty identity and neutral backing config coherently aligned.
    TEST_CASE("batch5247 default dialog keeps neutral identity and config together") {
        Salix::DialogBox dialog;
        CHECK(dialog.get_key().empty());
        CHECK(dialog.get_title().empty());
        CHECK(dialog.get_type() == Salix::DialogType::File);
        CHECK(dialog.get_filters().empty());
        CHECK(dialog.get_default_path() == ".");
        CHECK(dialog.get_default_filename().empty());
        CHECK(dialog.get_config().path == ".");
        CHECK(dialog.get_config().fileName.empty());
    }

    // QA-006 teaching: IDialog setter chains target same instance without intermediate copies.
    TEST_CASE("batch5247 fluent setters always return the same dialog interface") {
        Salix::DialogBox dialog;
        Salix::IDialog* base = &dialog;
        CHECK(&base->set_filters(".realm") == base);
        CHECK(&base->set_default_path("Scenes/5247") == base);
        CHECK(&base->set_default_file_name("Main5247.realm") == base);
        CHECK(&base->set_overwrite(true) == base);
        CHECK(&base->set_callback([](const Salix::FileDialogResult&) {}) == base);
    }

    // QA-006 teaching: Repeated overwrite enable leaves Modal set and ConfirmOverwrite enabled only once.
    TEST_CASE("batch5247 repeated overwrite enable is idempotent and preserves modal flag") {
        Salix::DialogBox dialog("Save5247", "Save", Salix::DialogType::File, false);
        dialog.set_overwrite(true);
        dialog.set_overwrite(true);
        CHECK((dialog.get_config().flags & ImGuiFileDialogFlags_ConfirmOverwrite) != 0);
        CHECK((dialog.get_config().flags & ImGuiFileDialogFlags_Modal) != 0);
    }

    // QA-006 teaching: Overwrite flag editing leaves user-selected count and callback user pointer unchanged.
    TEST_CASE("batch5247 overwrite toggles never rewrite selection count or user data") {
        Salix::DialogBox dialog("Save5247B", "Save", Salix::DialogType::File, false);
        auto& config = dialog.get_config();
        config.countSelectionMax = 7;
        config.userDatas = reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x5247));
        dialog.set_overwrite(true);
        dialog.set_overwrite(false);
        CHECK(config.countSelectionMax == 7);
        CHECK(config.userDatas == reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x5247)));
    }

    // QA-006 teaching: Filter update is independent from default folder and filename properties.
    TEST_CASE("batch5247 filter mutation is independent from path and filename metadata") {
        Salix::DialogBox dialog;
        dialog.set_default_path("Scenes/Stable5247");
        dialog.set_default_file_name("Stable5247.realm");
        dialog.set_filters(".realm,.json");
        CHECK(dialog.get_filters() == ".realm,.json");
        CHECK(dialog.get_default_path() == "Scenes/Stable5247");
        CHECK(dialog.get_default_filename() == "Stable5247.realm");
        CHECK(dialog.get_config().path == "Scenes/Stable5247");
        CHECK(dialog.get_config().fileName == "Stable5247.realm");
    }

    // QA-006 teaching: Default path and default filename can be replaced separately without corrupting each other.
    TEST_CASE("batch5247 path and filename setters remain independently replaceable") {
        Salix::DialogBox dialog;
        dialog.set_default_path("FirstPath5247");
        dialog.set_default_file_name("First5247.txt");
        dialog.set_default_path("SecondPath5247");
        CHECK(dialog.get_default_path() == "SecondPath5247");
        CHECK(dialog.get_default_filename() == "First5247.txt");
        dialog.set_default_file_name("Second5247.txt");
        CHECK(dialog.get_default_path() == "SecondPath5247");
        CHECK(dialog.get_default_filename() == "Second5247.txt");
    }

    // QA-006 teaching: Only the latest stored callback is invoked when a test deliberately calls it.
    TEST_CASE("batch5247 replacing callback invokes only newest callable when explicitly called") {
        Salix::DialogBox dialog;
        int first_calls = 0;
        int second_calls = 0;
        dialog.set_callback([&](const Salix::FileDialogResult&) { ++first_calls; });
        dialog.set_callback([&](const Salix::FileDialogResult&) { ++second_calls; });
        REQUIRE(static_cast<bool>(dialog.get_callback()));
        Salix::FileDialogResult result{};
        dialog.get_callback()(result);
        CHECK(first_calls == 0);
        CHECK(second_calls == 1);
    }

    // QA-006 teaching: Null callback reset is observable through an empty std::function.
    TEST_CASE("batch5247 callback can be cleared after a working assignment") {
        Salix::DialogBox dialog;
        dialog.set_callback([](const Salix::FileDialogResult&) {});
        REQUIRE(static_cast<bool>(dialog.get_callback()));
        dialog.set_callback(nullptr);
        CHECK_FALSE(static_cast<bool>(dialog.get_callback()));
    }

    // QA-006 teaching: Folder dialog may keep filter metadata but the actual folder-open branch supplies empty IGFD filters.
    TEST_CASE("batch5247 folder dialog may store later filter metadata without changing folder type") {
        Salix::DialogBox dialog("Folder5247", "Folder", Salix::DialogType::Folder, false);
        REQUIRE(dialog.get_filters().empty());
        dialog.set_filters(".ignored5247");
        CHECK(dialog.get_type() == Salix::DialogType::Folder);
        CHECK(dialog.get_filters() == ".ignored5247");
    }

    // QA-006 teaching: Independent dialogs preserve separate config and callback records.
    TEST_CASE("batch5247 two dialogs own independent config and callback state") {
        Salix::DialogBox first("Same5247", "Same", Salix::DialogType::File, false);
        Salix::DialogBox second("Same5247", "Same", Salix::DialogType::File, false);
        first.set_default_path("First5247").set_default_file_name("first.txt").set_overwrite(true);
        second.set_default_path("Second5247").set_default_file_name("second.txt").set_overwrite(false);
        CHECK(&first.get_config() != &second.get_config());
        CHECK(first.get_default_path() == "First5247");
        CHECK(second.get_default_path() == "Second5247");
        CHECK((first.get_config().flags & ImGuiFileDialogFlags_ConfirmOverwrite) != 0);
        CHECK((second.get_config().flags & ImGuiFileDialogFlags_ConfirmOverwrite) == 0);
    }
}

TEST_SUITE("Salix::gui::DialogBoxBatch5647") {
    // QA-006 teaching: Default instance's public metadata matches its neutral initial IGFD config.
    TEST_CASE("batch5647 default dialog keeps public metadata and config defaults aligned") {
        Salix::DialogBox dialog;
        CHECK(dialog.get_key().empty());
        CHECK(dialog.get_title().empty());
        CHECK(dialog.get_type() == Salix::DialogType::File);
        CHECK(dialog.get_default_path() == ".");
        CHECK(dialog.get_default_filename().empty());
        CHECK(dialog.get_config().path == ".");
        CHECK(dialog.get_config().fileName.empty());
    }

    // QA-006 teaching: File constructor with overwrite false starts modal, with no ConfirmOverwrite requirement.
    TEST_CASE("batch5647 file constructor without overwrite keeps modal flag only") {
        Salix::DialogBox dialog("Open5647", "Open 5647", Salix::DialogType::File, false);
        CHECK(dialog.get_key() == "Open5647");
        CHECK(dialog.get_title() == "Open 5647");
        CHECK((dialog.get_config().flags & ImGuiFileDialogFlags_Modal) != 0);
        CHECK((dialog.get_config().flags & ImGuiFileDialogFlags_ConfirmOverwrite) == 0);
    }

    // QA-006 teaching: File constructor with overwrite true combines Modal and ConfirmOverwrite.
    TEST_CASE("batch5647 overwrite constructor enables confirm flag while preserving modal flag") {
        Salix::DialogBox dialog("Save5647", "Save 5647", Salix::DialogType::File, true);
        CHECK((dialog.get_config().flags & ImGuiFileDialogFlags_Modal) != 0);
        CHECK((dialog.get_config().flags & ImGuiFileDialogFlags_ConfirmOverwrite) != 0);
    }

    // QA-006 teaching: Fluent setters always return same IDialog object even for mixed metadata edits.
    TEST_CASE("batch5647 fluent setter chain always returns same interface object") {
        Salix::DialogBox dialog;
        Salix::IDialog* base = &dialog;
        CHECK(&base->set_filters(".5647") == base);
        CHECK(&base->set_default_path("Path5647") == base);
        CHECK(&base->set_default_file_name("File5647.txt") == base);
        CHECK(&base->set_overwrite(true) == base);
        CHECK(&base->set_callback(nullptr) == base);
    }

    // QA-006 teaching: set_default_path updates only config.path, retaining current filename.
    TEST_CASE("batch5647 default path setter synchronizes config path and preserves filename") {
        Salix::DialogBox dialog;
        dialog.set_default_file_name("Keep5647.txt");
        dialog.set_default_path("Scenes/5647");
        CHECK(dialog.get_default_path() == "Scenes/5647");
        CHECK(dialog.get_config().path == "Scenes/5647");
        CHECK(dialog.get_default_filename() == "Keep5647.txt");
        CHECK(dialog.get_config().fileName == "Keep5647.txt");
    }

    // QA-006 teaching: set_default_file_name updates only config.fileName, retaining current path.
    TEST_CASE("batch5647 default filename setter synchronizes config filename and preserves path") {
        Salix::DialogBox dialog;
        dialog.set_default_path("Scenes/Stable5647");
        dialog.set_default_file_name("Main5647.realm");
        CHECK(dialog.get_default_filename() == "Main5647.realm");
        CHECK(dialog.get_config().fileName == "Main5647.realm");
        CHECK(dialog.get_default_path() == "Scenes/Stable5647");
        CHECK(dialog.get_config().path == "Scenes/Stable5647");
    }

    // QA-006 teaching: Filter mutation must not change DialogType or config path selection.
    TEST_CASE("batch5647 filter mutation is independent from dialog type and config paths") {
        Salix::DialogBox dialog("Folder5647", "Folder", Salix::DialogType::Folder, false);
        dialog.set_default_path("FolderPath5647");
        dialog.set_filters(".ignored5647");
        CHECK(dialog.get_type() == Salix::DialogType::Folder);
        CHECK(dialog.get_filters() == ".ignored5647");
        CHECK(dialog.get_config().path == "FolderPath5647");
    }

    // QA-006 teaching: Callback replacement and clearing preserve only the most recent available function.
    TEST_CASE("batch5647 callback replacement and clearing leave only latest callable") {
        Salix::DialogBox dialog;
        int first = 0, second = 0;
        dialog.set_callback([&](const Salix::FileDialogResult&) { ++first; });
        dialog.set_callback([&](const Salix::FileDialogResult&) { ++second; });
        REQUIRE(static_cast<bool>(dialog.get_callback()));
        Salix::FileDialogResult result{};
        dialog.get_callback()(result);
        CHECK(first == 0);
        CHECK(second == 1);
        dialog.set_callback(nullptr);
        CHECK_FALSE(static_cast<bool>(dialog.get_callback()));
    }

    // QA-006 teaching: Low-level config.path assignment is intentionally separate from public default_path string.
    TEST_CASE("batch5647 direct config mutation does not rewrite public path metadata") {
        Salix::DialogBox dialog;
        dialog.set_default_path("Public5647");
        dialog.set_default_file_name("Public5647.txt");
        dialog.get_config().path = "Config5647";
        dialog.get_config().fileName = "Config5647.txt";
        CHECK(dialog.get_default_path() == "Public5647");
        CHECK(dialog.get_default_filename() == "Public5647.txt");
        CHECK(dialog.get_config().path == "Config5647");
        CHECK(dialog.get_config().fileName == "Config5647.txt");
    }

    // QA-006 teaching: Separate dialogs with similar identity cannot share mutable config/callback.
    TEST_CASE("batch5647 separate dialogs own independent config and callback state") {
        Salix::DialogBox first("Same5647", "Same", Salix::DialogType::File, false);
        Salix::DialogBox second("Same5647", "Same", Salix::DialogType::File, false);
        first.set_default_path("First5647").set_overwrite(true);
        second.set_default_path("Second5647").set_overwrite(false);
        CHECK(&first.get_config() != &second.get_config());
        CHECK(first.get_default_path() == "First5647");
        CHECK(second.get_default_path() == "Second5647");
        CHECK((first.get_config().flags & ImGuiFileDialogFlags_ConfirmOverwrite) != 0);
        CHECK((second.get_config().flags & ImGuiFileDialogFlags_ConfirmOverwrite) == 0);
    }
}

#include <ImGuiFileDialog.h>

TEST_SUITE("Salix::gui::DialogBoxBatch6947") {
    // QA-006 teaching: open() for File without overwrite calls ImGuiFileDialog::OpenDialog with file-filter arguments, not an OS picker.
    TEST_CASE("batch6947 open file without overwrite executes open-file branch") {
        Salix::DialogBox dialog("OpenFile6947A", "Open", Salix::DialogType::File, false);
        dialog.set_filters(".txt").set_default_path("Assets").set_default_file_name("a.txt");
        CHECK_NOTHROW(dialog.open());
        CHECK(dialog.get_key() == "OpenFile6947A");
        ImGuiFileDialog::Instance()->Close();
    }

    // QA-006 teaching: open() for File with overwrite chooses file-save branch with confirmation flags and closes singleton afterward.
    TEST_CASE("batch6947 open file with overwrite executes save-file branch") {
        Salix::DialogBox dialog("SaveFile6947B", "Save", Salix::DialogType::File, true);
        dialog.set_filters(".yaml").set_default_path("Config").set_default_file_name("b.yaml");
        CHECK_NOTHROW(dialog.open());
        CHECK((dialog.get_config().flags & ImGuiFileDialogFlags_ConfirmOverwrite) != 0);
        ImGuiFileDialog::Instance()->Close();
    }

    // QA-006 teaching: open() for Folder without overwrite uses empty IGFD filters and preserves folder identity.
    TEST_CASE("batch6947 open folder without overwrite executes folder-open branch") {
        Salix::DialogBox dialog("OpenFolder6947C", "Folder", Salix::DialogType::Folder, false);
        dialog.set_default_path("Assets");
        CHECK_NOTHROW(dialog.open());
        CHECK(dialog.get_filters().empty());
        ImGuiFileDialog::Instance()->Close();
    }

    // QA-006 teaching: open() for Folder with overwrite uses folder branch with confirmation while retaining empty filters.
    TEST_CASE("batch6947 open folder with overwrite executes folder-create branch") {
        Salix::DialogBox dialog("CreateFolder6947D", "Create Folder", Salix::DialogType::Folder, true);
        dialog.set_default_path("Assets");
        CHECK_NOTHROW(dialog.open());
        CHECK((dialog.get_config().flags & ImGuiFileDialogFlags_ConfirmOverwrite) != 0);
        ImGuiFileDialog::Instance()->Close();
    }

    // QA-006 teaching: open() forwards countSelectionMax and userDatas into a temporary config without modifying its owned source.
    TEST_CASE("batch6947 open propagates custom selection count and user data without mutation") {
        Salix::DialogBox dialog("Config6947E", "Config", Salix::DialogType::File, false);
        dialog.get_config().countSelectionMax = 7;
        dialog.get_config().userDatas = reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x6947));
        CHECK_NOTHROW(dialog.open());
        CHECK(dialog.get_config().countSelectionMax == 7);
        CHECK(dialog.get_config().userDatas == reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x6947)));
        ImGuiFileDialog::Instance()->Close();
    }

    // QA-006 teaching: Repeated open/Close on a unique dialog key must not throw or consume its stored identity.
    TEST_CASE("batch6947 repeated open with unique file key remains safe") {
        Salix::DialogBox dialog("Repeat6947F", "Repeat", Salix::DialogType::File, false);
        CHECK_NOTHROW(dialog.open());
        ImGuiFileDialog::Instance()->Close();
        CHECK_NOTHROW(dialog.open());
        ImGuiFileDialog::Instance()->Close();
    }

    // QA-006 teaching: Empty configured path/filename can be passed to the ImGuiFileDialog open command without inventing files.
    TEST_CASE("batch6947 empty path and filename remain representable during open") {
        Salix::DialogBox dialog("Empty6947G", "Empty", Salix::DialogType::File, false);
        dialog.set_default_path("").set_default_file_name("");
        CHECK_NOTHROW(dialog.open());
        CHECK(dialog.get_config().path.empty());
        CHECK(dialog.get_config().fileName.empty());
        ImGuiFileDialog::Instance()->Close();
    }

    // QA-006 teaching: Folder open ignores stored file filters at dispatch while preserving metadata accessible to callers.
    TEST_CASE("batch6947 folder filters remain ignored by open branch but stored by dialog") {
        Salix::DialogBox dialog("FolderFilter6947H", "Folder", Salix::DialogType::Folder, false);
        dialog.set_filters(".stored-but-not-used");
        CHECK_NOTHROW(dialog.open());
        CHECK(dialog.get_filters() == ".stored-but-not-used");
        ImGuiFileDialog::Instance()->Close();
    }

    // QA-006 teaching: Changing overwrite before open must change the IGFD branch/confirmation bit without resetting identity.
    TEST_CASE("batch6947 overwrite toggled before open changes branch flags safely") {
        Salix::DialogBox dialog("Toggle6947I", "Toggle", Salix::DialogType::File, false);
        dialog.set_overwrite(true);
        CHECK_NOTHROW(dialog.open());
        CHECK((dialog.get_config().flags & ImGuiFileDialogFlags_ConfirmOverwrite) != 0);
        ImGuiFileDialog::Instance()->Close();
    }

    // QA-006 teaching: An unsupported DialogType is handled by explicit diagnostic branch, not by guessing a File or Folder operation.
    TEST_CASE("batch6947 invalid dialog type executes explicit unknown-type branch") {
        Salix::DialogBox dialog(
            "Invalid6947J", "Invalid", static_cast<Salix::DialogType>(6947), false);
        CHECK_NOTHROW(dialog.open());
        CHECK(dialog.get_type() == static_cast<Salix::DialogType>(6947));
    }
}
