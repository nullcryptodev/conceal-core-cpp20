add_library(consensus STATIC
    difficulty.cpp
    block_validator.cpp
    tx_validator.cpp
    checkpoint.cpp
)

target_include_directories(consensus PUBLIC .)

target_link_libraries(consensus
    PUBLIC common
    PUBLIC crypto
    PUBLIC serialization
    PUBLIC storage
)