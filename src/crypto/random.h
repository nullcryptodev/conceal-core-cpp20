#pragma once

#include <cstdint>
#include <vector>
#include <fstream>
#include <random>

namespace crypto
{

  inline auto get_random_bytes(size_t count) -> std::vector<uint8_t>
  {
    std::vector<uint8_t> data(count);
    // Try /dev/urandom first
    std::ifstream urandom("/dev/urandom", std::ios::binary);
    if (urandom)
    {
      urandom.read(reinterpret_cast<char *>(data.data()), static_cast<std::streamsize>(count));
      if (static_cast<size_t>(urandom.gcount()) == count)
        return data;
    }
    // Fallback to std::random_device
    std::random_device rd;
    std::uniform_int_distribution<uint16_t> dist(0, 255);
    for (size_t i = 0; i < count; ++i)
    {
      data[i] = static_cast<uint8_t>(dist(rd));
    }
    return data;
  }

  template <typename T>
  auto rand() -> T
  {
    auto bytes = get_random_bytes(sizeof(T));
    T value;
    std::copy(bytes.begin(), bytes.end(), reinterpret_cast<uint8_t *>(&value));
    return value;
  }

  inline auto rand_bytes(size_t count) -> std::vector<uint8_t>
  {
    return get_random_bytes(count);
  }

} // namespace crypto