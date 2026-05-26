#pragma once

#include <string>
#include <vector>
#include <span>
#include <cstdint>

namespace common
{

  class Base58
  {
  public:
    static constexpr std::string_view kAlphabet =
        "123456789ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz";

    [[nodiscard]] static auto encode(std::span<const uint8_t> data) -> std::string;
    [[nodiscard]] static auto decode(std::string_view encoded) -> std::vector<uint8_t>;
  };

} // namespace common