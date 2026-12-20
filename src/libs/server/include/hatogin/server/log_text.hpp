#pragma once

#include <string>
#include <string_view>

namespace hatogin::server {

// Replaces control characters with '?' so text from the environment or disk cannot forge log lines.
[[nodiscard]] std::string sanitize_for_log(std::string_view text);

} // namespace hatogin::server
