add_executable(serialization_test
    SerializationTest.cpp
)

target_include_directories(serialization_test PRIVATE
    ${PROJECT_SOURCE_DIR}/shared/include
)

target_compile_features(serialization_test PRIVATE
    cxx_std_17
)

set_target_properties(serialization_test PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tests"
)