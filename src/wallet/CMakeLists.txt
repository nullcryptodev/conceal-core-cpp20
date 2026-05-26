add_library(wallet STATIC
    account.cpp
    key_derivation.cpp
    output_scanner.cpp
    output_selector.cpp
    tx_builder.cpp
    syncer.cpp
)

target_include_directories(wallet PUBLIC .)

target_link_libraries(wallet
    PUBLIC common
    PUBLIC crypto
    PUBLIC serialization
    PUBLIC consensus
    PUBLIC storage
    PUBLIC mempool
)