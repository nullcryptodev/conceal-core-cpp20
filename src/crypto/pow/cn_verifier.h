#pragma once

#include "cn_types.h"
#include <crypto/types.h>
#include <span>

namespace crypto::pow
{

  // High-level PoW verification interface

  // Verify that a block's PoW hash meets the difficulty target
  [[nodiscard]] auto check_pow(
      std::span<const uint8_t> block_header,
      CnVariant variant,
      uint64_t difficulty) -> bool;

  // Compute the PoW hash for a block header
  [[nodiscard]] auto compute_block_hash(
      std::span<const uint8_t> block_header,
      CnVariant variant) -> crypto::Hash;

  // Check if hash meets difficulty (hash interpreted as little-endian integer)
  [[nodiscard]] auto check_difficulty(const crypto::Hash &hash, uint64_t difficulty) -> bool;

} // namespace crypto::pow