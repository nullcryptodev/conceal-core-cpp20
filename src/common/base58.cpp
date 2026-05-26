#include "base58.h"
#include <algorithm>
#include <stdexcept>

namespace common
{

  auto Base58::encode(std::span<const uint8_t> data) -> std::string
  {
    // Count leading zeros
    size_t leading_zeros = 0;
    while (leading_zeros < data.size() && data[leading_zeros] == 0)
    {
      ++leading_zeros;
    }

    if (leading_zeros == data.size())
    {
      // All zeros — return string of '1's
      return std::string(leading_zeros, '1');
    }

    // Allocate enough space for the result (log(256)/log(58) ≈ 1.38)
    std::vector<uint8_t> encoded((data.size() - leading_zeros) * 138 / 100 + 1, 0);
    size_t output_size = 0;

    for (size_t i = leading_zeros; i < data.size(); ++i)
    {
      uint32_t carry = data[i];
      for (size_t j = 0; j <= output_size; ++j)
      {
        carry += static_cast<uint32_t>(encoded[j]) * 256;
        encoded[j] = static_cast<uint8_t>(carry % 58);
        carry /= 58;
      }
      while (carry > 0)
      {
        if (output_size + 1 >= encoded.size())
        {
          encoded.resize(encoded.size() + 1);
        }
        ++output_size;
        encoded[output_size] = static_cast<uint8_t>(carry % 58);
        carry /= 58;
      }
    }

    // Build the result string: leading '1's + encoded data in reverse
    std::string result(leading_zeros, '1');
    for (size_t i = output_size + 1; i > 0; --i)
    {
      result += kAlphabet[encoded[i - 1]];
    }

    return result;
  }

  auto Base58::decode(std::string_view encoded) -> std::vector<uint8_t>
  {
    // Count leading '1's (represent leading zero bytes)
    size_t leading_ones = 0;
    while (leading_ones < encoded.size() && encoded[leading_ones] == '1')
    {
      ++leading_ones;
    }

    if (leading_ones == encoded.size())
    {
      return std::vector<uint8_t>(leading_ones, 0);
    }

    std::vector<uint8_t> decoded(encoded.size() * 138 / 100 + 1, 0);
    size_t output_size = 0;

    for (size_t i = leading_ones; i < encoded.size(); ++i)
    {
      auto pos = kAlphabet.find(encoded[i]);
      if (pos == std::string_view::npos)
      {
        throw std::invalid_argument("Invalid Base58 character");
      }

      uint32_t carry = static_cast<uint32_t>(pos);
      for (size_t j = 0; j <= output_size; ++j)
      {
        carry += static_cast<uint32_t>(decoded[j]) * 58;
        decoded[j] = static_cast<uint8_t>(carry % 256);
        carry /= 256;
      }
      while (carry > 0)
      {
        if (output_size + 1 >= decoded.size())
        {
          decoded.resize(decoded.size() + 1);
        }
        ++output_size;
        decoded[output_size] = static_cast<uint8_t>(carry % 256);
        carry /= 256;
      }
    }

    // Build result: leading zeros + reversed decoded data (skip trailing zeros)
    std::vector<uint8_t> result(leading_ones, 0);
    // Find the last non-zero position
    while (output_size > 0 && decoded[output_size] == 0)
    {
      --output_size;
    }
    for (size_t i = output_size + 1; i > 0; --i)
    {
      result.push_back(decoded[i - 1]);
    }

    return result;
  }

} // namespace common