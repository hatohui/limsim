#include <hatogin/net/protocol.hpp>

#include <cctype>
#include <locale>
#include <optional>
#include <sstream>
#include <string>
#include <utility>

namespace hatogin::net {

namespace {

std::string_view trim_ascii(std::string_view text) {
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front())) != 0) {
        text.remove_prefix(1);
    }
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back())) != 0) {
        text.remove_suffix(1);
    }
    return text;
}

std::optional<std::string_view> find_json_value_start(std::string_view json, std::string_view key) {
    const std::string token = "\"" + std::string(key) + "\"";
    std::size_t pos = json.find(token);
    while (pos != std::string_view::npos) {
        std::size_t idx = pos + token.size();
        while (idx < json.size() && std::isspace(static_cast<unsigned char>(json[idx])) != 0) {
            ++idx;
        }
        if (idx < json.size() && json[idx] == ':') {
            ++idx;
            while (idx < json.size() && std::isspace(static_cast<unsigned char>(json[idx])) != 0) {
                ++idx;
            }
            return json.substr(idx);
        }
        pos = json.find(token, pos + 1);
    }
    return std::nullopt;
}

std::optional<std::string> extract_json_string(std::string_view json, std::string_view key) {
    const auto rest = find_json_value_start(json, key);
    if (!rest.has_value() || rest->empty() || rest->front() != '"') {
        return std::nullopt;
    }
    const std::size_t end = rest->find('"', 1);
    if (end == std::string_view::npos) {
        return std::nullopt;
    }
    return std::string(rest->substr(1, end - 1));
}

ClientMessage parse_json_line(std::string_view json) {
    if (json.size() < 2 || json.front() != '{' || json.back() != '}') {
        return {};
    }

    const auto type = extract_json_string(json, "type");
    if (!type.has_value()) {
        return {};
    }

    if (*type == "ping") {
        return {.kind = message_kind::ping};
    }
    if (*type == "get_state") {
        return {.kind = message_kind::get_state};
    }
    if (*type == "save") {
        return {.kind = message_kind::save_now};
    }
    if (*type == "pause") {
        return {
            .kind = message_kind::command,
            .command = core::SetPausedCommand{.paused = true},
        };
    }
    if (*type == "resume") {
        return {
            .kind = message_kind::command,
            .command = core::SetPausedCommand{.paused = false},
        };
    }
    if (*type == "reset") {
        return {
            .kind = message_kind::command,
            .command = core::ResetCommand{},
        };
    }
    if (*type == "cmd") {
        auto target = extract_json_string(json, "target");
        auto action = extract_json_string(json, "action");
        if (!target.has_value() || target->empty() || !action.has_value() || action->empty()) {
            return {};
        }
        auto payload = extract_json_string(json, "payload").value_or("");
        return {
            .kind = message_kind::command,
            .command =
                core::ModuleCommand{
                    .target = std::move(*target),
                    .action = std::move(*action),
                    .payload = std::move(payload),
                },
        };
    }

    return {};
}

ClientMessage parse_text_line(std::string_view line) {
    std::istringstream iss{std::string(line)};
    iss.imbue(std::locale::classic());
    std::string verb;
    if (!(iss >> verb)) {
        return {};
    }

    if (verb == "PING") {
        return {.kind = message_kind::ping};
    }
    if (verb == "GET") {
        return {.kind = message_kind::get_state};
    }
    if (verb == "SAVE") {
        return {.kind = message_kind::save_now};
    }
    if (verb == "PAUSE") {
        return {
            .kind = message_kind::command,
            .command = core::SetPausedCommand{.paused = true},
        };
    }
    if (verb == "RESUME") {
        return {
            .kind = message_kind::command,
            .command = core::SetPausedCommand{.paused = false},
        };
    }
    if (verb == "RESET") {
        return {
            .kind = message_kind::command,
            .command = core::ResetCommand{},
        };
    }
    if (verb == "CMD") {
        std::string target;
        std::string action;
        if (!(iss >> target >> action)) {
            return {};
        }
        std::string rest;
        std::getline(iss, rest);
        return {
            .kind = message_kind::command,
            .command =
                core::ModuleCommand{
                    .target = std::move(target),
                    .action = std::move(action),
                    .payload = std::string(trim_ascii(rest)),
                },
        };
    }

    return {};
}

} // namespace

ClientMessage parse_client_line(std::string_view line) {
    const std::string_view trimmed = trim_ascii(line);
    if (trimmed.empty()) {
        return {};
    }
    if (trimmed.front() == '{') {
        return parse_json_line(trimmed);
    }
    return parse_text_line(trimmed);
}

std::string format_state_line(const core::EngineState& state, std::uint64_t server_rss_kb) {
    std::ostringstream oss;
    oss.imbue(std::locale::classic());
    oss << R"({"type":"state","tick":)" << state.tick << R"(,"sim_time_ms":)" << state.sim_time_ms
        << R"(,"paused":)" << (state.paused ? "true" : "false") << R"(,"server_rss_kb":)"
        << server_rss_kb << "}\n";
    return oss.str();
}

std::string format_pong_line() {
    return "{\"type\":\"pong\"}\n";
}

std::string format_ok_line(std::string_view event) {
    return std::string(R"({"type":"ok","event":")") + std::string(event) + "\"}\n";
}

std::string format_error_line(std::string_view code) {
    return std::string(R"({"type":"error","code":")") + std::string(code) + "\"}\n";
}

} // namespace hatogin::net
