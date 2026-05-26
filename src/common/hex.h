#pragma once

#include <string>
#include <vector>
#include <span>
#include <cstdint>
#include <optional>

namespace common
{

  class Hex
  {
  public:
    [[nodiscard]] static auto encode(std::span<const uint8_t> bytes) -> std::string;
    [[nodiscard]] static auto decode(std::string_view hex) -> std::optional<std::vector<uint8_t>>;
    [[nodiscard]] static auto is_valid(std::string_view hex) -> bool;
  };

} // namespace common