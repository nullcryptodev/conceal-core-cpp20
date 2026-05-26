cmake_minimum_required(VERSION 3.21)
project(conceal-network VERSION 2.0.0 LANGUAGES CXX)

# C++20 required
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Build options
option(BUILD_TESTS "Build test suite" ON)
option(BUILD_DAEMON "Build full node daemon" ON)
option(BUILD_WALLET_RPC "Build wallet RPC server" ON)
option(BUILD_WALLET_CLI "Build CLI wallet" OFF)
option(ENABLE_SANITIZERS "Enable address/UB sanitizers" OFF)

# Include CMake modules
list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")
include(Dependencies)
include(CompilerSettings)

# Library targets
add_subdirectory(src/common)
add_subdirectory(src/crypto)
add_subdirectory(src/serialization)
add_subdirectory(src/storage)
add_subdirectory(src/consensus)
add_subdirectory(src/mempool)
add_subdirectory(src/p2p)
add_subdirectory(src/wallet)
add_subdirectory(src/wallet-rpc)

# Executable targets
if(BUILD_DAEMON)
    add_subdirectory(src/daemon)
endif()
if(BUILD_WALLET_CLI)
    add_subdirectory(src/wallet-cli)
endif()

# Tests
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()