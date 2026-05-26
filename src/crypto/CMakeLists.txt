add_library(crypto STATIC
    types.cpp
    hash.cpp
    ed25519/types.cpp
    ed25519/key_pair.cpp
    ed25519/scalar.cpp
    ed25519/ge_ops.cpp
    ed25519/ge_precomp.cpp
    pow/keccak.cpp
    pow/aux_hashes.cpp
    pow/cn_verifier.cpp
    pow/cn_impl.cpp
)

target_include_directories(crypto PUBLIC .)

target_link_libraries(crypto
    PUBLIC common
)

# aux_hashes.cpp is a direct port of legacy C code with intentional
# old-style casts and complex macros. Compile it with relaxed warnings.
set_source_files_properties(
    pow/aux_hashes.cpp
    PROPERTIES COMPILE_FLAGS "-Wno-error -Wno-old-style-cast"
)