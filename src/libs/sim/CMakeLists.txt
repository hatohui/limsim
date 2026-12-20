add_library(sim STATIC
  include/hatogin/sim/sim_runtime.hpp
  src/world/sim_runtime.cpp
)

target_include_directories(sim PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(sim PUBLIC core world)

if(HATOGIN_BUILD_TESTS)
  add_subdirectory(tests)
endif()
