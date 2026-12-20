#pragma once

#include <hatogin/core/engine.hpp>
#include <hatogin/world/world.hpp>

#include <functional>
#include <string_view>

namespace hatogin::server {

// What a game hands the engine: its name, where its content lives, and its rule modules.
struct GameDefinition {
    std::string_view name;
    std::string_view default_content_dir;
    std::function<void(core::Engine&, world::World&)> register_modules;
};

} // namespace hatogin::server
