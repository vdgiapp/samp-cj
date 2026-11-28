if(WIN32 AND MINGW)
    message(FATAL_ERROR "Windows open.mp components require MSVC because the component API uses the MSVC C++ ABI")
endif()

if(NOT TARGET OMP-SDK)
    set(OMP_SDK "" CACHE PATH "Path to the open.mp SDK source directory")
    if(NOT OMP_SDK)
        message(FATAL_ERROR "Set -DOMP_SDK=/path/to/open.mp-sdk")
    endif()
    if(NOT EXISTS "${OMP_SDK}/CMakeLists.txt")
        message(FATAL_ERROR "OMP_SDK does not contain CMakeLists.txt: ${OMP_SDK}")
    endif()
    if(NOT DEFINED CMAKE_POLICY_VERSION_MINIMUM)
        set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
    endif()
    add_subdirectory("${OMP_SDK}" "${CMAKE_BINARY_DIR}/open.mp-sdk" EXCLUDE_FROM_ALL)
endif()

add_library(samp-cj-omp MODULE src/OmpEntry.cpp)
target_include_directories(samp-cj-omp PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(samp-cj-omp PRIVATE samp-cj-shared OMP-SDK)
set_target_properties(samp-cj-omp PROPERTIES
    PREFIX ""
    OUTPUT_NAME "samp-cj-omp"
    LIBRARY_OUTPUT_DIRECTORY "${SAMP_CJ_ARTIFACT_ROOT}/omp/${SAMP_CJ_PLATFORM}-${SAMP_CJ_ARCH}"
    RUNTIME_OUTPUT_DIRECTORY "${SAMP_CJ_ARTIFACT_ROOT}/omp/${SAMP_CJ_PLATFORM}-${SAMP_CJ_ARCH}"
)
