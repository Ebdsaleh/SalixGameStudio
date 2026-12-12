#pragma once

#include <Salix/core/Core.h>
#include <yaml-cpp/yaml.h>
#include <optional>
#include <string>

namespace Salix {
    // Extension intent only, not detection of the actual contents of a file.
    // Legacy .realm YAML/JSON is distinguished by the content-aware
    // integration dispatcher. This API does not open or modify files.
    enum class RealmFileKind { Unknown, NativeBinary, NativeYaml, InterchangeYaml };

    SALIX_API RealmFileKind realm_file_kind(const std::filesystem::path& file);
    // Native binary intent is not proof of content: legacy .realm files may
    // contain authored YAML or runtime JSON. Exact magic identifies binary.
    SALIX_API bool has_native_realm_binary_magic(const std::string& bytes);
    SALIX_API bool is_native_realm_file(const std::filesystem::path& file);
    SALIX_API bool is_native_realm_suffix(const std::filesystem::path& file);

    // Read exact bytes of a regular native Realm file with the codec byte limit.
    // No parsing, writes or file-format inference. Empty/oversized files reject.
    SALIX_API std::optional<std::string> read_native_realm_bytes(
        const std::filesystem::path& file, std::string& error);

    // OS-generated persistent document identity; not a session or Entity ID.
    SALIX_API std::optional<std::string> create_realm_document_guid(std::string& error);

    struct NativeRealmYamlDocument {
        std::string document_guid;
        YAML::Node authored;
    };

    // Native envelope V1: SalixRealm {format_version, document_guid}, Realm
    // {RealmFileVersion, Settings, Entities}. Identity is supplied by the
    // caller; it is not an Entity ID or a session document ID.
    // Validate bounded YAML structure only, not authored graph semantics.
    // Both calls are side-effect free; failure returns nullopt and error.
    SALIX_API std::optional<NativeRealmYamlDocument> decode_native_realm_yaml(
        const std::string& bytes, std::string& error);
    SALIX_API std::optional<std::string> encode_native_realm_yaml(
        const YAML::Node& authored, const std::string& document_guid,
        std::string& error);
    // Binary V1 uses the same authored payload and persistent GUID as YAML.
    // Magic SLXREALM, LE uint32 version, 36-byte GUID, then ordered nodes.
    SALIX_API std::optional<NativeRealmYamlDocument> decode_native_realm_binary(
        const std::string& bytes, std::string& error);
    SALIX_API std::optional<std::string> encode_native_realm_binary(
        const YAML::Node& authored, const std::string& document_guid,
        std::string& error);
}
