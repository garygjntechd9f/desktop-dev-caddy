include(FetchContent)

FetchContent_Declare(googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.17.0
        GIT_SHALLOW TRUE
    )

if(MSVC)
    set(gtest_force_shared_crt ON CACHE BOOL "Use the shared MSVC runtime")
endif()

set(BUILD_GMOCK OFF)
set(INSTALL_GTEST OFF CACHE BOOL "Install GoogleTest")

FetchContent_MakeAvailable(googletest)

add_executable(DevCaddyTests
    smoke_test.cpp
    cmd/cmd_hierarchy_test.cpp
    uuid/uuid_test.cpp
    json/json_test.cpp
    md5/md5_test.cpp
)

target_link_libraries(DevCaddyTests PRIVATE
    DevCaddy::Core
    GTest::gtest_main
    nlohmann_json::nlohmann_json
)

include(GoogleTest)

gtest_discover_tests(DevCaddyTests)

if(TARGET DevCaddy)
    include("${PROJECT_SOURCE_DIR}/cmake/SetupPytest.cmake")

    add_test(
        NAME devcaddy.cli
        COMMAND "${pytest_python}" -m pytest -v
                "${CMAKE_CURRENT_SOURCE_DIR}"
    )
    set_tests_properties(devcaddy.cli PROPERTIES
        ENVIRONMENT "DEVCADDY_EXE=$<TARGET_FILE:DevCaddy>;DEVCADDY_VERSION=${PROJECT_VERSION}"    
    )
endif()
