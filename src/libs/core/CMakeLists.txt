add_library(core STATIC
  include/hatogin/core/clock.hpp
  include/hatogin/core/command.hpp
  include/hatogin/core/duration.hpp
  include/hatogin/core/engine.hpp
  include/hatogin/core/rng.hpp
  include/hatogin/core/sim_module.hpp
  include/hatogin/core/state.hpp
  src/engine.cpp
)
target_include_directories(core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

if(HATOGIN_BUILD_TESTS)
  add_subdirectory(tests)
endif()
