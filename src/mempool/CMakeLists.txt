add_library(mempool STATIC
    tx_pool.cpp
    orphan_pool.cpp
    fee_order.cpp
)

target_include_directories(mempool PUBLIC .)

target_link_libraries(mempool
    PUBLIC common
    PUBLIC crypto
    PUBLIC serialization
    PUBLIC consensus
)