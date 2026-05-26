#pragma once

#include <cstdint>
#include <cstddef>

namespace crypto::pow
{

  inline constexpr int kKeccakRounds = 24;
  inline constexpr size_t kKeccakStateSize = 200; // 25 × 8 bytes

  // Raw keccak-f permutation
  void keccakf(uint64_t state[25], int rounds);

  // Keccak hash — produces 32-byte output from arbitrary input
  void keccak256(const uint8_t *input, size_t input_len, uint8_t output[32]);

  // Keccak with full 200-byte state output (used by CryptoNight)
  void keccak1600(const uint8_t *input, size_t input_len, uint8_t output[200]);

} // namespace crypto::pow