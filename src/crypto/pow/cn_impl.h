#pragma once

#include "cn_types.h"
#include <crypto/types.h>
#include <span>

namespace crypto::pow
{

  // Verify a CryptoNight hash (used for block PoW validation)
  // Returns true if the hash meets the difficulty target
  [[nodiscard]] auto verify(
      CnVariant variant,
      std::span<const uint8_t> input,
      const crypto::Hash &target,
      CnContext &context) -> bool;

  // Compute a CryptoNight hash (verification path, no hardware AES required)
  void compute_hash(
      CnVariant variant,
      std::span<const uint8_t> input,
      crypto::Hash &output,
      CnContext &context);

  // Detect hardware AES support
  [[nodiscard]] auto has_hw_aes() -> bool;

} // namespace crypto::pow