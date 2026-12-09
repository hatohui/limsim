#include <hatogin/net/protocol.hpp>

#include <doctest/doctest.h>

#include <variant>

using namespace hatogin::net;

TEST_CASE("protocol parses NDJSON commands and edge cases") {
    const auto accel = parse_client_line("  {\"type\" : \"accel\" , \"value\" : 3.5}  \r\n");
    CHECK(accel.kind == message_kind::command);
    REQUIRE(std::holds_alternative<hatogin::core::SetAccelerationCommand>(accel.command));
    CHECK(std::get<hatogin::core::SetAccelerationCommand>(accel.command).value ==
          doctest::Approx(3.5));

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
    CHECK(parse_client_line(R"({"type":"accel"})").kind == message_kind::invalid);
    CHECK(parse_client_line(R"({"type":"accel","value":})").kind == message_kind::invalid);
    CHECK(parse_client_line(R"({"type":"accel","value":"nope"})").kind == message_kind::invalid);
    CHECK(parse_client_line(R"({"type":"accel","value":1e999})").kind == message_kind::invalid);
    CHECK(parse_client_line(R"({"type":"unknown"})").kind == message_kind::invalid);
    CHECK(parse_client_line("{broken").kind == message_kind::invalid);
    CHECK(parse_client_line("{").kind == message_kind::invalid);
}

TEST_CASE("protocol parses plain text CLI fallback commands") {
    const auto accel = parse_client_line("ACCEL 3.5");
    CHECK(accel.kind == message_kind::command);
    REQUIRE(std::holds_alternative<hatogin::core::SetAccelerationCommand>(accel.command));
    CHECK(std::get<hatogin::core::SetAccelerationCommand>(accel.command).value ==
          doctest::Approx(3.5));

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
    CHECK(parse_client_line("ACCEL nope").kind == message_kind::invalid);
    CHECK(parse_client_line("ACCEL").kind == message_kind::invalid);
    CHECK(parse_client_line("UNKNOWN").kind == message_kind::invalid);
}

TEST_CASE("protocol formats NDJSON server responses") {
    const hatogin::core::EngineState state{
        .tick = 42,
        .sim_time_ms = 700,
        .position = 1.25,
        .velocity = 2.5,
        .acceleration = -0.5,
        .paused = true,
    };

    CHECK(format_state_line(state) ==
          "{\"type\":\"state\",\"tick\":42,\"sim_time_ms\":700,\"position\":1.2500,"
          "\"velocity\":2.5000,\"acceleration\":-0.5000,\"paused\":true}\n");
    hatogin::core::EngineState running = state;
    running.paused = false;
    CHECK(format_state_line(running) ==
          "{\"type\":\"state\",\"tick\":42,\"sim_time_ms\":700,\"position\":1.2500,"
          "\"velocity\":2.5000,\"acceleration\":-0.5000,\"paused\":false}\n");
    CHECK(format_pong_line() == "{\"type\":\"pong\"}\n");
    CHECK(format_ok_line("saved") == "{\"type\":\"ok\",\"event\":\"saved\"}\n");
    CHECK(format_error_line("unknown_command") ==
          "{\"type\":\"error\",\"code\":\"unknown_command\"}\n");
}
