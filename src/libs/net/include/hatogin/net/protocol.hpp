#pragma once

#include <hatogin/core/command.hpp>
#include <hatogin/core/state.hpp>

#include <cstdint>
#include <string>
#include <string_view>

namespace hatogin::net {

enum class message_kind : std::uint8_t {
    command,
    get_state,
    save_now,
    ping,
    invalid,
};

struct ClientMessage {
    message_kind kind = message_kind::invalid;
    core::Command command{core::ResetCommand{}};
};

[[nodiscard]] ClientMessage parse_client_line(std::string_view line);
[[nodiscard]] std::string format_state_line(const core::EngineState& state,
                                            std::uint64_t server_rss_kb = 0);
[[nodiscard]] std::string format_pong_line();
[[nodiscard]] std::string format_ok_line(std::string_view event);
[[nodiscard]] std::string format_error_line(std::string_view code);

} // namespace hatogin::net
