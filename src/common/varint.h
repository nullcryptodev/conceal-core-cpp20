#pragma once

#include <cstdint>
#include <span>
#include <vector>
#include <optional>

namespace common
{

  class Varint
  {
  public:
    [[nodiscard]] static auto encode(uint64_t value) -> std::vector<uint8_t>;
    [[nodiscard]] static auto decode(std::span<const uint8_t> data)
        -> std::optional<std::pair<uint64_t, size_t>>;
    [[nodiscard]] static auto encoded_size(uint64_t value) -> size_t;
  };

} // namespace common