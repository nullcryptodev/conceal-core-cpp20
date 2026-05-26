#include "keccak.h"
#include <cstring>

namespace crypto::pow
{

  namespace
  {

    inline auto rotl64(uint64_t x, int y) -> uint64_t
    {
      return (x << y) | (x >> (64 - y));
    }

    const uint64_t kRoundConstants[24] = {
        0x0000000000000001ULL, 0x0000000000008082ULL, 0x800000000000808aULL,
        0x8000000080008000ULL, 0x000000000000808bULL, 0x0000000080000001ULL,
        0x8000000080008081ULL, 0x8000000000008009ULL, 0x000000000000008aULL,
        0x0000000000000088ULL, 0x0000000080008009ULL, 0x000000008000000aULL,
        0x000000008000808bULL, 0x800000000000008bULL, 0x8000000000008089ULL,
        0x8000000000008003ULL, 0x8000000000008002ULL, 0x8000000000000080ULL,
        0x000000000000800aULL, 0x800000008000000aULL, 0x8000000080008081ULL,
        0x8000000000008080ULL, 0x0000000080000001ULL, 0x8000000080008008ULL};

    const int kRotation[24] = {
        1, 3, 6, 10, 15, 21, 28, 36, 45, 55, 2, 14,
        27, 41, 56, 8, 25, 43, 62, 18, 39, 61, 20, 44};

    const int kPermutation[24] = {
        10, 7, 11, 17, 18, 3, 5, 16, 8, 21, 24, 4,
        15, 23, 19, 13, 12, 2, 20, 14, 22, 9, 6, 1};

  } // namespace

  void keccakf(uint64_t state[25], int rounds)
  {
    uint64_t t;
    uint64_t bc[5];

    for (int round = 0; round < rounds; ++round)
    {
      // Theta
      for (int i = 0; i < 5; ++i)
      {
        bc[i] = state[i] ^ state[i + 5] ^ state[i + 10] ^ state[i + 15] ^ state[i + 20];
      }

      for (int i = 0; i < 5; ++i)
      {
        t = bc[(i + 4) % 5] ^ rotl64(bc[(i + 1) % 5], 1);
        for (int j = 0; j < 25; j += 5)
        {
          state[j + i] ^= t;
        }
      }

      // Rho Pi
      t = state[1];
      for (int i = 0; i < 24; ++i)
      {
        int j = kPermutation[i];
        bc[0] = state[j];
        state[j] = rotl64(t, kRotation[i]);
        t = bc[0];
      }

      // Chi
      for (int j = 0; j < 25; j += 5)
      {
        for (int i = 0; i < 5; ++i)
        {
          bc[i] = state[j + i];
        }
        for (int i = 0; i < 5; ++i)
        {
          state[j + i] ^= (~bc[(i + 1) % 5]) & bc[(i + 2) % 5];
        }
      }

      // Iota
      state[0] ^= kRoundConstants[round];
    }
  }

  void keccak256(const uint8_t *input, size_t input_len, uint8_t output[32])
  {
    // keccak-256: rate = 136 bytes, capacity = 64 bytes, output = 32 bytes
    constexpr size_t kRate = 136;
    constexpr size_t kOutputLen = 32;

    uint64_t state[25] = {0};

    // Absorb full blocks
    while (input_len >= kRate)
    {
      for (size_t i = 0; i < kRate / 8; ++i)
      {
        uint64_t word;
        std::memcpy(&word, input + i * 8, 8);
        state[i] ^= word;
      }
      keccakf(state, kKeccakRounds);
      input += kRate;
      input_len -= kRate;
    }

    // Pad and absorb final block
    uint8_t temp[kRate] = {0};
    std::memcpy(temp, input, input_len);
    temp[input_len] = 1;
    temp[kRate - 1] |= 0x80;

    for (size_t i = 0; i < kRate / 8; ++i)
    {
      uint64_t word;
      std::memcpy(&word, temp + i * 8, 8);
      state[i] ^= word;
    }

    keccakf(state, kKeccakRounds);

    // Squeeze
    std::memcpy(output, state, kOutputLen);
  }

  void keccak1600(const uint8_t *input, size_t input_len, uint8_t output[200])
  {
    // Full 200-byte state output (used for CryptoNight internal state)
    constexpr size_t kRate = 136;
    constexpr size_t kStateBytes = 200;

    uint64_t state[25] = {0};

    while (input_len >= kRate)
    {
      for (size_t i = 0; i < kRate / 8; ++i)
      {
        uint64_t word;
        std::memcpy(&word, input + i * 8, 8);
        state[i] ^= word;
      }
      keccakf(state, kKeccakRounds);
      input += kRate;
      input_len -= kRate;
    }

    uint8_t temp[kRate] = {0};
    std::memcpy(temp, input, input_len);
    temp[input_len] = 1;
    temp[kRate - 1] |= 0x80;

    for (size_t i = 0; i < kRate / 8; ++i)
    {
      uint64_t word;
      std::memcpy(&word, temp + i * 8, 8);
      state[i] ^= word;
    }

    keccakf(state, kKeccakRounds);

    std::memcpy(output, state, kStateBytes);
  }

} // namespace crypto::pow