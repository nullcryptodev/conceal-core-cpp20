add_executable(live_handshake_test
    handshake_test.cpp
)
target_include_directories(live_handshake_test PRIVATE ${CMAKE_SOURCE_DIR}/src/p2p)
target_include_directories(live_handshake_test PRIVATE ${CMAKE_SOURCE_DIR}/src/common)
target_include_directories(live_handshake_test PRIVATE ${CMAKE_SOURCE_DIR}/src/crypto)
target_include_directories(live_handshake_test PRIVATE ${CMAKE_SOURCE_DIR}/src/serialization)
target_link_libraries(live_handshake_test PRIVATE p2p common crypto serialization Catch2::Catch2WithMain)

add_executable(live_chain_sync_test
    chain_sync_test.cpp
)
target_include_directories(live_chain_sync_test PRIVATE ${CMAKE_SOURCE_DIR}/src/p2p)
target_include_directories(live_chain_sync_test PRIVATE ${CMAKE_SOURCE_DIR}/src/common)
target_include_directories(live_chain_sync_test PRIVATE ${CMAKE_SOURCE_DIR}/src/crypto)
target_include_directories(live_chain_sync_test PRIVATE ${CMAKE_SOURCE_DIR}/src/serialization)
target_include_directories(live_chain_sync_test PRIVATE ${CMAKE_SOURCE_DIR}/src/storage)
target_include_directories(live_chain_sync_test PRIVATE ${CMAKE_SOURCE_DIR}/src/consensus)
target_include_directories(live_chain_sync_test PRIVATE ${CMAKE_SOURCE_DIR}/src/mempool)
target_link_libraries(live_chain_sync_test PRIVATE p2p common crypto serialization storage consensus mempool Catch2::Catch2WithMain)