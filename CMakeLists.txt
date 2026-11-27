cmake_minimum_required(VERSION 3.21)
project(samp_cj VERSION 0.2.0 LANGUAGES CXX)

option(SAMP_CJ_BUILD_LEGACY "Build legacy SA-MP plugin" ON)
option(SAMP_CJ_BUILD_OMP "Build open.mp component" ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT SAMP_CJ_BUILD_LEGACY AND NOT SAMP_CJ_BUILD_OMP)
    message(FATAL_ERROR "Enable at least one server adapter.")
endif()

if(CMAKE_SIZEOF_VOID_P EQUAL 4)
    set(SAMP_CJ_ARCH x86)
elseif(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(SAMP_CJ_ARCH x64)
else()
    message(FATAL_ERROR "Unsupported pointer size: ${CMAKE_SIZEOF_VOID_P}")
endif()

if(WIN32)
    set(SAMP_CJ_PLATFORM windows)
elseif(UNIX)
    set(SAMP_CJ_PLATFORM linux)
else()
    message(FATAL_ERROR "Unsupported server platform: ${CMAKE_SYSTEM_NAME}")
endif()

set(SAMP_CJ_ARTIFACT_ROOT "${CMAKE_SOURCE_DIR}/build/artifacts")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${SAMP_CJ_ARTIFACT_ROOT}")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${SAMP_CJ_ARTIFACT_ROOT}")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${SAMP_CJ_ARTIFACT_ROOT}")

add_subdirectory(shared)

if(SAMP_CJ_BUILD_LEGACY)
    add_subdirectory(server/legacy)
endif()
if(SAMP_CJ_BUILD_OMP)
    add_subdirectory(server/omp)
endif()

message(STATUS "samp-cj server target: ${SAMP_CJ_PLATFORM}-${SAMP_CJ_ARCH}")

# Tests

option(SAMP_CJ_BUILD_TESTS "Build serialization tests" OFF)
if(SAMP_CJ_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
    add_test(
        NAME serialization_test
        COMMAND serialization_test
    )
endif()