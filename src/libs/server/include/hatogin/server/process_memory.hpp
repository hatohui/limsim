#pragma once

#include <cstdint>

namespace hatogin::server {

// Returns the current server process resident set size (RSS) in KiB, or 0 if unavailable.
[[nodiscard]] std::uint64_t read_process_rss_kb();

} // namespace hatogin::server
