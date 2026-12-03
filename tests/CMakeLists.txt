
add_executable(serialization_test
    SerializationTest.cpp
)
target_include_directories(serialization_test PRIVATE
    ${PROJECT_SOURCE_DIR}/shared/include
)
target_compile_features(serialization_test PRIVATE cxx_std_17)
set_target_properties(serialization_test PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tests"
)
add_test(NAME serialization_test COMMAND serialization_test)


add_executable(player_state_manager_test
    PlayerStateManagerTest.cpp
)
target_include_directories(player_state_manager_test PRIVATE
    ${PROJECT_SOURCE_DIR}/shared/include
)
target_compile_features(player_state_manager_test PRIVATE cxx_std_17)
set_target_properties(player_state_manager_test PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tests"
)
add_test(NAME player_state_manager_test COMMAND player_state_manager_test)


add_executable(player_state_synchronizer_test
    PlayerStateSynchronizerTest.cpp
)
target_include_directories(player_state_synchronizer_test PRIVATE
    ${PROJECT_SOURCE_DIR}/shared/include
)
target_compile_features(player_state_synchronizer_test PRIVATE cxx_std_17)
set_target_properties(player_state_synchronizer_test PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tests"
)
add_test(NAME player_state_synchronizer_test COMMAND player_state_synchronizer_test)


add_executable(delta_serialization_test
    DeltaSerializationTest.cpp
)
target_include_directories(delta_serialization_test PRIVATE
    ${PROJECT_SOURCE_DIR}/shared/include
)
target_compile_features(delta_serialization_test PRIVATE cxx_std_17)
set_target_properties(delta_serialization_test PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tests"
)
add_test(NAME delta_serialization_test COMMAND delta_serialization_test)


add_executable(revision_tracker_test
    RevisionTrackerTest.cpp
)
target_include_directories(revision_tracker_test PRIVATE
    ${PROJECT_SOURCE_DIR}/shared/include
)
target_compile_features(revision_tracker_test PRIVATE cxx_std_17)
set_target_properties(revision_tracker_test PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tests"
)
add_test(NAME revision_tracker_test COMMAND revision_tracker_test)


add_executable(client_player_state_manager_test
    ClientPlayerStateManagerTest.cpp
)
target_include_directories(client_player_state_manager_test PRIVATE
    ${PROJECT_SOURCE_DIR}/shared/include
)
target_compile_features(client_player_state_manager_test PRIVATE cxx_std_17)
set_target_properties(client_player_state_manager_test PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tests"
)
add_test(NAME client_player_state_manager_test COMMAND client_player_state_manager_test)


add_executable(client_ped_applier_test
    ClientPedApplierTest.cpp
    ${PROJECT_SOURCE_DIR}/shared/src/client/ClientPedApplier.cpp
)
target_include_directories(client_ped_applier_test PRIVATE
    ${PROJECT_SOURCE_DIR}/shared/include
)
target_compile_features(client_ped_applier_test PRIVATE cxx_std_17)
set_target_properties(client_ped_applier_test PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tests"
)
add_test(NAME client_ped_applier_test COMMAND client_ped_applier_test)

add_executable(client_capability_test
    ClientCapabilityTest.cpp
)
target_include_directories(client_capability_test PRIVATE
    ${PROJECT_SOURCE_DIR}/shared/include
)
target_compile_features(client_capability_test PRIVATE cxx_std_17)
set_target_properties(client_capability_test PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tests"
)
add_test(NAME client_capability_test COMMAND client_capability_test)

add_executable(envelope_test
    EnvelopeTest.cpp
)
target_include_directories(envelope_test PRIVATE
    ${PROJECT_SOURCE_DIR}/shared/include
)
target_compile_features(envelope_test PRIVATE cxx_std_17)
set_target_properties(envelope_test PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tests"
)
add_test(NAME envelope_test COMMAND envelope_test)
