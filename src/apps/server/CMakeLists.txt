add_executable(server src/main.cpp)
target_link_libraries(server PRIVATE hatogin_server limsim_sim)
