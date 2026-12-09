#pragma once

#include <hatogin/save/pg_client.hpp>

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace hatogin::server {

struct ServerConfig {
    std::optional<save::PgConfig> pg;
    std::uint16_t port = 7777;
    std::string content_dir = "content/data";
    bool verbose_logs = false;
};

[[nodiscard]] std::optional<std::uint16_t> parse_port(std::string_view raw);
[[nodiscard]] ServerConfig load_server_config();

} // namespace hatogin::server
