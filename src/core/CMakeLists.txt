include(FetchContent)

FetchContent_Declare(nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.12.0
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(nlohmann_json)
find_package(OpenSSL 3.0 REQUIRED COMPONENTS Crypto)

add_library(DevCaddyCore STATIC
    uuid/uuid.h
    uuid/uuid.cpp
    json/json.h
    json/json.cpp
    cmd/cmd_def_reg.cpp
    cmd/cmd_config_parser.cpp
    md5/md5.cpp
)

target_compile_features(DevCaddyCore PUBLIC cxx_std_17)

set_target_properties(DevCaddyCore PROPERTIES
    CXX_EXTENSIONS OFF
)

target_include_directories(DevCaddyCore PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
)

target_link_libraries(DevCaddyCore PRIVATE
    nlohmann_json::nlohmann_json
    OpenSSL::Crypto
)

add_library(DevCaddyCoreAutoInit INTERFACE)

target_link_libraries(DevCaddyCoreAutoInit INTERFACE
    "$<LINK_LIBRARY:WHOLE_ARCHIVE,DevCaddyCore>"
)

add_library(DevCaddy::Core ALIAS DevCaddyCoreAutoInit)
