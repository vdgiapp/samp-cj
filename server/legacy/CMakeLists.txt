if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "Legacy SA-MP server plugins require a 32-bit target")
endif()

add_library(samp-cj-legacy MODULE src/LegacyEntry.cpp)
target_link_libraries(samp-cj-legacy PRIVATE samp-cj-shared)
if(MINGW)
    target_link_options(samp-cj-legacy PRIVATE -static-libgcc -static-libstdc++ -static -Wl,--kill-at)
endif()
set_target_properties(samp-cj-legacy PROPERTIES
    PREFIX ""
    OUTPUT_NAME "samp-cj-legacy"
    LIBRARY_OUTPUT_DIRECTORY "${SAMP_CJ_ARTIFACT_ROOT}/legacy/${SAMP_CJ_PLATFORM}-${SAMP_CJ_ARCH}"
    RUNTIME_OUTPUT_DIRECTORY "${SAMP_CJ_ARTIFACT_ROOT}/legacy/${SAMP_CJ_PLATFORM}-${SAMP_CJ_ARCH}"
)
