add_library(serialization STATIC
    binary_stream.cpp
    kv_binary.cpp
    kv_binary_output.cpp
    kv_binary_input.cpp
    crypto_types.cpp
    transaction_serialize.cpp
    transaction_extra.cpp
)

target_include_directories(serialization PUBLIC .)

target_link_libraries(serialization
    PUBLIC common
    PUBLIC crypto
)