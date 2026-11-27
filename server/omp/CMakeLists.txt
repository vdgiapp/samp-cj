add_library(samp-cj-omp MODULE src/OmpEntry.cpp)
target_link_libraries(samp-cj-omp PRIVATE samp-cj-shared)
set_target_properties(samp-cj-omp PROPERTIES
    PREFIX ""
    OUTPUT_NAME "samp-cj-omp"
    LIBRARY_OUTPUT_DIRECTORY "${SAMP_CJ_ARTIFACT_ROOT}/omp/${SAMP_CJ_PLATFORM}-${SAMP_CJ_ARCH}"
    RUNTIME_OUTPUT_DIRECTORY "${SAMP_CJ_ARTIFACT_ROOT}/omp/${SAMP_CJ_PLATFORM}-${SAMP_CJ_ARCH}"
)
