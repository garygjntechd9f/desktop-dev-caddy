include(FetchContent)

FetchContent_Declare(nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.12.0
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(nlohmann_json)

add_library(DevCaddyCore STATIC
    uuid/uuid.h
    uuid/uuid.cpp
    json/json.h
    json/json.cpp
)

add_library(DevCaddy::Core ALIAS DevCaddyCore)

target_compile_features(DevCaddyCore PUBLIC cxx_std_17)

set_target_properties(DevCaddyCore PROPERTIES
    CXX_EXTENSIONS OFF
)

target_include_directories(DevCaddyCore PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
)

target_link_libraries(DevCaddyCore PRIVATE nlohmann_json::nlohmann_json)
