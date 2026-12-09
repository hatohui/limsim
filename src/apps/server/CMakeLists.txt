add_executable(server
  include/hatogin/server/server_app.hpp
  include/hatogin/server/server_config.hpp
  src/server_app.cpp
  src/server_config.cpp
  src/main.cpp
)
target_include_directories(server PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(server PRIVATE core net save)
