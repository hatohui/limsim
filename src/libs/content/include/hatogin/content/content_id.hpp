#pragma once

#include <compare>
#include <cstdint>

namespace hatogin::content {

// Runtime id of a content entry. 0 is invalid; loaded entries start at 1.
struct ContentId {
    std::uint32_t value = 0;

    auto operator<=>(const ContentId&) const = default;

    [[nodiscard]] constexpr bool valid() const noexcept {
        return value != 0;
    }
};

} // namespace hatogin::content
