add_library(hatogin_server STATIC
  include/hatogin/server/game_definition.hpp
  include/hatogin/server/log_text.hpp
  include/hatogin/server/process_memory.hpp
  include/hatogin/server/run_server.hpp
  include/hatogin/server/server_app.hpp
  include/hatogin/server/server_config.hpp
  src/log_text.cpp
  src/process_memory.cpp
  src/register_modules.cpp
  src/run_server.cpp
  src/server_app.cpp
  src/server_config.cpp
)
target_include_directories(hatogin_server PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(hatogin_server PUBLIC core content world net save)

if(WIN32)
  target_link_libraries(hatogin_server PRIVATE psapi)
endif()

if(HATOGIN_BUILD_TESTS)
  add_subdirectory(tests)
endif()
