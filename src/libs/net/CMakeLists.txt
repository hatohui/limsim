add_library(net STATIC
  include/hatogin/net/protocol.hpp
  include/hatogin/net/socket_init.hpp
  include/hatogin/net/tcp_listener.hpp
  include/hatogin/net/tcp_socket.hpp
  src/protocol.cpp
  src/socket_init.cpp
  src/tcp_listener.cpp
  src/tcp_socket.cpp
)
target_include_directories(net PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(net PUBLIC core sim)

if(WIN32)
  target_link_libraries(net PUBLIC ws2_32)
endif()

if(HATOGIN_BUILD_TESTS)
  add_subdirectory(tests)
endif()
