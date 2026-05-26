add_library(common STATIC
    hex.cpp
    base58.cpp
    varint.cpp
    config.cpp
)

target_include_directories(common PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)

target_link_libraries(common
    PUBLIC nlohmann_json::nlohmann_json
    PUBLIC spdlog::spdlog
)