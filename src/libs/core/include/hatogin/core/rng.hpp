#pragma once

#include <cstdint>

namespace hatogin::core {

// Deterministic SplitMix64 pseudo-random generator for reproducible simulation runs.
class SeededRng {
  public:
    explicit SeededRng(std::uint64_t seed = 0x5EED1234ULL) noexcept : seed_(seed), state_(seed) {}

    void reset(std::uint64_t seed) noexcept {
        seed_ = seed;
        state_ = seed;
    }

    void reset() noexcept {
        state_ = seed_;
    }

    [[nodiscard]] std::uint64_t seed() const noexcept {
        return seed_;
    }

    [[nodiscard]] std::uint64_t next_u64() noexcept {
        std::uint64_t z = (state_ += 0x9E3779B97F4A7C15ULL);
        z = (z ^ (z >> 30U)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27U)) * 0x94D049BB133111EBULL;
        return z ^ (z >> 31U);
    }

    [[nodiscard]] double next_unit_double() noexcept {
        constexpr double k_inv53 = 1.0 / 9007199254740992.0; // 2^53
        return static_cast<double>(next_u64() >> 11U) * k_inv53;
    }

    [[nodiscard]] std::uint64_t next_bound(std::uint64_t bound) noexcept {
        if (bound == 0) {
            return 0;
        }
        return next_u64() % bound;
    }

  private:
    std::uint64_t seed_;
    std::uint64_t state_;
};

} // namespace hatogin::core
