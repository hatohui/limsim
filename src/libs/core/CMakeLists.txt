add_library(core INTERFACE
        include/hatogin/core/clock.hpp
        include/hatogin/core/engine.hpp
        src/engine.cpp
        include/hatogin/core/state.hpp
        include/hatogin/core/duration.hpp
)
target_include_directories(core INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)