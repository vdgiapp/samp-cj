add_library(samp-cj-shared STATIC
    src/protocol/Protocol.cpp
    src/character/CharacterAppearance.cpp
    src/character/BodyState.cpp
)
target_include_directories(samp-cj-shared PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(samp-cj-shared PUBLIC cxx_std_17)
set_target_properties(samp-cj-shared PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY "${SAMP_CJ_ARTIFACT_ROOT}/shared/${SAMP_CJ_PLATFORM}-${SAMP_CJ_ARCH}")
