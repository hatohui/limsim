#pragma once

#include <hatogin/save/pg_client.hpp>

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace hatogin::server {

struct ServerConfig {
    std::optional<save::PgConfig> pg;
    std::uint16_t port = 7777;
    std::string content_dir;
    bool verbose_logs = false;
};

[[nodiscard]] std::optional<std::uint16_t> parse_port(std::string_view raw);
[[nodiscard]] std::string resolve_content_dir(std::optional<std::string> env_value,
                                              std::string_view default_content_dir);
// Returns a warning when the content directory does not exist; the server then runs with no
// content. The text never echoes the path, which may come from the environment.
[[nodiscard]] std::optional<std::string> content_dir_warning(const std::filesystem::path& dir);
[[nodiscard]] ServerConfig load_server_config(std::string_view default_content_dir);

} // namespace hatogin::server
