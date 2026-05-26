#include "hex.h"

namespace common
{

  static constexpr char kHexChars[] = "0123456789abcdef";

  auto Hex::encode(std::span<const uint8_t> bytes) -> std::string
  {
    std::string result;
    result.reserve(bytes.size() * 2);

    for (auto byte : bytes)
    {
      result.push_back(kHexChars[byte >> 4]);
      result.push_back(kHexChars[byte & 0x0F]);
    }

    return result;
  }

  auto Hex::decode(std::string_view hex) -> std::optional<std::vector<uint8_t>>
  {
    if (hex.size() % 2 != 0)
    {
      return std::nullopt;
    }

    std::vector<uint8_t> result;
    result.reserve(hex.size() / 2);

    for (size_t i = 0; i < hex.size(); i += 2)
    {
      auto char_to_nibble = [](char c) -> std::optional<uint8_t>
      {
        if (c >= '0' && c <= '9')
          return c - '0';
        if (c >= 'a' && c <= 'f')
          return c - 'a' + 10;
        if (c >= 'A' && c <= 'F')
          return c - 'A' + 10;
        return std::nullopt;
      };

      auto high = char_to_nibble(hex[i]);
      auto low = char_to_nibble(hex[i + 1]);

      if (!high || !low)
      {
        return std::nullopt;
      }

      result.push_back(static_cast<uint8_t>((*high << 4) | *low));
    }

    return result;
  }

  auto Hex::is_valid(std::string_view hex) -> bool
  {
    if (hex.size() % 2 != 0)
      return false;

    for (char c : hex)
    {
      bool valid = (c >= '0' && c <= '9') ||
                   (c >= 'a' && c <= 'f') ||
                   (c >= 'A' && c <= 'F');
      if (!valid)
        return false;
    }

    return true;
  }

} // namespace common