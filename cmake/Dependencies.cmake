include(FetchContent)

# spdlog - Fast C++ logging
FetchContent_Declare(
    spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog.git
    GIT_TAG v1.13.0
    SOURCE_DIR ${CMAKE_SOURCE_DIR}/external/spdlog
)
FetchContent_MakeAvailable(spdlog)

# nlohmann/json - JSON for modern C++
FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
    SOURCE_DIR ${CMAKE_SOURCE_DIR}/external/nlohmann_json
)
FetchContent_MakeAvailable(nlohmann_json)

# libsodium - Modern crypto library
FetchContent_Declare(
    libsodium
    GIT_REPOSITORY https://github.com/jedisct1/libsodium.git
    GIT_TAG 1.0.19
    SOURCE_DIR ${CMAKE_SOURCE_DIR}/external/libsodium
)
FetchContent_MakeAvailable(libsodium)

# libmdbx - Embedded key-value store
FetchContent_Declare(
    mdbx
    GIT_REPOSITORY https://gitflic.ru/project/erthink/libmdbx.git
    GIT_TAG v0.12.10
    SOURCE_DIR ${CMAKE_SOURCE_DIR}/external/mdbx
)
FetchContent_MakeAvailable(mdbx)

# cpp-httplib - Header-only HTTP server
FetchContent_Declare(
    cpp-httplib
    GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
    GIT_TAG v0.16.0
    SOURCE_DIR ${CMAKE_SOURCE_DIR}/external/cpp-httplib
)
FetchContent_MakeAvailable(cpp-httplib)

# Catch2 - Test framework
FetchContent_Declare(
    catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.6.0
    SOURCE_DIR ${CMAKE_SOURCE_DIR}/external/catch2
)
FetchContent_MakeAvailable(catch2)