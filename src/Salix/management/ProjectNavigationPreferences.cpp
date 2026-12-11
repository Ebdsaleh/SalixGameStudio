#include <Salix/management/ProjectNavigationPreferences.h>
#include <yaml-cpp/yaml.h>
#include <atomic>
#include <chrono>
#include <fstream>
#include <initializer_list>
#include <iostream>
#include <stdexcept>
#include <system_error>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>
#include <shellapi.h>
#include <objbase.h>

namespace Salix::project_navigation {
    namespace {
        namespace fs=std::filesystem;
        constexpr std::size_t max_bytes=32*1024;

        void require(bool condition,const char* message) {
            if (!condition) throw std::runtime_error(message);
        }

        bool absolute_path(const fs::path& path) {
            return path.is_absolute() &&
                path.native().find(fs::path::value_type(0))==fs::path::string_type::npos;
        }

        void ensure_app_child(const fs::path& child,const wchar_t* name) {
            const auto app=child.parent_path();
            const auto documents=app.parent_path();
            require(absolute_path(child) && child.filename()==name &&
                app.filename()==L"Salix Game Studio" && fs::is_directory(documents),
                "Documents root unavailable; no alternate storage created");
            fs::create_directory(app);
            fs::create_directory(child);
            require(fs::is_directory(child),"Storage directory unavailable");
        }

        // Missing is distinct from access denied, sharing violation, an offline
        // file, an invalid object, or any other read failure. Direct reparse
        // files are conservatively refused; redirected directory ancestry is
        // permitted. This is not hostile filesystem race protection.
        std::optional<std::string> snapshot(const fs::path& file) {
            const auto attrs=GetFileAttributesW(file.c_str());
            if (attrs==INVALID_FILE_ATTRIBUTES) {
                const auto error=GetLastError();
                if (error==ERROR_FILE_NOT_FOUND || error==ERROR_PATH_NOT_FOUND) return std::nullopt;
                throw std::system_error(static_cast<int>(error),std::system_category(),"Preferences attributes");
            }
            require(!(attrs&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_OFFLINE)) &&
                fs::is_regular_file(file) && fs::hard_link_count(file)==1,
                "Preferences must be an available ordinary single-link file");
            std::ifstream in(file,std::ios::binary);
            require(in.is_open(),"Could not open navigation preferences");
            std::string bytes(max_bytes+1,'\0');
            in.read(bytes.data(),static_cast<std::streamsize>(bytes.size()));
            require(!in.bad() && (in.eof() || !in.fail()),"Could not read navigation preferences");
            bytes.resize(static_cast<std::size_t>(in.gcount()));
            require(bytes.size()<=max_bytes && bytes.find('\0')==std::string::npos,
                "Navigation preferences exceed the size limit or contain binary data");
            return bytes;
        }

        bool plain_tag(const YAML::Node& node) {
            const auto tag=node.Tag();
            return tag.empty() || tag=="?" || tag=="!";
        }

        void exact_fields(const YAML::Node& node,std::initializer_list<const char*> keys) {
            require(node.IsMap() && plain_tag(node) && node.size()==keys.size(),
                "Unexpected navigation preference fields");
            for (const auto* key:keys) {
                std::size_t count=0;
                for (const auto& item:node)
                    if (item.first.IsScalar() && plain_tag(item.first) && item.first.Scalar()==key) ++count;
                require(count==1,"Missing, duplicate or unknown navigation preference field");
            }
        }

        struct Values {
            bool enabled=true;
            fs::path directory;
        };

        Values parse(const std::string& bytes) {
            const auto documents=YAML::LoadAll(bytes);
            require(documents.size()==1,"Expected one navigation preferences document");
            const auto root=documents.front();
            exact_fields(root,{"format_version","project_navigation"});
            const auto version=root["format_version"];
            require(version.IsScalar() && plain_tag(version) && version.Scalar()=="1",
                "Unsupported navigation preference version");
            const auto nav=root["project_navigation"];
            exact_fields(nav,{"remember_last_directory","last_project_directory"});
            const auto remember=nav["remember_last_directory"];
            const auto directory=nav["last_project_directory"];
            require(remember.IsScalar() && plain_tag(remember) &&
                (remember.Scalar()=="true" || remember.Scalar()=="false") &&
                directory.IsScalar() && plain_tag(directory),"Invalid navigation preference values");
            Values values;
            values.enabled=remember.Scalar()=="true";
            const auto text=directory.Scalar();
            require(text.find('\0')==std::string::npos,"Invalid remembered project directory");
            if (!text.empty()) {
                const auto length=static_cast<int>(text.size()); // bounded by max_bytes
                const int wide_length=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,
                    text.data(),length,nullptr,0);
                require(wide_length>0,"Remembered project directory is not valid UTF-8");
                std::wstring wide(static_cast<std::size_t>(wide_length),L'\0');
                require(MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,text.data(),length,
                    wide.data(),wide_length)==wide_length,"Could not decode remembered project directory");
                values.directory=fs::path(wide);
                require(absolute_path(values.directory),"Remembered project directory must be absolute");
                values.directory.make_preferred();
            }
            return values;
        }

        std::string emit(const fs::path& directory,bool enabled=true) {
            YAML::Emitter out;
            out << YAML::BeginMap
                << YAML::Key << "format_version" << YAML::Value << 1
                << YAML::Key << "project_navigation" << YAML::Value << YAML::BeginMap
                << YAML::Key << "remember_last_directory" << YAML::Value << enabled
                << YAML::Key << "last_project_directory" << YAML::Value << YAML::DoubleQuoted << directory.u8string()
                << YAML::EndMap << YAML::EndMap;
            require(out.good(),"Could not encode navigation preferences");
            auto bytes=std::string(out.c_str())+'\n';
            require(bytes.size()<=max_bytes,"Navigation preferences exceed size limit");
            const auto checked=parse(bytes);
            require(checked.enabled==enabled && checked.directory==directory,"Navigation preference roundtrip mismatch");
            return bytes;
        }

        struct Stage {
            fs::path root;
            ~Stage() {
                if (root.empty()) return;
                std::error_code file_error,dir_error;
                fs::remove(root/L"navigation.yaml",file_error);
                fs::remove(root,dir_error);
                if (file_error || dir_error)
                    std::cerr << "[Project Navigation] Stage cleanup incomplete.\n";
            }
        };

        void publish(const fs::path& file,const std::optional<std::string>& baseline,const std::string& bytes) {
            ensure_app_child(file.parent_path(),L"Preferences");
            require(snapshot(file)==baseline,"Navigation preferences changed externally; restart before retrying");
            Stage stage;
            static std::atomic<unsigned long long> serial{0};
            for (int i=0;i<32;++i) {
                auto next=file.parent_path()/("salix-navigation-stage-"+std::to_string(
                    std::chrono::steady_clock::now().time_since_epoch().count())+"-"+std::to_string(++serial));
                if (fs::create_directory(next)) {stage.root=std::move(next);break;}
            }
            require(!stage.root.empty(),"Could not reserve navigation preference stage");
            const auto staged=stage.root/L"navigation.yaml";
            std::ofstream out(staged,std::ios::binary);
            out.write(bytes.data(),static_cast<std::streamsize>(bytes.size()));
            out.close();
            require(out.good() && snapshot(staged)==std::optional<std::string>(bytes),
                "Could not verify staged navigation preferences");
            require(snapshot(file)==baseline,"Navigation preferences changed externally; restart before retrying");
            const DWORD flags=MOVEFILE_WRITE_THROUGH|(baseline?MOVEFILE_REPLACE_EXISTING:0);
            if (!MoveFileExW(staged.c_str(),file.c_str(),flags))
                throw std::system_error(static_cast<int>(GetLastError()),std::system_category(),
                    "Navigation preferences publication failed");
            require(snapshot(file)==std::optional<std::string>(bytes),
                "Navigation preferences published but readback could not be verified");
        }
    }

    fs::path Preferences::load(const fs::path& directory) {
        if (directory.empty()) return {};
        try {
            require(absolute_path(directory) && directory.filename()==L"Preferences" &&
                directory.parent_path().filename()==L"Salix Game Studio",
                "Invalid injected Preferences location");
            file=directory/L"ProjectNavigation.yaml";
            baseline=snapshot(file);
            if (!baseline) return {};
            const auto values=parse(*baseline);
            enabled=values.enabled;
            persisted_directory=values.directory;
            return enabled?persisted_directory:fs::path{};
        } catch (const std::exception& e) {
            blocked=true;
            error=e.what();
            std::cerr << "[Project Navigation] Persistence unavailable; existing file retained: " << e.what() << '\n';
            return {};
        }
    }

    void Preferences::remember(const fs::path& directory) {
        if (file.empty() || blocked || !enabled) return;
        try {
            require(snapshot(file)==baseline,"Navigation preferences changed externally; restart before retrying");
            if (baseline && persisted_directory==directory) return;
            auto bytes=emit(directory);
            publish(file,baseline,bytes);
            baseline=std::move(bytes);
            persisted_directory=directory;
        } catch (const std::exception& e) {
            // Do not keep retrying a conflict, corrupt file or unavailable
            // destination. Session navigation remains usable; restart to reload.
            blocked=true;
            error=e.what();
            std::cerr << "[Project Navigation] Persistence stopped for this session: " << e.what() << '\n';
        }
    }

    bool Preferences::set_enabled(bool value,const fs::path& session_directory) {
        if (!is_available()) return false;
        try {
            require(snapshot(file)==baseline,"Navigation preferences changed externally; restart before retrying");
            if (value==enabled) return true;
            // Turning off persistence removes the saved directory, not the
            // current session hint. Turning on saves only a currently valid hint.
            const auto directory=value && picker_directory(session_directory)!="."
                ?session_directory:fs::path{};
            auto bytes=emit(directory,value);
            publish(file,baseline,bytes);
            baseline=std::move(bytes);
            persisted_directory=directory;
            enabled=value;
            return true;
        } catch (const std::exception& e) {
            blocked=true;
            error=e.what();
            std::cerr << "[Project Navigation] Preference change not verified: " << error << '\n';
            return false;
        }
    }

    namespace {
        bool parse_workspace_policy(const std::string& bytes) {
            const auto documents=YAML::LoadAll(bytes);
            require(documents.size()==1,"Expected one workspace preferences document");
            const auto root=documents.front();
            exact_fields(root,{"format_version","remember_workspace"});
            const auto version=root["format_version"],remember=root["remember_workspace"];
            require(version.IsScalar() && plain_tag(version) && version.Scalar()=="1",
                "Unsupported workspace preference version");
            require(remember.IsScalar() && plain_tag(remember) &&
                (remember.Scalar()=="true" || remember.Scalar()=="false"),
                "Invalid workspace preference value");
            return remember.Scalar()=="true";
        }
    }

    void WorkspacePreferences::load(const fs::path& directory) {
        if (directory.empty()) return;
        try {
            require(absolute_path(directory) && directory.filename()==L"Preferences" &&
                directory.parent_path().filename()==L"Salix Game Studio",
                "Invalid injected Preferences location");
            file=directory/L"WorkspacePreferences.yaml";
            baseline=snapshot(file);
            if (baseline) enabled=parse_workspace_policy(*baseline);
        } catch(const std::exception& e) {
            // An unreadable policy is not consent to replace a saved session.
            enabled=false;
            blocked=true;error=e.what();
            std::cerr<<"[Editor Workspace] Automatic session persistence unavailable: "<<error<<'\n';
        }
    }

    bool WorkspacePreferences::set_enabled(bool value) {
        if (!is_available()) return false;
        try {
            require(snapshot(file)==baseline,"Workspace preferences changed externally; restart before retrying");
            if (value==enabled) return true;
            auto bytes=std::string("format_version: 1\nremember_workspace: ")+(value?"true\n":"false\n");
            require(parse_workspace_policy(bytes)==value,"Workspace preference roundtrip mismatch");
            publish(file,baseline,bytes);
            baseline=std::move(bytes);enabled=value;return true;
        } catch(const std::exception& e) {
            blocked=true;error=e.what();
            std::cerr<<"[Editor Workspace] Preference change not verified: "<<error<<'\n';
            return false;
        }
    }

    bool prepare_preferences_directory(const fs::path& directory,std::string& error) {
        error.clear();
        try {
            ensure_app_child(directory,L"Preferences");
            return true;
        } catch (const std::exception& e) {
            error=e.what();
            return false;
        }
    }

    bool open_preferences_directory(const fs::path& directory,std::string& error) {
        if (!prepare_preferences_directory(directory,error)) return false;
        const HRESULT hr=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
        struct Apartment {
            HRESULT hr;
            ~Apartment(){if (SUCCEEDED(hr)) CoUninitialize();}
        } apartment{hr};
        if (FAILED(hr) && hr!=RPC_E_CHANGED_MODE) {
            error="Windows COM initialization failed while opening Preferences";
            return false;
        }
        // Fixed verb, resolved directory as a separate parameter; no command
        // string, user-supplied executable, or working-directory change.
        const auto result=ShellExecuteW(nullptr,L"open",directory.c_str(),nullptr,nullptr,SW_SHOWNORMAL);
        const auto code=reinterpret_cast<INT_PTR>(result);
        if (code<=32) {
            error="Windows could not open Preferences folder (shell code "+std::to_string(code)+")";
            return false;
        }
        return true; // shell accepted request, not proof of an Explorer window
    }

    std::string picker_directory(const fs::path& directory) {
        try {
            std::error_code ec;
            if (!absolute_path(directory) || !fs::is_directory(directory,ec) || ec) return ".";
            const auto narrow=directory.string();
            if (fs::path(narrow)!=directory) return ".";
            return narrow;
        } catch (const std::exception&) {return ".";}
    }

    std::string prepare_projects_directory(const fs::path& directory) {
        if (directory.empty()) return ".";
        try {
            ensure_app_child(directory,L"Projects");
            const auto result=picker_directory(directory);
            require(result!=".","Default Projects path unavailable to current file picker");
            return result;
        } catch (const std::exception& e) {
            std::cerr << "[Project Navigation] Default Projects unavailable; using existing browser fallback: "
                << e.what() << '\n';
            return ".";
        }
    }
}
