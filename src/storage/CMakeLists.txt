add_library(storage STATIC
    database.cpp
    block_store.cpp
    pool_store.cpp
)

target_include_directories(storage PUBLIC .
    ${CMAKE_SOURCE_DIR}/external/mdbx
)

# Treat mdbx as a system header to suppress its warnings
target_include_directories(storage SYSTEM PUBLIC
    ${CMAKE_SOURCE_DIR}/external/mdbx
)

target_link_libraries(storage
    PUBLIC common
    PUBLIC crypto
    PUBLIC serialization
    PUBLIC mdbx-static
)