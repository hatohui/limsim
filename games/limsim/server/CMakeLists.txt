add_executable(limsim_server main.cpp)
target_link_libraries(limsim_server PRIVATE hatogin_server limsim_sim)

if(HATOGIN_BUILD_TESTS)
  # The server must name the content file that failed to load.
  add_test(NAME limsim_server_reports_content_error COMMAND limsim_server)
  set_tests_properties(limsim_server_reports_content_error PROPERTIES
    ENVIRONMENT "HATOGIN_CONTENT_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/bad_content;HATOGIN_PORT=7799;PGHOST="
    PASS_REGULAR_EXPRESSION "Failed to load content catalog: .*empty\\.json"
    TIMEOUT 10
  )
endif()
