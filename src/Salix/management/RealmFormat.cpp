#include <Salix/management/RealmFormat.h>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <stdexcept>
#include <unordered_set>
#include <utility>
#include <fstream>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>
#include <objbase.h>

namespace Salix {
    RealmFileKind realm_file_kind(const std::filesystem::path& file) {
        auto extension = file.extension().u8string();
        for (auto& ch : extension)
            if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
        if (extension == ".realm" || extension == ".rlm") return RealmFileKind::NativeBinary;
        if (extension == ".realmy" || extension == ".rlmy") return RealmFileKind::NativeYaml;
        if (extension == ".yaml" || extension == ".yml") return RealmFileKind::InterchangeYaml;
        return RealmFileKind::Unknown;
    }

    bool has_native_realm_binary_magic(const std::string& bytes) {
        return bytes.compare(0,8,"SLXREALM")==0;
    }

    bool is_native_realm_suffix(const std::filesystem::path& file) {
        const auto kind=realm_file_kind(file);
        return kind==RealmFileKind::NativeYaml || kind==RealmFileKind::NativeBinary;
    }

    bool is_native_realm_file(const std::filesystem::path& file) {
        const auto kind=realm_file_kind(file);
        if (kind==RealmFileKind::NativeYaml) return true;
        if (kind!=RealmFileKind::NativeBinary) return false;
        std::ifstream in(file,std::ios::binary);
        char prefix[8]{};
        return in.read(prefix,sizeof prefix) &&
            has_native_realm_binary_magic(std::string(prefix,sizeof prefix));
    }

    namespace {
        constexpr std::size_t max_bytes = 16u * 1024u * 1024u;
        constexpr std::size_t max_nodes = 1000000u;
        constexpr unsigned max_depth = 64u;

        void require(bool condition, const char* message) {
            if (!condition) throw std::runtime_error(message);
        }

        std::string explicit_tag(const YAML::Node& node) {
            const auto tag = node.Tag();
            return tag == "?" || tag == "!" ? std::string{} : tag;
        }

        void check_guid(const std::string& guid) {
            require(guid.size() == 36, "document GUID must be canonical lowercase hexadecimal");
            bool nonzero = false;
            for (std::size_t i = 0; i < guid.size(); ++i) {
                const char ch = guid[i];
                if (i == 8 || i == 13 || i == 18 || i == 23) {
                    require(ch == '-', "document GUID separator is invalid");
                } else {
                    require((ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f'),
                        "document GUID must be canonical lowercase hexadecimal");
                    nonzero = nonzero || ch != '0';
                }
            }
            require(nonzero, "nil document GUID is not allowed");
        }

        void check_fields(const YAML::Node& node,
                          std::initializer_list<const char*> fields) {
            require(node.IsMap() && explicit_tag(node).empty(), "expected ordinary mapping");
            require(node.size() == fields.size(), "missing, duplicate or unknown mapping field");
            std::unordered_set<std::string> keys;
            for (const auto& entry : node) {
                require(entry.first.IsScalar() && explicit_tag(entry.first).empty(),
                    "expected ordinary scalar field name");
                const auto key = entry.first.Scalar();
                bool known = false;
                for (const auto* field : fields) if (key == field) known = true;
                require(known && keys.insert(key).second, "duplicate or unknown mapping field");
            }
        }

        void check_tree(const YAML::Node& node, unsigned depth, std::size_t& remaining,
                        std::size_t& scalar_bytes) {
            require(depth <= max_depth && remaining != 0, "authored YAML tree too deep or large");
            --remaining;
            const auto tag = explicit_tag(node);
            require(tag.size() <= scalar_bytes, "authored YAML text budget exceeded");
            scalar_bytes -= tag.size();
            if (node.IsMap()) {
                std::unordered_set<std::string> keys;
                for (const auto& entry : node) {
                    require(entry.first.IsScalar(), "authored YAML mapping key must be scalar");
                    const auto key = entry.first.Scalar();
                    require(!key.empty(), "authored YAML mapping key is empty");
                    check_tree(entry.first, depth + 1, remaining, scalar_bytes);
                    require(keys.insert(key).second, "duplicate authored YAML mapping key");
                    check_tree(entry.second, depth + 1, remaining, scalar_bytes);
                }
            } else if (node.IsSequence()) {
                for (const auto& item : node)
                    check_tree(item, depth + 1, remaining, scalar_bytes);
            } else if (node.IsScalar()) {
                const auto size = node.Scalar().size();
                require(size <= scalar_bytes, "authored YAML text budget exceeded");
                scalar_bytes -= size;
            } else {
                require(node.IsNull(), "undefined authored YAML property");
            }
        }

        void check_payload(const YAML::Node& authored) {
            // Check the complete property tree before copying/emitting it.
            // Recursive aliases exhaust the traversal depth budget.
            std::size_t remaining = max_nodes;
            std::size_t scalar_bytes = max_bytes;
            check_tree(authored, 0, remaining, scalar_bytes);
            check_fields(authored, {"RealmFileVersion", "Settings", "Entities"});
            const auto version = authored["RealmFileVersion"];
            require(version.IsScalar() && explicit_tag(version).empty() &&
                version.as<double>() == 1.0, "unsupported authored Realm version");
            const auto settings = authored["Settings"];
            check_fields(settings, {"name"});
            require(settings["name"].IsScalar() && explicit_tag(settings["name"]).empty(),
                "authored Realm name must be a scalar");
            const auto entities = authored["Entities"];
            require(entities.IsSequence() && explicit_tag(entities).empty(),
                "authored Realm Entities must be a sequence");
        }

        // Compare ordered raw content, including explicit tags, not typed
        // conversions of unknown component properties. Non-specific YAML
        // tags and presentation style/comments are not persistent metadata.
        // Both trees have already passed the same bounded traversal.
        bool same_tree(const YAML::Node& a, const YAML::Node& b) {
            if (a.Type() != b.Type() || explicit_tag(a) != explicit_tag(b)) return false;
            if (a.IsScalar()) return a.Scalar() == b.Scalar();
            if (a.IsNull()) return true;
            if (a.size() != b.size()) return false;
            if (a.IsSequence()) {
                for (std::size_t i = 0; i < a.size(); ++i)
                    if (!same_tree(a[i], b[i])) return false;
            } else if (a.IsMap()) {
                auto other = b.begin();
                for (auto it = a.begin(); it != a.end(); ++it, ++other)
                    if (!same_tree(it->first, other->first) ||
                        !same_tree(it->second, other->second)) return false;
            } else return false;
            return true;
        }
    }

    namespace {
        // Binary node kinds are explicit wire values, not YAML's enum ABI.
        // Every node: kind byte, tag length+bytes, then scalar length+bytes
        // or sequence/map count followed by ordered child nodes.
        struct BinaryWriter {
            std::string bytes;
            void append(const char* data,std::size_t size) {
                require(size<=max_bytes-bytes.size(),"binary Realm byte limit exceeded");
                bytes.append(data,size);
            }
            void byte(unsigned value) {
                const char ch=static_cast<char>(value);
                append(&ch,1);
            }
            void u32(std::uint32_t value) {
                for(unsigned i=0;i<4;++i) byte((value>>(8*i))&255u);
            }
            void text(const std::string& value) {
                require(value.size()<=max_bytes,"binary Realm text too large");
                u32(static_cast<std::uint32_t>(value.size()));
                append(value.data(),value.size());
            }
            void node(const YAML::Node& n) {
                const unsigned kind=n.IsNull()?0u:n.IsScalar()?1u:n.IsSequence()?2u:3u;
                byte(kind);
                text(explicit_tag(n));
                if(kind==1) text(n.Scalar());
                else if(kind==2 || kind==3) {
                    u32(static_cast<std::uint32_t>(n.size()));
                    if(kind==2) {
                        for(const auto& item:n) node(item);
                    } else {
                        for(const auto& entry:n) {node(entry.first);node(entry.second);}
                    }
                }
            }
        };

        struct BinaryReader {
            const std::string& bytes;
            std::size_t pos=0,remaining=max_nodes;
            std::size_t available() const {return bytes.size()-pos;}
            std::string take(std::size_t count) {
                require(count<=available(),"truncated binary Realm");
                auto value=bytes.substr(pos,count);pos+=count;return value;
            }
            unsigned byte() {
                require(available()!=0,"truncated binary Realm");
                return static_cast<unsigned char>(bytes[pos++]);
            }
            std::uint32_t u32() {
                std::uint32_t value=0;
                for(unsigned i=0;i<4;++i) value|=static_cast<std::uint32_t>(byte())<<(8*i);
                return value;
            }
            std::string text() {return take(u32());}
            YAML::Node node(unsigned depth) {
                require(depth<=max_depth && remaining!=0,"binary Realm tree too deep or large");
                --remaining;
                const auto kind=byte();
                require(kind<=3,"unknown binary Realm node kind");
                const auto tag=text();
                require(tag!="?" && tag!="!","noncanonical binary Realm tag");
                YAML::Node result(kind==0?YAML::NodeType::Null:
                    kind==1?YAML::NodeType::Scalar:
                    kind==2?YAML::NodeType::Sequence:YAML::NodeType::Map);
                if(kind==1) result=text();
                else if(kind==2 || kind==3) {
                    const auto count=u32();
                    const auto factor=kind==3?2u:1u;
                    require(count<=remaining/factor && count<=available()/(5u*factor),
                        "binary Realm child count exceeds available data or budget");
                    std::unordered_set<std::string> keys;
                    for(std::uint32_t i=0;i<count;++i) {
                        auto first=node(depth+1);
                        if(kind==2) result.push_back(first);
                        else {
                            require(first.IsScalar() && !first.Scalar().empty() &&
                                keys.insert(first.Scalar()).second,"invalid binary Realm mapping key");
                            auto value=node(depth+1);
                            result.force_insert(first,value);
                        }
                    }
                }
                if(!tag.empty()) result.SetTag(tag);
                return result;
            }
        };
    }

    std::optional<NativeRealmYamlDocument> decode_native_realm_binary(
        const std::string& bytes,std::string& error) {
        try {
            require(bytes.size()<=max_bytes && has_native_realm_binary_magic(bytes),
                "invalid native binary Realm magic or size");
            BinaryReader reader{bytes,8};
            require(reader.u32()==1,"unsupported binary Realm version");
            auto guid=reader.take(36);
            check_guid(guid);
            auto authored=reader.node(0);
            require(reader.available()==0,"trailing bytes in binary Realm");
            check_payload(authored);
            error.clear();
            return NativeRealmYamlDocument{std::move(guid),std::move(authored)};
        } catch(const std::exception& e) {
            error=std::string("Native Realm binary: ")+e.what();
            return std::nullopt;
        }
    }

    std::optional<std::string> encode_native_realm_binary(
        const YAML::Node& authored,const std::string& document_guid,std::string& error) {
        try {
            check_guid(document_guid);
            check_payload(authored);
            BinaryWriter writer;
            writer.append("SLXREALM",8);
            writer.u32(1);
            writer.append(document_guid.data(),document_guid.size());
            writer.node(authored);
            const auto checked=decode_native_realm_binary(writer.bytes,error);
            if(!checked) return std::nullopt;
            require(checked->document_guid==document_guid &&
                same_tree(authored,checked->authored),"native binary Realm roundtrip mismatch");
            error.clear();
            return std::move(writer.bytes);
        } catch(const std::exception& e) {
            error=std::string("Native Realm binary: ")+e.what();
            return std::nullopt;
        }
    }

    std::optional<std::string> read_native_realm_bytes(
        const std::filesystem::path& file, std::string& error) {
        try {
            require(std::filesystem::is_regular_file(file), "native Realm is not a regular file");
            std::ifstream in(file, std::ios::binary);
            require(in.is_open(), "cannot open native Realm");
            std::string bytes;
            char chunk[8192];
            while (in.read(chunk, sizeof chunk) || in.gcount() != 0) {
                const auto count = static_cast<std::size_t>(in.gcount());
                require(count <= max_bytes - bytes.size(), "native Realm exceeds byte limit");
                bytes.append(chunk, count);
            }
            require(!in.bad() && in.eof() && !bytes.empty(), "native Realm read failed or empty");
            error.clear();
            return bytes;
        } catch (const std::exception& ex) {
            error = std::string("Native Realm read: ") + ex.what();
            return std::nullopt;
        }
    }

    std::optional<std::string> create_realm_document_guid(std::string& error) {
        try {
            GUID id{};
            require(SUCCEEDED(CoCreateGuid(&id)), "could not generate document GUID");
            wchar_t formatted[39]{};
            require(StringFromGUID2(id, formatted, 39) == 39, "could not format document GUID");
            std::string result;
            result.reserve(36);
            for (std::size_t i = 1; i <= 36; ++i) {
                auto ch = formatted[i];
                if (ch >= L'A' && ch <= L'F') ch += L'a' - L'A';
                require(ch <= 127, "unexpected GUID character");
                result.push_back(static_cast<char>(ch));
            }
            check_guid(result);
            error.clear();
            return result;
        } catch (const std::exception& ex) {
            error = std::string("Native Realm identity: ") + ex.what();
            return std::nullopt;
        }
    }

    std::optional<NativeRealmYamlDocument> decode_native_realm_yaml(
        const std::string& bytes, std::string& error) {
        try {
            require(!bytes.empty() && bytes.size() <= max_bytes,
                "native Realm YAML byte size is invalid");
            const auto documents = YAML::LoadAll(bytes);
            require(documents.size() == 1, "expected exactly one native Realm YAML document");
            const auto& root = documents.front();
            check_fields(root, {"SalixRealm", "Realm"});
            const auto header = root["SalixRealm"];
            check_fields(header, {"format_version", "document_guid"});
            const auto version = header["format_version"];
            require(version.IsScalar() && explicit_tag(version).empty() &&
                version.Scalar() == "1", "unsupported native Realm envelope version");
            const auto identity = header["document_guid"];
            require(identity.IsScalar() && explicit_tag(identity).empty(),
                "native Realm document GUID must be a scalar");
            auto guid = identity.Scalar();
            check_guid(guid);
            const auto authored = root["Realm"];
            check_payload(authored);
            error.clear();
            return NativeRealmYamlDocument{std::move(guid), authored};
        } catch (const std::exception& ex) {
            error = std::string("Native Realm YAML: ") + ex.what();
            return std::nullopt;
        }
    }

    std::optional<std::string> encode_native_realm_yaml(
        const YAML::Node& authored, const std::string& document_guid,
        std::string& error) {
        try {
            check_guid(document_guid);
            check_payload(authored);
            YAML::Node root(YAML::NodeType::Map);
            root["SalixRealm"]["format_version"] = 1;
            root["SalixRealm"]["document_guid"] = document_guid;
            root["Realm"] = authored;
            YAML::Emitter emitter;
            emitter << root;
            require(emitter.good(), "native Realm YAML emission failed");
            require(emitter.size() < max_bytes, "native Realm YAML byte size exceeded");
            std::string bytes(emitter.c_str(), emitter.size());
            bytes += '\n';
            // Check the actual emitted bytes, including raw scalar spelling,
            // ordered structure, explicit tags and the supplied identity.
            const auto checked = decode_native_realm_yaml(bytes, error);
            if (!checked) return std::nullopt;
            require(checked->document_guid == document_guid &&
                same_tree(authored, checked->authored), "native Realm YAML roundtrip mismatch");
            error.clear();
            return bytes;
        } catch (const std::exception& ex) {
            error = std::string("Native Realm YAML: ") + ex.what();
            return std::nullopt;
        }
    }
}
