cmake_minimum_required(VERSION 3.28)

if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
    include(cmake/SetupVcpkg.cmake)
endif()

project(DevCaddy
    VERSION 0.1.0
    DESCRIPTION "A desktop toolkit for developers"
    LANGUAGES CXX)

option(DEVCADDY_BUILD_APP "Build DevCaddy application" ON)

add_subdirectory(src/core)

if(DEVCADDY_BUILD_APP)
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

    target_compile_features(DevCaddy PRIVATE cxx_std_17)

    set_target_properties(DevCaddy PROPERTIES
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
    )

    target_link_libraries(DevCaddy PRIVATE
        DevCaddy::Core
        CLI11::CLI11
        imgui
        SDL3::SDL3
        OpenGL::GL
    )

    target_compile_definitions(DevCaddy PRIVATE DEV_CADDY_VERSION="${PROJECT_VERSION}")

    install(TARGETS DevCaddy
        RUNTIME DESTINATION bin
    )
endif()

include(CTest)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
