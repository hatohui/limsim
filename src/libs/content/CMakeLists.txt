add_library(content STATIC
  include/hatogin/content/content_catalog.hpp
  include/hatogin/content/content_id.hpp
  src/content_catalog.cpp
)
target_include_directories(content PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(content PUBLIC core)

if(HATOGIN_BUILD_TESTS)
  add_subdirectory(tests)
endif()
