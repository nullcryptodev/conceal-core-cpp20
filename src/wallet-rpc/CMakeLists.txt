add_library(wallet-rpc-lib STATIC
    state_manager.cpp
    daemon_client.cpp
    sync_manager.cpp
    wallet_manager.cpp
    multi_wallet_manager.cpp
    rpc_server.cpp
)

target_include_directories(wallet-rpc-lib PUBLIC .
    ${CMAKE_SOURCE_DIR}/external/cpp-httplib
)

target_link_libraries(wallet-rpc-lib
    PUBLIC wallet
    PUBLIC common
    PUBLIC crypto
    PUBLIC serialization
    PUBLIC spdlog
)

add_executable(wallet-rpc
    main.cpp
)

target_link_libraries(wallet-rpc
    PRIVATE wallet-rpc-lib
)