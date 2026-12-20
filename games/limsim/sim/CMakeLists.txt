add_library(limsim_sim STATIC
  include/limsim/sim/sim_runtime.hpp
  src/sim_runtime.cpp
)

target_include_directories(limsim_sim PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(limsim_sim PUBLIC core world)

if(HATOGIN_BUILD_TESTS)
  add_subdirectory(tests)
endif()
