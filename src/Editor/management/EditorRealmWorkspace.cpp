#include <Editor/management/EditorRealmWorkspace.h>
#include <Editor/management/RealmLoader.h>
#include <Salix/management/RealmFormat.h>
#include <Editor/management/AuthoredRealmBuilder.h>
#include <Editor/management/RealmSnapshot.h>
#include <Editor/EditorContext.h>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <vector>
#include <unordered_set>
#include <utility>
#include <limits>
#include <algorithm>
#include <iomanip>
#include <atomic>
#include <chrono>
#include <locale>
#include <system_error>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>

namespace Salix {
    namespace fs = std::filesystem;
    namespace {
        // Paths are canonical before this check. Compare actual ancestor
        // identity to handle Windows case aliases without lowercasing paths.
        bool below(const fs::path& child, const fs::path& parent) {
            auto current = child.parent_path();
            while (!current.empty()) {
                if (fs::equivalent(current, parent)) return true;
                auto next = current.parent_path();
                if (next == current) break;
                current = std::move(next);
            }
            return false;
        }

        std::string read_bytes(const fs::path& file) {
            if (is_native_realm_file(file)) {
                std::string error;
                auto bytes=read_native_realm_bytes(file,error);
                if (!bytes) throw std::runtime_error(error);
                return std::move(*bytes);
            }
            std::ifstream input(file, std::ios::binary);
            if (!input) throw std::runtime_error("cannot read authored Realm");
            std::string bytes;
            char chunk[8192];
            while (input.read(chunk, sizeof chunk))
                bytes.append(chunk, sizeof chunk);
            bytes.append(chunk, static_cast<std::size_t>(input.gcount()));
            if (input.bad() || !input.eof())
                throw std::runtime_error("authored Realm read failed");
            return bytes;
        }

        // Length-prefix every field: no delimiter collisions, no hash
        // collision assumption. Map iteration order is conservatively retained.
        void field(std::string& out, const std::string& value) {
            out += std::to_string(value.size());
            out += ':';
            out += value;
        }
        template<class T>
        void number(std::string& out, T value) {
            field(out, std::to_string(value));
        }
        void property(std::string& out, const YAML::Node& node,
                      unsigned depth, std::size_t& budget) {
            if (depth > 64 || budget == 0)
                throw std::runtime_error("authored property tree too deep or large");
            --budget;
            number(out, static_cast<int>(node.Type()));
            if (node.IsDefined()) field(out, node.Tag());
            if (node.IsScalar()) {
                field(out, node.Scalar());
            } else if (node.IsSequence()) {
                number(out, node.size());
                for (const auto& item : node) property(out, item, depth+1, budget);
            } else if (node.IsMap()) {
                number(out, node.size());
                std::unordered_set<std::string> keys;
                for (const auto& entry : node) {
                    if (!entry.first.IsScalar() || entry.first.Scalar().empty() ||
                        !keys.insert(entry.first.Scalar()).second)
                        throw std::runtime_error("ambiguous authored property key");
                    field(out, entry.first.Scalar());
                    field(out, entry.first.Tag());
                    property(out, entry.second, depth+1, budget);
                }
            }
        }

        std::string authored_baseline(const std::string& name,
                                      const std::vector<EntityArchetype>& entities) {
            std::string out;
            field(out, name);
            number(out, entities.size());
            std::size_t budget = 1000000;
            for (const auto& entity : entities) {
                number(out, entity.id.get_value());
                field(out, entity.name);
                number(out, entity.parent_id.get_value());
                number(out, entity.is_visible);
                number(out, entity.display_order);
                number(out, entity.child_ids.size());
                for (const auto& child : entity.child_ids) number(out, child.get_value());
                number(out, entity.elements.size());
                for (const auto& element : entity.elements) {
                    number(out, element.id.get_value());
                    number(out, element.owner_id.get_value());
                    field(out, element.type_name);
                    field(out, element.name);
                    number(out, element.is_visible);
                    number(out, element.allows_duplication);
                    number(out, element.display_order);
                    property(out, element.data, 0, budget);
                }
            }
            return out;
        }
    }

    namespace {
        constexpr std::size_t session_max_bytes=1024*1024,session_max_documents=128;
        struct SavedSession {
            std::vector<fs::path> sources;
            std::size_t active=0;
        };
        void session_require(bool ok,const char* message) {
            if (!ok) throw std::runtime_error(message);
        }
        void validate_relative_source(const fs::path& path) {
            session_require(!path.empty() && !path.has_root_path() && !path.filename().empty(),
                            "workspace source must be relative");
            const auto bytes=path.generic_string();
            session_require(bytes.size()<=4096 && bytes.find(':')==std::string::npos,
                            "invalid workspace source path");
            for (unsigned char ch:bytes)
                session_require(ch>=32 && ch!=127,"invalid workspace source character");
            for (const auto& part:path)
                session_require(part!="." && part!="..","workspace source contains dot segments");
        }
        bool session_file_present(const fs::path& file,const fs::path& root) {
            session_require(file.is_absolute() && fs::equivalent(file.parent_path(),root) &&
                file.extension()==".editor-workspace","workspace preference must be in project root");
            std::error_code ec;
            const auto status=fs::symlink_status(file,ec);
            if (status.type()==fs::file_type::not_found &&
                (!ec || ec==std::errc::no_such_file_or_directory)) return false;
            session_require(!ec && status.type()==fs::file_type::regular,
                            "workspace preference is not an ordinary file");
            const auto attributes=GetFileAttributesW(file.c_str());
            session_require(attributes!=INVALID_FILE_ATTRIBUTES &&
                !(attributes&FILE_ATTRIBUTE_REPARSE_POINT) && fs::hard_link_count(file)==1,
                "workspace preference alias rejected");
            return true;
        }
        SavedSession parse_session(const std::string& bytes) {
            session_require(bytes.size()<=session_max_bytes,"workspace preference too large");
            std::istringstream in(bytes);in.imbue(std::locale::classic());
            std::string version;
            std::size_t count=0;
            SavedSession result;
            session_require(bool(in>>version>>count>>result.active) &&
                version=="SALIX_EDITOR_WORKSPACE_V1" && count<=session_max_documents &&
                (count==0 ? result.active==0 : result.active<count),
                "invalid workspace header");
            result.sources.reserve(count);
            for (std::size_t i=0;i<count;++i) {
                std::string value;in>>std::ws;
                session_require(in.peek()=='"' && bool(in>>std::quoted(value)),
                                "invalid workspace source entry");
                fs::path path(value);
                validate_relative_source(path);
                result.sources.push_back(std::move(path));
            }
            in>>std::ws;
            session_require(in.eof(),"unexpected workspace preference data");
            return result;
        }
        std::string read_session_bytes(const fs::path& file) {
            std::ifstream input(file,std::ios::binary);
            session_require(bool(input),"cannot read workspace preference");
            std::string bytes(session_max_bytes+1,'\0');
            input.read(bytes.data(),static_cast<std::streamsize>(bytes.size()));
            session_require(!input.bad() && static_cast<std::size_t>(input.gcount())<=session_max_bytes,
                            "workspace preference read failed or too large");
            bytes.resize(static_cast<std::size_t>(input.gcount()));
            return bytes;
        }
        // Same reviewed preview type/ID gate as live document activation.
        std::uint64_t session_highest_id(const EditorRealmManager& manager) {
            std::uint64_t high=0;
            for (const auto& entity:manager.get_realm()) {
                high=(std::max)(high,entity.id.get_value());
                for (const auto& element:entity.elements) {
                    session_require(element.type_name=="Transform" || element.type_name=="BoxCollider" ||
                        element.type_name=="Camera" || element.type_name=="Sprite2D",
                        "workspace restore requires built-in preview Elements");
                    high=(std::max)(high,element.id.get_value());
                }
            }
            session_require(high<=(std::numeric_limits<std::uint64_t>::max)()-1000000,
                            "workspace source ID exceeds preview allocation range");
            return high;
        }
    }

    struct EditorRealmDocument::Pimpl {
        std::uint64_t id = 0;
        fs::path source;
        std::string bytes, name, baseline, guid;
        std::unique_ptr<EditorRealmManager> manager;
        EditorRealmManager* bound_manager = nullptr;
        EditorRealmManager* current_manager() const noexcept {
            return bound_manager ? bound_manager : manager.get();
        }
    };
    EditorRealmDocument::EditorRealmDocument() : pimpl(std::make_unique<Pimpl>()) {}
    EditorRealmDocument::~EditorRealmDocument() = default;
    std::uint64_t EditorRealmDocument::id() const { return pimpl->id; }
    const fs::path& EditorRealmDocument::source_path() const { return pimpl->source; }
    const std::string& EditorRealmDocument::source_bytes() const { return pimpl->bytes; }
    const std::string& EditorRealmDocument::document_guid() const { return pimpl->guid; }
    const std::string& EditorRealmDocument::name() const { return pimpl->name; }
    void EditorRealmDocument::set_name(const std::string& name) { pimpl->name = name; }
    const EditorRealmManager& EditorRealmDocument::manager() const { return *pimpl->current_manager(); }
    EntityArchetype* EditorRealmDocument::edit_entity(SimpleGuid id) {
        return pimpl->current_manager()->get_archetype(id);
    }
    bool EditorRealmDocument::has_saved_source() const { return !pimpl->source.empty(); }
    bool EditorRealmDocument::is_dirty() const {
        if (!has_saved_source()) return true;
        try {
            return authored_baseline(pimpl->name, manager().get_realm()) != pimpl->baseline;
        } catch (const std::exception&) {
            // Invalid/unrepresentable edits are never silently clean.
            return true;
        }
    }

    bool EditorRealmDocument::source_matches_disk() const {
        if (!has_saved_source()) return false;
        try { return fs::is_regular_file(pimpl->source) && read_bytes(pimpl->source) == pimpl->bytes; }
        catch (const std::exception&) { return false; }
    }

    std::string EditorRealmDocument::authored_edit_stamp() const {
        return authored_baseline(pimpl->name,manager().get_realm());
    }

    bool EditorRealmDocument::requires_close_confirmation() const {
        return is_dirty() || !source_matches_disk();
    }

    struct EditorRealmWorkspace::Pimpl {
        fs::path root;
        std::vector<std::unique_ptr<EditorRealmDocument>> documents;
        EditorRealmDocument* active = nullptr;
        EditorContext* bound_context = nullptr;
        std::uint64_t next_id = 1;
    };
    EditorRealmWorkspace::EditorRealmWorkspace(const fs::path& absolute_project_root)
        : pimpl(std::make_unique<Pimpl>()) {
        if (!absolute_project_root.is_absolute())
            throw std::invalid_argument("absolute project root required");
        pimpl->root = fs::canonical(absolute_project_root);
        if (!fs::is_directory(pimpl->root))
            throw std::invalid_argument("project root must be a directory");
    }
    EditorRealmWorkspace::~EditorRealmWorkspace() = default;
    std::size_t EditorRealmWorkspace::size() const { return pimpl->documents.size(); }
    EditorRealmDocument* EditorRealmWorkspace::active_document() { return pimpl->active; }
    const EditorRealmDocument* EditorRealmWorkspace::active_document() const { return pimpl->active; }

    bool EditorRealmWorkspace::activate(std::uint64_t document_id) {
        if (pimpl->bound_context) return false;
        for (const auto& document : pimpl->documents) {
            if (document->id() == document_id) {
                pimpl->active = document.get();
                return true;
            }
        }
        return false;
    }

    bool EditorRealmWorkspace::bind_active(EditorContext& context, std::string& error) {
        try {
            if (pimpl->bound_context || !pimpl->active || !context.editor_realm_manager)
                throw std::runtime_error("cannot adopt startup manager");
            auto& document = *pimpl->active->pimpl;
            if (authored_baseline(document.name, context.editor_realm_manager->get_realm()) != document.baseline)
                throw std::runtime_error("startup recovery model differs from strict authored source");
            document.manager.reset();
            document.bound_manager = context.editor_realm_manager.get();
            document.bound_manager->bind_document_context(&context);
            pimpl->bound_context = &context;
            error.clear();
            return true;
        } catch (const std::exception& e) {
            error = e.what();
            return false;
        }
    }

    void EditorRealmWorkspace::select(EditorRealmDocument& document, EditorContext* context,
                                       const PrepareActivation& prepare) {
        if (&document == pimpl->active) return;
        if (context) {
            auto& old = *pimpl->active->pimpl;
            auto& next = *document.pimpl;
            if (!next.manager || old.bound_manager != context->editor_realm_manager.get())
                throw std::runtime_error("inconsistent active manager ownership");
            prepare(document); // may throw; no ownership has moved
            old.bound_manager->bind_document_context(nullptr);
            old.manager = std::move(context->editor_realm_manager);
            old.bound_manager = nullptr;
            context->editor_realm_manager = std::move(next.manager);
            next.bound_manager = context->editor_realm_manager.get();
            next.bound_manager->bind_document_context(context);
        }
        pimpl->active = &document;
    }

    bool EditorRealmWorkspace::open(const fs::path& absolute_source, std::string& error) {
        return open_impl(absolute_source, nullptr, {}, error);
    }

    bool EditorRealmWorkspace::open_bound(const fs::path& source, EditorContext& context,
                                         const PrepareActivation& prepare, std::string& error) {
        if (!prepare || pimpl->bound_context != &context || !pimpl->active ||
            !context.editor_realm_manager ||
            pimpl->active->pimpl->bound_manager != context.editor_realm_manager.get()) {
            error = "no matching bound authoring context";
            return false;
        }
        return open_impl(source, &context, prepare, error);
    }

    bool EditorRealmWorkspace::activate_bound(std::uint64_t id, EditorContext& context,
                                             const PrepareActivation& prepare, std::string& error) {
        try {
            if (!prepare || pimpl->bound_context != &context || !pimpl->active ||
                !context.editor_realm_manager ||
                pimpl->active->pimpl->bound_manager != context.editor_realm_manager.get())
                throw std::runtime_error("no matching bound authoring context");
            for (const auto& document : pimpl->documents) {
                if (document->id() != id) continue;
                select(*document, &context, prepare);
                error.clear();
                return true;
            }
            throw std::runtime_error("unknown Realm document ID");
        } catch (const std::exception& e) {
            error = e.what();
            return false;
        }
    }

    bool EditorRealmWorkspace::create_new(const std::string& name,std::string& error) {
        return create_new_impl(name,nullptr,{},error);
    }

    bool EditorRealmWorkspace::create_new_bound(const std::string& name,EditorContext& context,
                                               const PrepareActivation& prepare,std::string& error) {
        if (!prepare || pimpl->bound_context!=&context || !pimpl->active ||
            !context.editor_realm_manager ||
            pimpl->active->pimpl->bound_manager!=context.editor_realm_manager.get()) {
            error="no matching bound authoring context";
            return false;
        }
        return create_new_impl(name,&context,prepare,error);
    }

    bool EditorRealmWorkspace::create_new_impl(const std::string& name,EditorContext* context,
                                               const PrepareActivation& prepare,std::string& error) {
        try {
            if (pimpl->bound_context!=context)
                throw std::runtime_error("bound workspace requires frame-boundary activation");
            if (name.empty() || name.size()>255 ||
                name.find_first_not_of(' ')==std::string::npos)
                throw std::runtime_error("Realm name must contain 1 to 255 nonblank bytes");
            for (unsigned char ch:name)
                if (ch<32 || ch==127) throw std::runtime_error("Realm name contains a control character");
            if (pimpl->next_id==(std::numeric_limits<std::uint64_t>::max)())
                throw std::runtime_error("Realm document ID range exhausted");
            auto candidate=std::unique_ptr<EditorRealmDocument>(new EditorRealmDocument());
            auto& next=*candidate->pimpl;
            next.id=pimpl->next_id;
            next.name=name;
            next.manager=std::make_unique<EditorRealmManager>();
            next.manager->initialize_detached_document({});
            // No saved path, bytes or baseline; even an empty Realm is dirty.
            pimpl->documents.reserve(pimpl->documents.size()+1);
            select(*candidate,context,prepare);
            pimpl->documents.push_back(std::move(candidate));
            ++pimpl->next_id;
            error.clear();
            return true;
        } catch (const std::exception& e) {
            error=std::string("New authored Realm: ")+e.what();
            return false;
        }
    }

    bool EditorRealmWorkspace::save_active(const fs::path& requested,
                                           std::string& error,std::string& warning) {
        if (!pimpl->active) {
            error="Save Realm: no active Realm document";warning.clear();return false;
        }
        return save_document(*pimpl->active,requested,error,warning);
    }

    bool EditorRealmWorkspace::save_document(EditorRealmDocument& record,const fs::path& requested,
                                             std::string& error,std::string& warning) {
        error.clear();warning.clear();
        try {
            auto& document=*record.pimpl;
            auto* manager=document.current_manager();
            if (!manager || (pimpl->bound_context && (!pimpl->active ||
                !pimpl->bound_context->editor_realm_manager ||
                pimpl->active->pimpl->bound_manager!=pimpl->bound_context->editor_realm_manager.get() ||
                ((&record==pimpl->active) != (document.bound_manager!=nullptr)))))
                throw std::runtime_error("inconsistent active manager ownership");
            const bool replace=requested.empty();
            if (replace && !record.has_saved_source())
                throw std::runtime_error("new Realm requires Save As");
            const auto target=replace ? document.source : requested;
            if (!target.is_absolute()) throw std::runtime_error("absolute save path required");
            for (const auto& part:target.relative_path())
                if (part=="." || part=="..") throw std::runtime_error("save path contains dot segments");
            const auto parent=fs::canonical(target.parent_path());
            auto destination=parent/target.filename();
            const auto realms=fs::canonical(pimpl->root/"Assets"/"Realms");
            if (!below(realms,pimpl->root) ||
                (!fs::equivalent(parent,realms) && !below(parent,realms)))
                throw std::runtime_error("save destination must be below project Assets/Realms");
            if (replace && (destination!=document.source ||
                !record.source_matches_disk()))
                throw std::runtime_error("saved source changed outside the document");
            if (!replace) {
                for (const auto& other:pimpl->documents) {
                    if (!other->has_saved_source()) continue;
                    std::error_code ec;
                    if (destination==other->source_path() ||
                        fs::equivalent(destination,other->source_path(),ec))
                        throw std::runtime_error("save destination belongs to an open document");
                    // Windows case aliases of missing files are not equivalent.
                    // Conservatively reserve their spellings within the same parent.
                    auto left=destination.filename().wstring();
                    auto right=other->source_path().filename().wstring();
                    for (auto& ch:left) if(ch>=L'A' && ch<=L'Z') ch+=L'a'-L'A';
                    for (auto& ch:right) if(ch>=L'A' && ch<=L'Z') ch+=L'a'-L'A';
                    if (left==right && fs::equivalent(parent,other->source_path().parent_path(),ec))
                        throw std::runtime_error("save destination belongs to an open document");
                }
            }
            // No rewrite of unchanged source merely to normalize YAML.
            if (replace && !record.is_dirty()) return true;

            // Prepare both baselines before any filesystem publication.
            auto baseline=authored_baseline(document.name,manager->get_realm());
            auto snapshot=std::make_unique<RealmSnapshot>(
                RealmSnapshot::load_from_entity_archetype_vector(manager->get_realm()));
            snapshot->set_source_file_path(destination.string());
            std::optional<std::string> expected;
            if (replace) expected=document.bytes;
            std::string guid;
            if ((!replace && is_native_realm_suffix(destination)) ||
                (replace && !document.guid.empty())) {
                if (replace) {
                    guid=document.guid;
                    if (guid.empty()) throw std::runtime_error("native Realm source has no captured identity");
                } else {
                    auto generated=create_realm_document_guid(error);
                    if (!generated) throw std::runtime_error(error);
                    guid=std::move(*generated);
                    for (const auto& other:pimpl->documents)
                        if (other->document_guid()==guid)
                            throw std::runtime_error("generated native Realm identity is already open; retry Save As");
                }
            }
            std::string bytes;
            auto result=publish_workspace_realm_save(manager->get_realm(),document.name,
                pimpl->root.string(),destination.string(),expected,bytes,guid);
            if (!result.published) throw std::runtime_error(result.error);
            // No reload, manager replacement, or selection invalidation.
            // Raw baseline represents the exact current in-memory model;
            // the writer canonicalizes reserved metadata in the saved YAML.
            document.source.swap(destination);
            document.bytes.swap(bytes);
            document.guid.swap(guid);
            document.baseline.swap(baseline);
            manager->accept_saved_snapshot(std::move(snapshot));
            warning.swap(result.cleanup_warning);
            return true;
        } catch (const std::exception& e) {
            error=std::string("Save Realm: ")+e.what();
            return false;
        }
    }

    std::vector<const EditorRealmDocument*> EditorRealmWorkspace::documents() const {
        std::vector<const EditorRealmDocument*> result;
        result.reserve(pimpl->documents.size());
        for (const auto& doc:pimpl->documents) result.push_back(doc.get());
        return result;
    }

    std::vector<RealmSaveReport> EditorRealmWorkspace::save_all(const RealmSaveDestinations& destinations) {
        // Reject a stale/unknown request before any publication.
        for (const auto& entry:destinations) {
            if (entry.second.empty() ||
                std::none_of(pimpl->documents.begin(),pimpl->documents.end(),
                    [&](const auto& doc){return doc->id()==entry.first;}))
                throw std::invalid_argument("Save All destination must identify an open document and a nonempty path");
        }
        std::vector<RealmSaveReport> reports(pimpl->documents.size());
        for (std::size_t i=0;i<pimpl->documents.size();++i) {
            auto& doc=*pimpl->documents[i];
            auto& report=reports[i];report.id=doc.id();
            const auto destination=destinations.find(doc.id());
            const bool save_as=destination!=destinations.end();
            const bool unchanged=!save_as && !doc.is_dirty();
            if (save_document(doc,save_as ? destination->second : fs::path{},
                              report.error,report.warning))
                report.outcome=unchanged ? RealmSaveOutcome::Unchanged : RealmSaveOutcome::Saved;
        }
        return reports;
    }

    bool EditorRealmWorkspace::close(std::uint64_t id,bool discard,std::string& error) {
        return close_impl(id,discard,nullptr,{},error);
    }

    bool EditorRealmWorkspace::close_bound(std::uint64_t id,bool discard,EditorContext& context,
                                          const PrepareActivation& prepare,std::string& error) {
        if (!prepare || pimpl->bound_context!=&context || !pimpl->active ||
            !context.editor_realm_manager ||
            pimpl->active->pimpl->bound_manager!=context.editor_realm_manager.get()) {
            error="no matching bound authoring context";return false;
        }
        return close_impl(id,discard,&context,prepare,error);
    }

    bool EditorRealmWorkspace::close_impl(std::uint64_t id,bool discard,EditorContext* context,
                                         const PrepareActivation& prepare,std::string& error) {
        try {
            if (pimpl->bound_context!=context)
                throw std::runtime_error("bound workspace requires frame-boundary close");
            auto it=std::find_if(pimpl->documents.begin(),pimpl->documents.end(),
                [&](const auto& doc){return doc->id()==id;});
            if (it==pimpl->documents.end()) throw std::runtime_error("unknown Realm document ID");
            auto* closing=it->get();
            if (context && pimpl->documents.size()==1)
                throw std::runtime_error("cannot close the last bound Realm; use project exit");
            if (!discard && closing->requires_close_confirmation())
                throw std::runtime_error("unsaved edits or changed source; save or explicitly discard");
            if (closing==pimpl->active) {
                // First remaining document in opening order. Preparation may
                // throw; in that case no manager moves and nothing is erased.
                if (pimpl->documents.size()==1) pimpl->active=nullptr;
                else {
                    auto* next=pimpl->documents.front().get();
                    if (next==closing) next=pimpl->documents[1].get();
                    select(*next,context,prepare);
                }
            }
            pimpl->documents.erase(it);
            error.clear();
            return true;
        } catch (const std::exception& e) {
            error=std::string("Close Realm: ")+e.what();return false;
        }
    }

    bool EditorRealmWorkspace::write_session(const fs::path& file,std::string& detail) const {
        fs::path stage;
        bool published=false;
        detail.clear();
        try {
            session_file_present(file,pimpl->root);
            const auto realms=fs::canonical(pimpl->root/"Assets"/"Realms");
            session_require(below(realms,pimpl->root),"workspace Realm directory escaped project");
            SavedSession session;
            for (const auto& doc:pimpl->documents) {
                // Unsaved first-time documents and externally changed or
                // missing sources cannot be reconstructed from verified bytes.
                if (!doc->has_saved_source()) {
                    detail+="Omitted unnamed Realm #"+std::to_string(doc->id())+"\n";
                    continue;
                }
                if (!doc->source_matches_disk()) {
                    detail+="Omitted changed or missing source: "+doc->source_path().string()+"\n";
                    continue;
                }
                const auto source=fs::canonical(doc->source_path());
                if (!below(source,realms)) {
                    detail+="Omitted source outside project Realms: "+source.string()+"\n";
                    continue;
                }
                const auto relative=source.lexically_relative(realms);
                validate_relative_source(relative);
                if (doc.get()==pimpl->active) session.active=session.sources.size();
                session.sources.push_back(relative);
            }
            session_require(session.sources.size()<=session_max_documents,
                            "too many saved Realms for workspace preference");
            std::ostringstream out;out.imbue(std::locale::classic());
            out<<"SALIX_EDITOR_WORKSPACE_V1\n"<<session.sources.size()<<' '<<session.active<<'\n';
            for (const auto& source:session.sources) out<<std::quoted(source.generic_string())<<'\n';
            const auto bytes=out.str();
            parse_session(bytes);
            static std::atomic<unsigned long long> serial{0};
            for (int attempt=0;attempt<32;++attempt) {
                auto candidate=pimpl->root/("salix-workspace-stage-"+std::to_string(
                    std::chrono::steady_clock::now().time_since_epoch().count())+"-"+std::to_string(++serial));
                if (fs::create_directory(candidate)) {stage=std::move(candidate);break;}
            }
            session_require(!stage.empty(),"cannot reserve workspace stage");
            const auto staged=stage/"session";
            std::ofstream output(staged,std::ios::binary);
            output.write(bytes.data(),static_cast<std::streamsize>(bytes.size()));
            output.close();session_require(output.good(),"workspace stage write failed");
            session_require(read_session_bytes(staged)==bytes,"workspace stage verification failed");
            session_file_present(file,pimpl->root);
            if (!MoveFileExW(staged.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING))
                throw std::system_error(static_cast<int>(GetLastError()),std::system_category(),
                                        "workspace publication failed");
            published=true;
        } catch (const std::exception& e) {detail=e.what();}
        if (!stage.empty()) {
            std::error_code ec,dir_ec;
            fs::remove(stage/"session",ec);fs::remove(stage,dir_ec);
            if (ec || dir_ec) {
                if (!detail.empty()) detail+="; ";
                detail+="workspace stage cleanup failed";
            }
        }
        return published;
    }

    bool EditorRealmWorkspace::restore_session(const fs::path& file,EditorContext& context,
                                               const PrepareActivation& prepare,std::string& detail) {
        detail.clear();
        try {
            if (!session_file_present(file,pimpl->root)) return false;
            session_require(bool(prepare) && pimpl->bound_context==&context && pimpl->active &&
                pimpl->documents.size()==1 && context.editor_realm_manager &&
                pimpl->active->pimpl->bound_manager==context.editor_realm_manager.get() &&
                context.preview_realm && context.preview_realm->get_entities().empty() &&
                context.realm_is_dirty && context.deferred_commands.empty() &&
                context.sync_queue.empty(),"workspace restore requires initial empty preview");
            const auto saved=parse_session(read_session_bytes(file));
            if (saved.sources.empty()) return false;
            EditorRealmWorkspace restored(pimpl->root);
            const auto realms=fs::canonical(pimpl->root/"Assets"/"Realms");
            std::uint64_t high=session_highest_id(*context.editor_realm_manager);
            std::uint64_t active_id=0;
            for (std::size_t i=0;i<saved.sources.size();++i) {
                const auto old_size=restored.size();
                std::string error;
                if (!restored.open(realms/saved.sources[i],error)) {
                    detail+="Skipped "+saved.sources[i].generic_string()+": "+error+"\n";
                    continue;
                }
                auto* doc=restored.active_document();
                if (restored.size()==old_size) {
                    detail+="Skipped duplicate "+saved.sources[i].generic_string()+"\n";
                    if (i==saved.active) active_id=doc->id();
                    continue;
                }
                try {
                    high=(std::max)(high,session_highest_id(doc->manager()));
                } catch (const std::exception& e) {
                    detail+="Skipped "+saved.sources[i].generic_string()+": "+e.what()+"\n";
                    if (!restored.close(doc->id(),true,error))
                        throw std::runtime_error(error);
                    continue;
                }
                if (i==saved.active) active_id=doc->id();
            }
            if (restored.size()==0) {
                detail+="No remembered Realm could be opened; using startup Realm.";
                return false;
            }
            if (!active_id) active_id=restored.pimpl->documents.front()->id();
            session_require(restored.activate(active_id),"remembered active Realm unavailable");
            auto& next=*restored.pimpl->active->pimpl;
            // Before the first live rebuild, no preview or selection borrows
            // exist. Keep the old verified startup workspace intact until here.
            SimpleGuid::update_next_id(high);
            prepare(*restored.pimpl->active);
            context.begin_realm_edit_scope();
            context.clear_realm_selection();
            context.editor_realm_manager=std::move(next.manager);
            next.bound_manager=context.editor_realm_manager.get();
            next.bound_manager->bind_document_context(&context);
            restored.pimpl->bound_context=&context;
            pimpl.swap(restored.pimpl);
            return true;
        } catch (const std::exception& e) {
            detail=std::string("Workspace restore rejected: ")+e.what();return false;
        }
    }

    bool EditorRealmWorkspace::open_impl(const fs::path& absolute_source, EditorContext* context,
                                         const PrepareActivation& prepare, std::string& error) {
        try {
            if (pimpl->bound_context != context)
                throw std::runtime_error("bound workspace requires frame-boundary activation");
            if (!absolute_source.is_absolute())
                throw std::runtime_error("absolute authored Realm path required");
            const auto realms = fs::canonical(pimpl->root / "Assets" / "Realms");
            const auto source = fs::canonical(absolute_source);
            if (!fs::is_directory(realms) || !below(realms, pimpl->root) ||
                !fs::is_regular_file(source) || !below(source, realms))
                throw std::runtime_error("authored Realm must be a regular file below project Assets/Realms");

            for (const auto& document : pimpl->documents) {
                if (!document->has_saved_source()) continue;
                // Stored canonical name still identifies the open document
                // even if an external editor replaced the file at that name.
                std::error_code ec;
                if (source == document->source_path() ||
                    fs::equivalent(source, document->source_path(), ec)) {
                    select(*document, context, prepare);
                    error.clear();
                    return true;
                }
            }

            auto bytes = read_bytes(source);
            std::string guid;
            auto parsed = read_authored_realm_source(bytes,source,&guid);
            if (!parsed.document) throw std::runtime_error(parsed.error);
            if (!guid.empty()) {
                for (const auto& document:pimpl->documents)
                    if (document->document_guid()==guid)
                        throw std::runtime_error("native Realm document GUID is already open at another path");
            }
            // Prepare all owning data and both baselines before publication.
            auto candidate = std::unique_ptr<EditorRealmDocument>(new EditorRealmDocument());
            auto& next = *candidate->pimpl;
            if (pimpl->next_id==(std::numeric_limits<std::uint64_t>::max)())
                throw std::runtime_error("Realm document ID range exhausted");
            next.id = pimpl->next_id;
            next.source = source;
            next.bytes = std::move(bytes);
            next.guid = std::move(guid);
            next.name = std::move(parsed.document->name);
            next.baseline = authored_baseline(next.name, parsed.document->entities);
            next.manager = std::make_unique<EditorRealmManager>();
            next.manager->initialize_detached_document(std::move(parsed.document->entities));
            // Reserve before preparing the live preview so publication only
            // performs non-allocating unique_ptr moves after preparation.
            pimpl->documents.reserve(pimpl->documents.size() + 1);
            select(*candidate, context, prepare);
            pimpl->documents.push_back(std::move(candidate));
            ++pimpl->next_id;
            error.clear();
            return true;
        } catch (const std::exception& e) {
            error = std::string("Open authored Realm: ") + e.what();
            return false;
        }
    }
}
