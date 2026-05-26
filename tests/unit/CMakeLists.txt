include(Catch)

add_executable(common_tests
    hex_test.cpp
    base58_test.cpp
    varint_test.cpp
    result_test.cpp
)
target_include_directories(common_tests PRIVATE ${CMAKE_SOURCE_DIR}/src/common)
target_link_libraries(common_tests PRIVATE common Catch2::Catch2WithMain)
catch_discover_tests(common_tests)

add_executable(crypto_tests
    crypto/hash_test.cpp
    crypto/ed25519_test.cpp
    crypto/scalar_test.cpp
)
target_include_directories(crypto_tests PRIVATE ${CMAKE_SOURCE_DIR}/src/crypto)
target_link_libraries(crypto_tests PRIVATE crypto Catch2::Catch2WithMain)
catch_discover_tests(crypto_tests)

add_executable(serialization_tests
    serialization/transaction_test.cpp
)
target_include_directories(serialization_tests PRIVATE ${CMAKE_SOURCE_DIR}/src/serialization)
target_include_directories(serialization_tests PRIVATE ${CMAKE_SOURCE_DIR}/src/common)
target_include_directories(serialization_tests PRIVATE ${CMAKE_SOURCE_DIR}/src/p2p)
target_link_libraries(serialization_tests PRIVATE serialization p2p Catch2::Catch2WithMain)
catch_discover_tests(serialization_tests)

add_executable(consensus_tests
    consensus/difficulty_test.cpp
)
target_include_directories(consensus_tests PRIVATE ${CMAKE_SOURCE_DIR}/src/consensus)
target_link_libraries(consensus_tests PRIVATE consensus Catch2::Catch2WithMain)
catch_discover_tests(consensus_tests)