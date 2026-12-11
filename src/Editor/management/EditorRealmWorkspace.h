#pragma once
#include <Editor/EditorAPI.h>
#include <Editor/management/EditorRealmManager.h>
#include <filesystem>
#include <memory>
#include <string>
#include <cstdint>
#include <functional>
#include <map>
#include <vector>

namespace Salix {
    // Authoring record. Inactive managers are owned here; the active manager
    // can be lent to the existing EditorContext as its sole owner.
    // Stable address and ID until document close or workspace destruction. Entity IDs remain
    // local to this document, not global across the workspace.
    class EDITOR_API EditorRealmDocument {
    public:
        ~EditorRealmDocument();
        std::uint64_t id() const;
        const std::filesystem::path& source_path() const;
        const std::string& source_bytes() const;
        // Persistent native identity, empty for plain/legacy/unsaved documents.
        const std::string& document_guid() const;
        const std::string& name() const;
        void set_name(const std::string& name);
        const EditorRealmManager& manager() const;
        // Detached metadata/property edits only. Do not mutate entity identity
        // or hierarchy via this pointer; manager structural operations require
        // a bound EditorContext and are not exposed at this gate.
        EntityArchetype* edit_entity(SimpleGuid id);
        bool is_dirty() const;
        bool source_matches_disk() const;
        // Unsaved documents have no source path or captured bytes.
        bool has_saved_source() const;
        // Even a clean model may be the only retained copy after disk changes.
        bool requires_close_confirmation() const;
        // Exact in-memory authored state for revalidating discard consent.
        std::string authored_edit_stamp() const;
    private:
        friend class EditorRealmWorkspace;
        EditorRealmDocument();
        struct Pimpl;
        std::unique_ptr<Pimpl> pimpl;
    };

    enum class RealmSaveOutcome { Unchanged, Saved, Failed };
    struct RealmSaveReport {
        std::uint64_t id = 0;
        RealmSaveOutcome outcome = RealmSaveOutcome::Failed;
        std::string error;
        std::string warning;
    };
    using RealmSaveDestinations = std::map<std::uint64_t, std::filesystem::path>;

    // Project-root scoped collection. Never reload an already open source.
    // Bound mode is coordinated only at the EditorState frame boundary.
    class EDITOR_API EditorRealmWorkspace {
    public:
        explicit EditorRealmWorkspace(const std::filesystem::path& absolute_project_root);
        ~EditorRealmWorkspace();
        bool open(const std::filesystem::path& absolute_source, std::string& error);
        bool activate(std::uint64_t document_id);
        bool create_new(const std::string& name, std::string& error);
        // Adopt the existing startup manager only if it matches the strict
        // source baseline. Context must outlive the bound workspace.
        bool bind_active(EditorContext& context, std::string& error);
        // Prepare is invoked before ownership publication, only on a real
        // switch. It may throw to reject; caller must stage all fallible work.
        using PrepareActivation = std::function<void(const EditorRealmDocument&)>;
        bool open_bound(const std::filesystem::path& source, EditorContext& context,
                        const PrepareActivation& prepare, std::string& error);
        bool create_new_bound(const std::string& name, EditorContext& context,
                              const PrepareActivation& prepare, std::string& error);
        // Activate retained in-memory data even if its saved source vanished.
        bool activate_bound(std::uint64_t id, EditorContext& context,
                            const PrepareActivation& prepare, std::string& error);
        // Empty destination saves the current source; otherwise create-only
        // Save As and retarget this document, not the project descriptor.
        // Bound callers must use the quiescent EditorState frame boundary.
        bool save_active(const std::filesystem::path& destination,
                         std::string& error, std::string& warning);
        // One report per open document, in opening order. No preview switching.
        // Explicit destinations are create-only Save As, including first saves.
        // Missing destinations for unsaved documents fail that document only.
        std::vector<RealmSaveReport> save_all(const RealmSaveDestinations& destinations = {});
        std::vector<const EditorRealmDocument*> documents() const;
        // Editor-only session preference. Call after save/discard authorization.
        // Stores saved source references, never unsaved authored data.
        bool write_session(const std::filesystem::path& file,std::string& detail) const;
        // Startup only: already verified startup binding, empty preview, no
        // submitted edits. Stage a separate workspace before replacing it.
        // Missing file is a normal fallback; detail reports invalid entries.
        bool restore_session(const std::filesystem::path& file,EditorContext& context,
                             const PrepareActivation& prepare,std::string& detail);
        // The caller must obtain explicit discard authorization for this ID.
        // Bound close must be coordinated at the same quiescent frame boundary
        // as activation. Keep one active document while bound.
        bool close(std::uint64_t id, bool discard, std::string& error);
        bool close_bound(std::uint64_t id, bool discard, EditorContext& context,
                         const PrepareActivation& prepare, std::string& error);
        EditorRealmDocument* active_document();
        const EditorRealmDocument* active_document() const;
        std::size_t size() const;
    private:
        bool save_document(EditorRealmDocument&, const std::filesystem::path&, std::string&, std::string&);
        bool close_impl(std::uint64_t, bool, EditorContext*, const PrepareActivation&, std::string&);
        bool create_new_impl(const std::string&, EditorContext*, const PrepareActivation&, std::string&);
        bool open_impl(const std::filesystem::path&, EditorContext*, const PrepareActivation&, std::string&);
        void select(EditorRealmDocument&, EditorContext*, const PrepareActivation&);
        struct Pimpl;
        std::unique_ptr<Pimpl> pimpl;
    };
}
