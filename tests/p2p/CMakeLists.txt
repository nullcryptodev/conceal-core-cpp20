add_executable(p2p_tests
    message_serialize_test.cpp
    framing_test.cpp
    handshake_test.cpp
    sync_sequence_test.cpp
    integration_test.cpp
)
target_include_directories(p2p_tests PRIVATE ${CMAKE_SOURCE_DIR}/src/p2p)
target_include_directories(p2p_tests PRIVATE ${CMAKE_SOURCE_DIR}/src/common)
target_include_directories(p2p_tests PRIVATE ${CMAKE_SOURCE_DIR}/src/crypto)
target_include_directories(p2p_tests PRIVATE ${CMAKE_SOURCE_DIR}/src/serialization)
target_link_libraries(p2p_tests PRIVATE p2p common crypto serialization Catch2::Catch2WithMain)
catch_discover_tests(p2p_tests)