add_library(p2p STATIC
    message.cpp
    framing.cpp
    peer_manager.cpp
    node.cpp
    sync_client.cpp
)

target_include_directories(p2p PUBLIC .)

target_link_libraries(p2p
    PUBLIC common
    PUBLIC crypto
    PUBLIC serialization
    PUBLIC consensus
    PUBLIC mempool
    PUBLIC storage
)