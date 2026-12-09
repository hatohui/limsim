#pragma once

#include <variant>

namespace hatogin::core {

struct SetAccelerationCommand {
    double value = 0.0;
};

struct SetPausedCommand {
    bool paused = false;
};

struct ResetCommand {};

using Command = std::variant<SetAccelerationCommand, SetPausedCommand, ResetCommand>;

} // namespace hatogin::core
