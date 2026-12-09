cmake_minimum_required(VERSION 3.28)

project(DevCaddy 
    VERSION 0.1.0
    DESCRIPTION "A desktop toolkit for developers"
    LANGUAGES CXX)

include(FetchContent)

set(SDL_SHARED OFF)
set(SDL_STATIC ON)
set(SDL_TEST_LIBRARY OFF)
set(SDL_INSTALL OFF)

FetchContent_Declare(CLI11
    GIT_REPOSITORY https://github.com/CLIUtils/CLI11.git
    GIT_TAG v2.7.2
    GIT_SHALLOW TRUE
)

FetchContent_Declare(SDL3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG release-3.4.4
    GIT_SHALLOW TRUE
)

FetchContent_Declare(imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.92.6
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(CLI11 SDL3 imgui)
find_package(OpenGL REQUIRED)

add_library(imgui STATIC
    "${imgui_SOURCE_DIR}/imgui.cpp"
    "${imgui_SOURCE_DIR}/imgui_draw.cpp"
    "${imgui_SOURCE_DIR}/imgui_tables.cpp"
    "${imgui_SOURCE_DIR}/imgui_widgets.cpp"
    "${imgui_SOURCE_DIR}/imgui_demo.cpp"
    "${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp"
    "${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp"
)

target_include_directories(imgui PUBLIC
    "${imgui_SOURCE_DIR}"
    "${imgui_SOURCE_DIR}/backends"
)

target_link_libraries(imgui PRIVATE SDL3::SDL3 ${CMAKE_DL_LIBS})

add_executable(DevCaddy
    src/main.cpp
)

set_target_properties(DevCaddy PROPERTIES
    CXX_STANDARD 17
    CMAKE_CXX_STANDARD_REQUIRED ON
    CMAKE_CXX_EXTENSIONS OFF
)

if(MSVC)
    target_compile_options(DevCaddy PRIVATE /EHsc)
endif()

target_link_libraries(DevCaddy PRIVATE CLI11::CLI11 imgui SDL3::SDL3 OpenGL::GL)

target_compile_definitions(DevCaddy PRIVATE DEV_CADDY_VERSION="${PROJECT_VERSION}")

install(TARGETS DevCaddy
    RUNTIME DESTINATION bin
)

include(CTest)

if(BUILD_TESTING)
    FetchContent_Declare(googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.17.0
        GIT_SHALLOW TRUE
    )

    if(MSVC)
        set(gtest_force_shared_crt ON CACHE BOOL "Use the shared MSVC runtime")
    endif()

    set(INSTALL_GTEST OFF CACHE BOOL "Install GoogleTest")
    FetchContent_MakeAvailable(googletest)

    add_executable(DevCaddyTests tests/smoke_test.cpp)
    target_link_libraries(DevCaddyTests PRIVATE GTest::gtest_main)

    include(GoogleTest)
    gtest_discover_tests(DevCaddyTests)

    set(pytest_venv "${PROJECT_SOURCE_DIR}/out/pytest-venv")

    if(WIN32)
        set(pytest_python "${pytest_venv}/Scripts/python.exe")
    else()
        set(pytest_python "${pytest_venv}/bin/python")
    endif()

    file(MAKE_DIRECTORY "${pytest_venv}")
    set(pytest_setup_lock "${pytest_venv}/.cmake-setup.lock")
    file(LOCK "${pytest_setup_lock}" TIMEOUT 120)

    if(NOT EXISTS "${pytest_python}")
        find_package(Python 3 REQUIRED COMPONENTS Interpreter)
        message(STATUS "Creating pytest virtual environment")
        execute_process(
            COMMAND "${Python_EXECUTABLE}" -m venv "${pytest_venv}"
            COMMAND_ERROR_IS_FATAL ANY
        )
    endif()

    execute_process(
        COMMAND "${pytest_python}" -c "import pytest"
        RESULT_VARIABLE pytest_import_result
        OUTPUT_QUIET
        ERROR_QUIET
    )

    if(NOT "${pytest_import_result}" STREQUAL "0")
        message(STATUS "Installing pytest")
        execute_process(
            COMMAND "${pytest_python}" -m ensurepip
            COMMAND_ERROR_IS_FATAL ANY
        )
        execute_process(
            COMMAND "${pytest_python}" -m pip install pytest
            COMMAND_ERROR_IS_FATAL ANY
        )
    endif()

    file(LOCK "${pytest_setup_lock}" RELEASE)

    add_test(
        NAME devcaddy.cli
        COMMAND "${Python3_EXECUTABLE}" -m pytest -q
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_cli.py"
    )
    set_tests_properties(devcaddy.cli PROPERTIES
        ENVIRONMENT "DEVCADDY_EXE=$<TARGET_FILE:DevCaddy>;DEVCADDY_VERSION=${PROJECT_VERSION}"    
    )
endif()