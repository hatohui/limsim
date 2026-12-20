add_library(world STATIC
  include/hatogin/world/event_bus.hpp
  include/hatogin/world/event_flush_module.hpp
  include/hatogin/world/world.hpp
  src/event_flush_module.cpp
)
target_include_directories(world PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(world PUBLIC core content)

if(HATOGIN_BUILD_TESTS)
  add_subdirectory(tests)
endif()
