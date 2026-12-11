#include <Salix/management/RealmFormat.h>
#include <cstddef>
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
