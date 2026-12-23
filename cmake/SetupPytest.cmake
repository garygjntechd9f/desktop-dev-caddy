set(pytest_venv "${PROJECT_SOURCE_DIR}/out/pytest-venv" CACHE PATH "Virtual environment for CLI tests")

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