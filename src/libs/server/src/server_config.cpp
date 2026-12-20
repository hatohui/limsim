#include <hatogin/server/server_config.hpp>

#include <charconv>
#include <cstdlib>
#include <limits>
#include <string>
#include <system_error>
#include <utility>

namespace hatogin::server {

namespace {

[[nodiscard]] std::optional<std::string> read_env(const char* name) {
    const char* value = std::getenv(name); // NOLINT(concurrency-mt-unsafe)
    if (value == nullptr || *value == '\0') {
        return std::nullopt;
    }
    return std::string(value);
}

[[nodiscard]] std::string env_or(const char* name, std::string_view fallback) {
    return read_env(name).value_or(std::string(fallback));
}

[[nodiscard]] std::uint16_t env_port(const char* name, std::uint16_t fallback) {
    return read_env(name)
        .and_then([](const std::string& raw) { return parse_port(raw); })
        .value_or(fallback);
}

[[nodiscard]] bool env_verbose() {
    if (const auto raw = read_env("HATOGIN_VERBOSE"); raw.has_value()) {
        return *raw == "1" || *raw == "true" || *raw == "TRUE";
    }
    if (const auto level = read_env("HATOGIN_LOG_LEVEL"); level.has_value()) {
        return *level == "debug" || *level == "DEBUG" || *level == "trace" || *level == "TRACE";
    }
    return false;
}

} // namespace

std::optional<std::uint16_t> parse_port(std::string_view raw) {
    if (raw.empty()) {
        return std::nullopt;
    }

    unsigned int parsed = 0;
    const char* const begin = raw.data();
    const char* const end = begin + raw.size();
    const auto [ptr, ec] = std::from_chars(begin, end, parsed);
    if (ec != std::errc{} || ptr != end || parsed == 0 ||
        parsed > std::numeric_limits<std::uint16_t>::max()) {
        return std::nullopt;
    }

    return static_cast<std::uint16_t>(parsed);
}

std::string resolve_content_dir(std::optional<std::string> env_value,
                                std::string_view default_content_dir) {
    return std::move(env_value).value_or(std::string(default_content_dir));
}

std::optional<std::string> content_dir_warning(const std::filesystem::path& dir) {
    std::error_code ec;
    if (std::filesystem::exists(dir, ec)) {
        return std::nullopt;
    }
    std::string warning = "Content directory not found: ";
    warning += dir.string();
    warning += "; running with no content. Set HATOGIN_CONTENT_DIR to override.";
    return warning;
}

ServerConfig load_server_config(std::string_view default_content_dir) {
    std::optional<save::PgConfig> pg;
    if (const auto host = read_env("PGHOST"); host.has_value()) {
        pg = save::PgConfig{
            .host = *host,
            .port = env_port("PGPORT", 5432),
            .user = env_or("PGUSER", "limsim"),
            .password = env_or("PGPASSWORD", "limsim"),
            .database = env_or("PGDATABASE", "limsim"),
        };
    }

    return {
        .pg = std::move(pg),
        .port = env_port("HATOGIN_PORT", 7777),
        .content_dir = resolve_content_dir(read_env("HATOGIN_CONTENT_DIR"), default_content_dir),
        .verbose_logs = env_verbose(),
    };
}

} // namespace hatogin::server
