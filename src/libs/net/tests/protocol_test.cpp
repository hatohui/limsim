#include <hatogin/net/protocol.hpp>

#include <doctest/doctest.h>

#include <variant>

using namespace hatogin::net;

TEST_CASE("protocol parses NDJSON commands and edge cases") {
    const auto cmd = parse_client_line(
        "  {\"type\" : \"cmd\" , \"target\" : \"player\" , \"action\" : \"move\" , "
        "\"payload\" : \"1,0\"}  \r\n");
    CHECK(cmd.kind == message_kind::command);
    REQUIRE(std::holds_alternative<hatogin::core::ModuleCommand>(cmd.command));
    const auto& module_cmd = std::get<hatogin::core::ModuleCommand>(cmd.command);
    CHECK(module_cmd.target == "player");
    CHECK(module_cmd.action == "move");
    CHECK(module_cmd.payload == "1,0");

    const auto cmd_no_payload =
        parse_client_line(R"({"type":"cmd","target":"player","action":"drop"})");
    CHECK(cmd_no_payload.kind == message_kind::command);
    REQUIRE(std::holds_alternative<hatogin::core::ModuleCommand>(cmd_no_payload.command));
    CHECK(std::get<hatogin::core::ModuleCommand>(cmd_no_payload.command).payload.empty());

    const auto pause = parse_client_line(R"({"type": "pause"})");
    CHECK(pause.kind == message_kind::command);
    REQUIRE(std::holds_alternative<hatogin::core::SetPausedCommand>(pause.command));
    CHECK(std::get<hatogin::core::SetPausedCommand>(pause.command).paused);

    const auto resume = parse_client_line(R"({"type":"resume"})");
    CHECK(resume.kind == message_kind::command);
    REQUIRE(std::holds_alternative<hatogin::core::SetPausedCommand>(resume.command));
    CHECK(!std::get<hatogin::core::SetPausedCommand>(resume.command).paused);

    const auto reset = parse_client_line(R"({"type":"reset"})");
    CHECK(reset.kind == message_kind::command);
    CHECK(std::holds_alternative<hatogin::core::ResetCommand>(reset.command));

    CHECK(parse_client_line(R"({"type":"save"})").kind == message_kind::save_now);
    CHECK(parse_client_line(R"({"type":"get_state"})").kind == message_kind::get_state);
    CHECK(parse_client_line(R"({"type":"ping"})").kind == message_kind::ping);

    CHECK(parse_client_line("").kind == message_kind::invalid);
    CHECK(parse_client_line("   \t\r\n").kind == message_kind::invalid);
    CHECK(parse_client_line("{}").kind == message_kind::invalid);
    CHECK(parse_client_line(R"({"type":123})").kind == message_kind::invalid);
    CHECK(parse_client_line(R"({"type":"unclosed})").kind == message_kind::invalid);
    CHECK(parse_client_line(R"({"note":"type","type":"ping"})").kind == message_kind::ping);
    CHECK(parse_client_line(R"({"a":"type" , "type" : "ping"})").kind == message_kind::ping);
    CHECK(parse_client_line(R"({"type":"cmd"})").kind == message_kind::invalid);
    CHECK(parse_client_line(R"({"type":"cmd","target":"player"})").kind == message_kind::invalid);
    CHECK(parse_client_line(R"({"type":"cmd","target":"","action":"move"})").kind ==
          message_kind::invalid);
    CHECK(parse_client_line(R"({"type":"cmd","target":"player","action":""})").kind ==
          message_kind::invalid);
    CHECK(parse_client_line(R"({"type":"unknown"})").kind == message_kind::invalid);
    CHECK(parse_client_line("{broken").kind == message_kind::invalid);
    CHECK(parse_client_line("{").kind == message_kind::invalid);
}

TEST_CASE("protocol parses plain text CLI fallback commands") {
    const auto cmd = parse_client_line("CMD player move 1,0");
    CHECK(cmd.kind == message_kind::command);
    REQUIRE(std::holds_alternative<hatogin::core::ModuleCommand>(cmd.command));
    const auto& module_cmd = std::get<hatogin::core::ModuleCommand>(cmd.command);
    CHECK(module_cmd.target == "player");
    CHECK(module_cmd.action == "move");
    CHECK(module_cmd.payload == "1,0");

    const auto pause = parse_client_line("PAUSE");
    CHECK(pause.kind == message_kind::command);
    REQUIRE(std::holds_alternative<hatogin::core::SetPausedCommand>(pause.command));
    CHECK(std::get<hatogin::core::SetPausedCommand>(pause.command).paused);

    const auto resume = parse_client_line("RESUME");
    CHECK(resume.kind == message_kind::command);
    REQUIRE(std::holds_alternative<hatogin::core::SetPausedCommand>(resume.command));
    CHECK(!std::get<hatogin::core::SetPausedCommand>(resume.command).paused);

    const auto reset = parse_client_line("RESET");
    CHECK(reset.kind == message_kind::command);
    CHECK(std::holds_alternative<hatogin::core::ResetCommand>(reset.command));

    CHECK(parse_client_line("SAVE").kind == message_kind::save_now);
    CHECK(parse_client_line("GET").kind == message_kind::get_state);
    CHECK(parse_client_line("PING").kind == message_kind::ping);
    const auto cmd_no_payload = parse_client_line("CMD player drop");
    CHECK(cmd_no_payload.kind == message_kind::command);
    REQUIRE(std::holds_alternative<hatogin::core::ModuleCommand>(cmd_no_payload.command));
    CHECK(std::get<hatogin::core::ModuleCommand>(cmd_no_payload.command).payload.empty());
    CHECK(parse_client_line("CMD player").kind == message_kind::invalid);
    CHECK(parse_client_line("CMD").kind == message_kind::invalid);
    CHECK(parse_client_line("UNKNOWN").kind == message_kind::invalid);
}

TEST_CASE("protocol formats NDJSON server responses") {
    const hatogin::core::EngineState state{
        .tick = 42,
        .sim_time_ms = 700,
        .paused = true,
    };

    CHECK(format_state_line(state, 14336) ==
          "{\"type\":\"state\",\"tick\":42,\"sim_time_ms\":700,\"paused\":true,"
          "\"server_rss_kb\":14336}\n");
    hatogin::core::EngineState running = state;
    running.paused = false;
    CHECK(format_state_line(running) ==
          "{\"type\":\"state\",\"tick\":42,\"sim_time_ms\":700,\"paused\":false,"
          "\"server_rss_kb\":0}\n");
    CHECK(format_pong_line() == "{\"type\":\"pong\"}\n");
    CHECK(format_ok_line("saved") == "{\"type\":\"ok\",\"event\":\"saved\"}\n");
    CHECK(format_error_line("unknown_command") ==
          "{\"type\":\"error\",\"code\":\"unknown_command\"}\n");
}
