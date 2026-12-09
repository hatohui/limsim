hatogin_add_test(tests_api
  SOURCES api_smoke_test.cpp
  LIBS api
)

if(HATOGIN_BUILD_NET)
  hatogin_add_test(tests_integration
    SOURCES core_net_save_test.cpp
    LIBS core net save
  )
endif()
