add_library(DevCaddyCore STATIC
    uuid/uuid.h
    uuid/uuid.cpp
)

add_library(DevCaddy::Core ALIAS DevCaddyCore)

target_compile_features(DevCaddyCore PUBLIC cxx_std_17)

set_target_properties(DevCaddyCore PROPERTIES
    CXX_EXTENSIONS OFF
)

target_include_directories(DevCaddyCore PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
)