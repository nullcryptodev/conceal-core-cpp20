#include "varint.h"

namespace common
{

  auto Varint::encode(uint64_t value) -> std::vector<uint8_t>
  {
    std::vector<uint8_t> result;
    result.reserve(encoded_size(value));

    while (value >= 0x80)
    {
      result.push_back(static_cast<uint8_t>((value & 0x7F) | 0x80));
      value >>= 7;
    }
    result.push_back(static_cast<uint8_t>(value));

    return result;
  }

  auto Varint::decode(std::span<const uint8_t> data)
      -> std::optional<std::pair<uint64_t, size_t>>
  {
    uint64_t result = 0;
    size_t shift = 0;
    size_t bytes_read = 0;

    for (auto byte : data)
    {
      ++bytes_read;

      if (bytes_read > 10)
      {
        return std::nullopt;
      }

      result |= static_cast<uint64_t>(byte & 0x7F) << shift;

      if ((byte & 0x80) == 0)
      {
        return std::make_pair(result, bytes_read);
      }

      shift += 7;
    }

    return std::nullopt;
  }

  auto Varint::encoded_size(uint64_t value) -> size_t
  {
    size_t size = 0;
    while (value >= 0x80)
    {
      ++size;
      value >>= 7;
    }
    return size + 1;
  }

} // namespace common