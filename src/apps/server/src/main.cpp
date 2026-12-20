#include <hatogin/server/run_server.hpp>
#include <hatogin/sim/sim_runtime.hpp>

int main() {
    return hatogin::server::run_server({
        .name = "limsim",
        .default_content_dir = "games/limsim/content",
        .register_modules = hatogin::sim::register_game_modules,
    });
}
