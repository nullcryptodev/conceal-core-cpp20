#pragma once

#include <cstdint>
#include <vector>
#include <crypto/types.h>

namespace consensus
{

  using difficulty_type = uint64_t;

  // Check if a hash meets the given difficulty target
  [[nodiscard]] auto check_hash(const crypto::Hash &hash, difficulty_type difficulty) -> bool;

  // Next difficulty calculation — delegates to the correct algorithm based on version
  [[nodiscard]] auto next_difficulty(
      uint8_t block_major_version,
      uint32_t block_height,
      std::vector<uint64_t> timestamps,
      std::vector<difficulty_type> cumulative_difficulties)
      -> difficulty_type;

  // LWMA-3 (Zawy) — used at V4-V7
  [[nodiscard]] auto next_difficulty_lwma3(
      std::vector<uint64_t> timestamps,
      std::vector<difficulty_type> cumulative_difficulties)
      -> difficulty_type;

  // LWMA-1 (Zawy) — used at V8+
  [[nodiscard]] auto next_difficulty_lwma1(
      std::vector<uint64_t> timestamps,
      std::vector<difficulty_type> cumulative_difficulties,
      uint64_t height,
      bool is_testnet)
      -> difficulty_type;

  // Classic CryptoNote difficulty — used at V1-V3
  [[nodiscard]] auto next_difficulty_classic(
      std::vector<uint64_t> timestamps,
      std::vector<difficulty_type> cumulative_difficulties,
      size_t window,
      size_t cut,
      uint64_t target_seconds)
      -> difficulty_type;

} // namespace consensus