add_subdirectory(sim)

if(HATOGIN_BUILD_NET)
  add_subdirectory(server)
endif()
