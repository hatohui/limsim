#pragma once

#include <atomic>

#include "clock.hpp"
#include "state.hpp"

namespace hatogin::core
{
    class Engine
    {
    public:
        Engine();

        void run();
        void stop();

        [[nodiscard]] const EngineState& get_state() const;

    private:
        std::atomic<bool> running_ = true;
        EngineClock clock_;
        EngineState state_;

        void update();
    };
}