add_library(samp-cj-shared STATIC
    src/protocol/Protocol.cpp
    src/character/CharacterAppearance.cpp
    src/character/BodyState.cpp
)
target_include_directories(samp-cj-shared PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(samp-cj-shared PUBLIC cxx_std_17)
