add_executable(server
  include/hatogin/server/process_memory.hpp
  include/hatogin/server/server_app.hpp
  include/hatogin/server/server_config.hpp
  src/process_memory.cpp
  src/server_app.cpp
  src/server_config.cpp
  src/main.cpp
)
target_include_directories(server PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(server PRIVATE core sim net save)

if(WIN32)
  target_link_libraries(server PRIVATE psapi)
endif()
