add_library(save STATIC
  include/hatogin/save/persistence_worker.hpp
  include/hatogin/save/pg_client.hpp
  include/hatogin/save/pg_state_store.hpp
  include/hatogin/save/state_store.hpp
  src/persistence_worker.cpp
  src/pg_client.cpp
  src/pg_state_store.cpp
)
target_include_directories(save PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(save PUBLIC core sim)

if(WIN32)
  target_link_libraries(save PRIVATE ws2_32)
endif()

if(HATOGIN_BUILD_TESTS)
  add_subdirectory(tests)
endif()
