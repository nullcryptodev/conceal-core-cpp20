add_library(daemon-lib STATIC
    daemon_config.cpp
    daemon.cpp
    rpc_handler.cpp
)

target_include_directories(daemon-lib PUBLIC .
    ${CMAKE_SOURCE_DIR}/external/cpp-httplib
)

target_link_libraries(daemon-lib
    PUBLIC storage
    PUBLIC consensus
    PUBLIC mempool
    PUBLIC p2p
    PUBLIC spdlog
)

add_executable(conceald
    main.cpp
)

target_include_directories(conceald PRIVATE ${CMAKE_SOURCE_DIR}/external/cpp-httplib)

target_link_libraries(conceald
    PRIVATE daemon-lib
)