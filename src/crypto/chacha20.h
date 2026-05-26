#pragma once

#include <cstdint>
#include <cstddef>
#include <cstring>

namespace crypto
{

  // Minimal ChaCha20 for encrypted messages in transaction extra.
  // Uses a simple software implementation to avoid libsodium dependency.

  inline void chacha20_block(const uint32_t *key, const uint32_t *nonce,
                             uint32_t counter, uint8_t *output)
  {
    // Quarter round macro
    auto rotl = [](uint32_t x, int n)
    { return (x << n) | (x >> (32 - n)); };
#define QR(a, b, c, d) \
  a += b;              \
  d ^= a;              \
  d = rotl(d, 16);     \
  c += d;              \
  b ^= c;              \
  b = rotl(b, 12);     \
  a += b;              \
  d ^= a;              \
  d = rotl(d, 8);      \
  c += d;              \
  b ^= c;              \
  b = rotl(b, 7);

    // Initial state
    uint32_t state[16];
    state[0] = 0x61707865;
    state[1] = 0x3320646e;
    state[2] = 0x79622d32;
    state[3] = 0x6b206574;
    state[4] = key[0];
    state[5] = key[1];
    state[6] = key[2];
    state[7] = key[3];
    state[8] = key[4];
    state[9] = key[5];
    state[10] = key[6];
    state[11] = key[7];
    state[12] = counter;
    state[13] = nonce[0];
    state[14] = nonce[1];
    state[15] = nonce[2];

    uint32_t working[16];
    std::memcpy(working, state, sizeof(state));

    for (int i = 0; i < 10; ++i)
    {
      QR(working[0], working[4], working[8], working[12]);
      QR(working[1], working[5], working[9], working[13]);
      QR(working[2], working[6], working[10], working[14]);
      QR(working[3], working[7], working[11], working[15]);
      QR(working[0], working[5], working[10], working[15]);
      QR(working[1], working[6], working[11], working[12]);
      QR(working[2], working[7], working[8], working[13]);
      QR(working[3], working[4], working[9], working[14]);
    }

    for (int i = 0; i < 16; ++i)
    {
      working[i] += state[i];
      output[i * 4 + 0] = static_cast<uint8_t>(working[i]);
      output[i * 4 + 1] = static_cast<uint8_t>(working[i] >> 8);
      output[i * 4 + 2] = static_cast<uint8_t>(working[i] >> 16);
      output[i * 4 + 3] = static_cast<uint8_t>(working[i] >> 24);
    }
#undef QR
  }

  inline void chacha20(const uint8_t *input, size_t input_len,
                       const uint8_t *key, const uint8_t *nonce,
                       uint8_t *output)
  {
    const uint32_t *k = reinterpret_cast<const uint32_t *>(key);
    const uint32_t *n = reinterpret_cast<const uint32_t *>(nonce);

    uint32_t counter = 0;
    uint8_t block[64];
    size_t offset = 0;

    while (offset < input_len)
    {
      chacha20_block(k, n, counter, block);
      size_t chunk = std::min(input_len - offset, size_t(64));
      for (size_t i = 0; i < chunk; ++i)
      {
        output[offset + i] = input[offset + i] ^ block[i];
      }
      offset += chunk;
      ++counter;
    }
  }

} // namespace crypto