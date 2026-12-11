#define IMGUI_HAS_DOCK
#include <Editor/management/EditorLayout.h>
#include <Salix/management/ProjectManager.h>
#include <Salix/management/UserStoragePaths.h>
#include <imgui/imgui_internal.h>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <iostream>
#include <fstream>
#include <iomanip>
#include <locale>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <system_error>

namespace Salix::editor_layout {
    namespace fs=std::filesystem;
    namespace {
        constexpr std::size_t max_nodes=63,max_bytes=16384;
        void require(bool ok,const char* message) {
            if (!ok) throw std::runtime_error(message);
        }
        std::size_t validate_tree(const Layout& l,std::size_t i,unsigned depth) {
            require(i<l.nodes.size() && depth<=12,"invalid layout tree");
            const auto& n=l.nodes[i];
            if (n.axis=='L') {require(n.ratio==0,"invalid layout leaf");return i+1;}
            require((n.axis=='X'||n.axis=='Y') && std::isfinite(n.ratio) &&
                    n.ratio>=.01f && n.ratio<=.99f,"invalid layout split");
            return validate_tree(l,validate_tree(l,i+1,depth+1),depth+1);
        }
        void validate(const Layout& l) {
            require(!l.nodes.empty() && l.nodes.size()<=max_nodes,"invalid layout node count");
            require(validate_tree(l,0,0)==l.nodes.size(),"extra layout nodes");
            require(l.central_leaf>=0 && static_cast<std::size_t>(l.central_leaf)<l.nodes.size() &&
                l.nodes[l.central_leaf].axis=='L',"invalid central leaf");
            for(const auto& p:l.panels) {
                require(p.leaf==-1 || (p.leaf>=0 && static_cast<std::size_t>(p.leaf)<l.nodes.size() &&
                        l.nodes[p.leaf].axis=='L'),"invalid layout panel target");
                require(std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.w)&&std::isfinite(p.h)&&
                    p.x>=-10 && p.x<=10 && p.y>=-10 && p.y<=10 &&
                    p.w>0 && p.w<=10 && p.h>0 && p.h<=10 &&
                    p.order>=-1 && p.order<=32767,"invalid layout panel geometry");
            }
        }
        void emit(std::ostream& out,const Layout& l) {
            validate(l);
            out.imbue(std::locale::classic());
            out<<"SALIX_EDITOR_LAYOUT_V1\n"<<l.nodes.size()<<' '<<l.central_leaf<<'\n'<<std::setprecision(9);
            for (const auto& n:l.nodes) out<<n.axis<<' '<<n.ratio<<'\n';
            for (const auto& p:l.panels)
                out<<p.leaf<<' '<<p.visible<<' '<<p.x<<' '<<p.y<<' '<<p.w<<' '<<p.h<<' '<<p.collapsed<<' '<<p.order<<'\n';
        }
        void collect(const ImGuiDockNode* node,Layout& l,std::vector<ImGuiID>& ids,unsigned depth) {
            require(node && l.nodes.size()<max_nodes && depth<=12,"editor dock tree too complex");
            ids.push_back(node->ID);
            if (!node->IsSplitNode()) {
                if(node->IsCentralNode()) l.central_leaf=static_cast<int>(l.nodes.size());
                l.nodes.push_back({});return;
            }
            const auto* a=node->ChildNodes[0];const auto* b=node->ChildNodes[1];
            require(a && b,"incomplete editor dock tree");
            const bool x=node->SplitAxis==ImGuiAxis_X;
            const float av=x?a->SizeRef.x:a->SizeRef.y;
            const float bv=x?b->SizeRef.x:b->SizeRef.y;
            require(std::isfinite(av)&&std::isfinite(bv)&&av>0&&bv>0,"invalid dock split sizes");
            l.nodes.push_back({x?'X':'Y',std::clamp(av/(av+bv),.01f,.99f)});
            collect(a,l,ids,depth+1);collect(b,l,ids,depth+1);
        }
        std::size_t build(const Layout& l,std::size_t i,ImGuiID id,std::vector<ImGuiID>& ids) {
            ids[i]=id;
            const auto& n=l.nodes[i];
            if (n.axis=='L') return i+1;
            ImGuiID a=0,b=0;
            ImGui::DockBuilderSplitNode(id,n.axis=='X'?ImGuiDir_Left:ImGuiDir_Up,n.ratio,&a,&b);
            return build(l,build(l,i+1,a,ids),b,ids);
        }
        void position_window(const char* name,const Panel& p,ImVec2 display) {
            const auto w=std::clamp(p.w*display.x,1.f,display.x);
            const auto h=std::clamp(p.h*display.y,1.f,display.y);
            const ImVec2 size(w,h),pos(std::clamp(p.x*display.x,0.f,display.x-w),
                                       std::clamp(p.y*display.y,0.f,display.y-h));
            if(auto* window=ImGui::FindWindowByName(name)) {
                ImGui::SetWindowPos(window,pos,ImGuiCond_Always);
                ImGui::SetWindowSize(window,size,ImGuiCond_Always);
                ImGui::SetWindowCollapsed(window,p.collapsed,ImGuiCond_Always);
                window->DockOrder=static_cast<short>(p.order);
            }
            if(auto* settings=ImGui::FindWindowSettingsByID(ImHashStr(name))) {
                settings->Pos=ImVec2ih(static_cast<short>(std::clamp(pos.x,0.f,32767.f)),static_cast<short>(std::clamp(pos.y,0.f,32767.f)));
                settings->Size=ImVec2ih(static_cast<short>(std::clamp(size.x,1.f,32767.f)),static_cast<short>(std::clamp(size.y,1.f,32767.f)));
                settings->Collapsed=p.collapsed;
                settings->DockOrder=static_cast<short>(p.order);
                settings->ViewportId=ImGui::GetMainViewport()->ID;
                settings->ViewportPos=ImVec2ih(0,0);
            }
        }
    }

    Layout initial_layout() {
        // Ratios derived from the repository's existing captured imgui.ini:
        // 1920-wide host, 280-wide World Tree, 319-wide Scrying Mirror.
        // Central Designer/Portal tabs; optional utility panels closed.
        Layout l;
        l.nodes={{'X',280.f/1920.f},{},{'X',1321.f/1640.f},{},{}};
        l.central_leaf=3;
        l.panels[0].leaf=1;l.panels[1].leaf=4;
        for (int i=2;i<=5;++i) l.panels[i].leaf=3;
        l.panels[2].order=0;l.panels[3].order=1;
        l.panels[4].visible=false;l.panels[5].visible=false;
        l.panels[6].visible=false;
        l.panels[6].x=18.f/1920.f;l.panels[6].y=590.f/1009.f;
        l.panels[6].w=246.f/1920.f;l.panels[6].h=386.f/1009.f;
        return l;
    }

    namespace {
        Layout parse(const std::string& data) {
            std::istringstream input(data);input.imbue(std::locale::classic());
            std::string version;std::size_t count=0;
            require(bool(input>>version>>count) && version=="SALIX_EDITOR_LAYOUT_V1" &&
                count>0 && count<=max_nodes,"unsupported or malformed layout header");
            Layout l;l.nodes.resize(count);
            require(bool(input>>l.central_leaf),"missing central layout leaf");
            for(auto& n:l.nodes) require(bool(input>>n.axis>>n.ratio),"malformed layout node");
            for(auto& p:l.panels)
                require(bool(input>>p.leaf>>p.visible>>p.x>>p.y>>p.w>>p.h>>p.collapsed>>p.order),"malformed layout panel");
            input>>std::ws;require(input.eof(),"unexpected layout data");
            validate(l);return l;
        }

        // Missing is not synonymous with unreadable/offline/unsupported.
        std::optional<std::string> personal_snapshot(const fs::path& file) {
            require(file.is_absolute(),"personal layout path unavailable");
            const auto attrs=GetFileAttributesW(file.c_str());
            if(attrs==INVALID_FILE_ATTRIBUTES) {
                const auto code=GetLastError();
                if(code==ERROR_FILE_NOT_FOUND || code==ERROR_PATH_NOT_FOUND) return std::nullopt;
                throw std::system_error(static_cast<int>(code),std::system_category(),"personal layout attributes");
            }
            require(!(attrs&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_OFFLINE)) &&
                fs::is_regular_file(file) && fs::hard_link_count(file)==1,
                "personal layout is not an available ordinary single-link file");
            std::ifstream in(file,std::ios::binary);
            require(in.is_open(),"could not open personal layout");
            std::string bytes(max_bytes+1,'\0');
            in.read(bytes.data(),static_cast<std::streamsize>(bytes.size()));
            require(!in.bad() && (in.eof() || !in.fail()),"personal layout read failed");
            bytes.resize(static_cast<std::size_t>(in.gcount()));
            require(bytes.size()<=max_bytes && bytes.find('\0')==std::string::npos,"invalid personal layout bytes");
            return bytes;
        }

        void publish_personal(const fs::path& file,const std::optional<std::string>& expected,
                              const std::string& bytes,const ProjectManager& projects) {
            require(file.parent_path()==projects.user_storage_paths().preferences_directory,
                "personal layout destination is not the configured Preferences directory");
            std::string detail;
            if(!projects.prepare_preferences_folder(detail)) throw std::runtime_error(detail);
            require(personal_snapshot(file)==expected,"personal layout changed externally; restart before saving");
            struct Stage {
                fs::path root;
                ~Stage() {
                    if(root.empty()) return;
                    std::error_code file_error,dir_error;
                    fs::remove(root/L"layout",file_error);fs::remove(root,dir_error);
                    if(file_error || dir_error)
                        std::cerr<<"[Editor Layout] Personal layout stage cleanup incomplete.\n";
                }
            } stage;
            static std::atomic<unsigned long long> serial{0};
            for(int i=0;i<32;++i) {
                auto next=file.parent_path()/("salix-personal-layout-stage-"+std::to_string(
                    std::chrono::steady_clock::now().time_since_epoch().count())+"-"+std::to_string(++serial));
                if(fs::create_directory(next)) {stage.root=std::move(next);break;}
            }
            require(!stage.root.empty(),"could not reserve personal layout stage");
            const auto staged=stage.root/L"layout";
            std::ofstream out(staged,std::ios::binary);
            out.write(bytes.data(),static_cast<std::streamsize>(bytes.size()));
            out.close();
            require(out.good() && personal_snapshot(staged)==std::optional<std::string>(bytes),
                "personal layout stage verification failed");
            (void)parse(bytes);
            require(personal_snapshot(file)==expected,"personal layout changed externally; restart before saving");
            const DWORD flags=MOVEFILE_WRITE_THROUGH|(expected?MOVEFILE_REPLACE_EXISTING:0);
            if(!MoveFileExW(staged.c_str(),file.c_str(),flags))
                throw std::system_error(static_cast<int>(GetLastError()),std::system_category(),"personal layout publication failed");
            require(personal_snapshot(file)==std::optional<std::string>(bytes),
                "personal layout published but readback could not be verified");
        }
    }

    void PersonalLayout::configure(const UserStoragePaths& paths) {
        file.clear();legacy.clear();baseline.reset();blocked_reason.clear();baseline_valid=true;
        if(paths.cache_directory.is_absolute() && paths.cache_directory.filename()==L"Cache" &&
           paths.cache_directory.parent_path().filename()==L"SalixGameStudio")
            legacy=paths.cache_directory.parent_path()/L"EditorLayout.v1";
        if(!paths.preferences_directory.is_absolute()) {
            blocked_reason="personal layout storage unavailable";
            return;
        }
        file=paths.preferences_directory/L"EditorLayout.v1";
        try {
            baseline=personal_snapshot(file);
            if(baseline) (void)parse(*baseline);
        } catch(const std::exception& e) {baseline_valid=false;blocked_reason=e.what();}
    }

    bool PersonalLayout::restore(const ProjectManager& projects,Layout& result,std::string& detail) {
        try {
            // An existing but bad Documents file is not a missing file. Do
            // not hide its error by restoring an unrelated older arrangement.
            if(!baseline_valid) throw std::runtime_error(blocked_reason);
            if(!file.empty()) {
                require(personal_snapshot(file)==baseline,"personal layout changed externally; restart before restoring");
                if(baseline) {
                    result=parse(*baseline);detail="Restored personal default layout.";return true;
                }
            }
            require(!legacy.empty(),"personal layout file unavailable");
            const auto original=personal_snapshot(legacy);
            require(original.has_value(),"personal layout file unavailable");
            auto layout=parse(*original);
            // A failed migration must not prevent reading the valid old layout.
            try {
                if(!blocked_reason.empty()) throw std::runtime_error(blocked_reason);
                require(!file.empty(),"Preferences location unavailable");
                publish_personal(file,std::nullopt,*original,projects);
                baseline=*original;
                detail="Migrated and restored personal default layout; legacy retained.";
            } catch(const std::exception& e) {
                blocked_reason=e.what();
                detail="Restored legacy personal default layout (read-only); migration unavailable: "+blocked_reason;
            }
            result=std::move(layout);return true;
        } catch(const std::exception& e) {detail=e.what();return false;}
    }

    bool PersonalLayout::save(const ProjectManager& projects,const Layout& layout,std::string& detail) {
        try {
            if(!blocked_reason.empty()) throw std::runtime_error(blocked_reason);
            std::ostringstream out;emit(out,layout);
            const auto bytes=out.str();require(bytes.size()<=max_bytes,"personal layout too large");
            require(personal_snapshot(file)==baseline,"personal layout changed externally; restart before saving");
            if(!baseline || *baseline!=bytes) publish_personal(file,baseline,bytes,projects);
            baseline=bytes;detail.clear();return true;
        } catch(const std::exception& e) {blocked_reason=e.what();detail=blocked_reason;return false;}
    }

    bool read(const fs::path& file,Layout& result,std::string& error) {
        try {
            require(file.is_absolute() && fs::is_regular_file(file),"layout file unavailable");
            require(fs::file_size(file)<=max_bytes,"layout file too large");
            std::ifstream in(file,std::ios::binary);
            require(in.is_open(),"could not open layout file");
            std::string data(max_bytes+1,'\0');
            in.read(data.data(),static_cast<std::streamsize>(data.size()));
            require(!in.bad() && static_cast<std::size_t>(in.gcount())<=max_bytes,"layout read failed");
            data.resize(static_cast<std::size_t>(in.gcount()));
            result=parse(data);error.clear();return true;
        } catch(const std::exception& e) {error=e.what();return false;}
    }

    bool write(const fs::path& file,const Layout& l,std::string& error) {
        fs::path stage;
        bool published=false;
        try {
            require(file.is_absolute() && fs::is_directory(file.parent_path()),"layout directory unavailable");
            std::ostringstream out;emit(out,l);
            const auto bytes=out.str();require(bytes.size()<=max_bytes,"layout too large");
            std::error_code ec;
            auto status=fs::symlink_status(file,ec);
            require((!ec || ec==std::errc::no_such_file_or_directory) &&
                (status.type()==fs::file_type::not_found || status.type()==fs::file_type::regular),
                "layout destination is not an ordinary file");
            static std::atomic<unsigned long long> serial{0};
            for(int i=0;i<32;++i) {
                auto candidate=file.parent_path()/("salix-layout-stage-"+std::to_string(
                    std::chrono::steady_clock::now().time_since_epoch().count())+"-"+std::to_string(++serial));
                if(fs::create_directory(candidate)) {stage=std::move(candidate);break;}
            }
            require(!stage.empty(),"could not reserve layout stage");
            const auto staged=stage/"layout";
            std::ofstream output(staged,std::ios::binary);
            output.write(bytes.data(),static_cast<std::streamsize>(bytes.size()));
            output.close();require(output.good(),"could not write layout stage");
            Layout verified;std::string detail;
            require(read(staged,verified,detail),"layout stage verification failed");
            // Layout preferences intentionally allow replacement. Same parent;
            // no cross-volume copy. Never touch the descriptor or Realm.
            if(!MoveFileExW(staged.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING))
                throw std::system_error(static_cast<int>(GetLastError()),std::system_category(),"layout publication failed");
            published=true;error.clear();
        } catch(const std::exception& e) {error=e.what();}
        if (!stage.empty()) {
            std::error_code ec,dir_ec;
            fs::remove(stage/"layout",ec);fs::remove(stage,dir_ec);
            if(ec||dir_ec) {
                if (!error.empty()) error+="; ";
                error+="layout stage cleanup failed";
            }
        }
        return published;
    }

    void apply(const Layout& l,ImGuiID dockspace,ImVec2 display) {
        validate(l);
        require(display.x>=1 && display.y>=1,"invalid editor display");
        // Only this dockspace and named Editor windows are managed. Do not
        // clear/reload the shared ImGui settings or touch launcher/dialog state.
        ImGui::DockBuilderRemoveNode(dockspace);
        ImGui::DockBuilderAddNode(dockspace,ImGuiDockNodeFlags_DockSpace);
        ImGui::DockBuilderSetNodeSize(dockspace,display);
        std::vector<ImGuiID> ids(l.nodes.size());
        build(l,0,dockspace,ids);
        for(auto id:ids) {
            auto* node=ImGui::DockBuilderGetNode(id);
            if(node) node->SetLocalFlags(node->LocalFlags & ~ImGuiDockNodeFlags_CentralNode);
        }
        auto* central=ImGui::DockBuilderGetNode(ids[l.central_leaf]);
        require(central!=nullptr,"missing reconstructed central node");
        central->SetLocalFlags(central->LocalFlags | ImGuiDockNodeFlags_CentralNode);
        ImGui::DockBuilderGetNode(dockspace)->CentralNode=central;
        for(std::size_t i=0;i<titles.size();++i) {
            const auto& p=l.panels[i];
            const auto id=p.leaf<0?0:ids[p.leaf];
            ImGui::DockBuilderDockWindow(titles[i],id);
            position_window(titles[i],p,display);
        }
        ImGui::DockBuilderFinish(dockspace);
    }

    Layout capture(ImGuiID dockspace,ImVec2 display,const std::array<bool,titles.size()>& visible) {
        require(display.x>0&&display.y>0,"invalid editor display");
        Layout l;std::vector<ImGuiID> ids;
        collect(ImGui::DockBuilderGetNode(dockspace),l,ids,0);
        int first_leaf=0;while(l.nodes[first_leaf].axis!='L')++first_leaf;
        if(l.nodes[l.central_leaf].axis!='L') l.central_leaf=first_leaf;
        for(std::size_t i=0;i<titles.size();++i) {
            auto& p=l.panels[i];p.visible=visible[i];p.leaf=l.central_leaf;
            const auto* w=ImGui::FindWindowByName(titles[i]);
            const auto* s=ImGui::FindWindowSettingsByID(ImHashStr(titles[i]));
            const auto id=w?w->DockId:s?s->DockId:0;
            if(w || s) {
                const auto it=std::find(ids.begin(),ids.end(),id);
                p.leaf=it==ids.end()?-1:static_cast<int>(it-ids.begin());
                if(p.leaf>=0 && l.nodes[p.leaf].axis!='L') p.leaf=first_leaf;
            }
            if(w) {
                p.x=w->Pos.x/display.x;p.y=w->Pos.y/display.y;
                p.w=std::max(1.f,w->SizeFull.x)/display.x;
                p.h=std::max(1.f,w->SizeFull.y)/display.y;
                p.collapsed=w->Collapsed;p.order=w->DockOrder;
            } else if(s && s->Size.x>0 && s->Size.y>0) {
                p.x=s->Pos.x/display.x;p.y=s->Pos.y/display.y;
                p.w=s->Size.x/display.x;p.h=s->Size.y/display.y;
                p.collapsed=s->Collapsed;p.order=s->DockOrder;
            }
            // Floating windows in detached tab groups become individual
            // floating windows; the main dockspace topology is preserved.
            p.x=std::clamp(p.x,-10.f,10.f);p.y=std::clamp(p.y,-10.f,10.f);
            p.w=std::clamp(p.w,.001f,10.f);p.h=std::clamp(p.h,.001f,10.f);
        }
        validate(l);return l;
    }
}
