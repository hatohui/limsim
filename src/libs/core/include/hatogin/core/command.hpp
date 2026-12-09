#pragma once

#include <string>
#include <variant>

namespace hatogin::core {

struct SetPausedCommand {
    bool paused = false;
};

struct ResetCommand {};

struct ModuleCommand {
    std::string target;
    std::string action;
    std::string payload;
};

using Command = std::variant<SetPausedCommand, ResetCommand, ModuleCommand>;

} // namespace hatogin::core
