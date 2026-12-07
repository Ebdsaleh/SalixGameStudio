#pragma once
#include <Editor/EditorAPI.h>
#include <Editor/management/EditorRealmManager.h>
#include <filesystem>
#include <memory>
#include <string>
#include <cstdint>

namespace Salix {
    // Detached authoring record. No live Realm, renderer or event context.
    // Stable address and ID until workspace destruction. Entity IDs remain
    // local to this document, not global across the workspace.
    class EDITOR_API EditorRealmDocument {
    public:
        ~EditorRealmDocument();
        std::uint64_t id() const;
        const std::filesystem::path& source_path() const;
        const std::string& source_bytes() const;
        const std::string& name() const;
        void set_name(const std::string& name);
        const EditorRealmManager& manager() const;
        // Detached metadata/property edits only. Do not mutate entity identity
        // or hierarchy via this pointer; manager structural operations require
        // a bound EditorContext and are not exposed at this gate.
        EntityArchetype* edit_entity(SimpleGuid id);
        bool is_dirty() const;
    private:
        friend class EditorRealmWorkspace;
        EditorRealmDocument();
        struct Pimpl;
        std::unique_ptr<Pimpl> pimpl;
    };

    // Project-root scoped collection with one selected document, no panel or
    // preview binding yet. Never reload an already open source on activation.
    class EDITOR_API EditorRealmWorkspace {
    public:
        explicit EditorRealmWorkspace(const std::filesystem::path& absolute_project_root);
        ~EditorRealmWorkspace();
        bool open(const std::filesystem::path& absolute_source, std::string& error);
        bool activate(std::uint64_t document_id);
        EditorRealmDocument* active_document();
        const EditorRealmDocument* active_document() const;
        std::size_t size() const;
    private:
        struct Pimpl;
        std::unique_ptr<Pimpl> pimpl;
    };
}
