# Keep a shared checkout for Debug and Release. Respect an explicit toolchain.
set(vcpkg_dir "${CMAKE_SOURCE_DIR}/out/vcpkg")
cmake_path(IS_PREFIX vcpkg_dir "${CMAKE_TOOLCHAIN_FILE}" NORMALIZE managed_toolchain)
if(CMAKE_TOOLCHAIN_FILE AND NOT managed_toolchain)
    return()
endif()

file(READ "${CMAKE_SOURCE_DIR}/vcpkg.json" manifest)
string(JSON baseline GET "${manifest}" builtin-baseline)
string(LENGTH "${baseline}" baseline_length)
if(NOT baseline_length EQUAL 40 OR NOT baseline MATCHES "^[0-9a-f]+$")
    message(FATAL_ERROR "vcpkg.json: builtin-baseline must be a full Git commit ID")
endif()
string(SUBSTRING "${baseline}" 0 12 revision)
set(vcpkg_root "${vcpkg_dir}/${revision}")
set(vcpkg_toolchain "${vcpkg_root}/scripts/buildsystems/vcpkg.cmake")

file(MAKE_DIRECTORY "${vcpkg_dir}")
file(LOCK "${vcpkg_dir}/setup.lock" TIMEOUT 180)
if(NOT EXISTS "${vcpkg_toolchain}")
    find_package(Git REQUIRED)
    execute_process(
        COMMAND "${GIT_EXECUTABLE}" init --quiet "${vcpkg_root}"
        COMMAND_ERROR_IS_FATAL ANY
    )
    foreach(attempt RANGE 1 3)
        message(STATUS "Fetching vcpkg at ${revision} (attempt ${attempt}/3)")
        execute_process(
            COMMAND "${GIT_EXECUTABLE}" -C "${vcpkg_root}" fetch --depth=1 --no-tags
                    https://github.com/microsoft/vcpkg.git "${baseline}"
            RESULT_VARIABLE fetch_result
        )
        if(fetch_result EQUAL 0)
            break()
        endif()
    endforeach()
    if(NOT fetch_result EQUAL 0)
        message(FATAL_ERROR "Failed to fetch vcpkg. Check your GitHub connection and retry CMake configuration.")
    endif()
    execute_process(
        COMMAND "${GIT_EXECUTABLE}" -C "${vcpkg_root}" checkout --quiet --detach "${baseline}"
        COMMAND_ERROR_IS_FATAL ANY
    )
endif()

# Download to a temporary file and verify it before making it executable.
# Keep the release in sync with scripts/vcpkg-tool-metadata.txt in the baseline.
if(CMAKE_HOST_WIN32)
    if(NOT EXISTS "${vcpkg_root}/vcpkg.exe")
        message(STATUS "Downloading vcpkg.exe")
        file(DOWNLOAD
            "https://github.com/microsoft/vcpkg-tool/releases/download/2026-11-30/vcpkg.exe"
            "${vcpkg_root}/vcpkg.exe.part"
            EXPECTED_HASH SHA256=7c4019759e715731e068fe689b91e3c95c0dd2d3e64da80300c0e90cc3ca565b
            TLS_VERIFY ON
        )
        file(TOUCH "${vcpkg_root}/vcpkg.disable-metrics")
        file(RENAME "${vcpkg_root}/vcpkg.exe.part" "${vcpkg_root}/vcpkg.exe")
    endif()
else()
    set(VCPKG_BOOTSTRAP_OPTIONS "-disableMetrics" CACHE STRING "Options for vcpkg bootstrap")
endif()
file(LOCK "${vcpkg_dir}/setup.lock" RELEASE)

# The vcpkg toolchain installs the manifest at project().
set(CMAKE_TOOLCHAIN_FILE "${vcpkg_toolchain}" CACHE FILEPATH "CMake toolchain file" FORCE)
