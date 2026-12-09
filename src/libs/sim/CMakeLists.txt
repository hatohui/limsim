add_library(sim STATIC
  include/hatogin/sim/content_catalog.hpp
  include/hatogin/sim/event_bus.hpp
  include/hatogin/sim/sim_runtime.hpp
  include/hatogin/sim/world_state.hpp
  src/world/content_catalog.cpp
  src/world/sim_runtime.cpp
)

target_include_directories(sim PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(sim PUBLIC core)

if(HATOGIN_BUILD_TESTS)
  add_subdirectory(tests)
endif()
