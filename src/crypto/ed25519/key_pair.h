#pragma once

#include "types.h"
#include <crypto/types.h>
#include <span>

namespace crypto::ed25519
{

  // Generate a random key pair
  struct KeyPair
  {
    crypto::PublicKey public_key;
    crypto::SecretKey secret_key;

    [[nodiscard]] static auto generate() -> KeyPair;

    // Derive public key from secret key
    [[nodiscard]] static auto public_from_secret(const crypto::SecretKey &sk) -> crypto::PublicKey;

    // Check if a public key is valid on the curve
    [[nodiscard]] static auto check_key(const crypto::PublicKey &pk) -> bool;
  };

  // Scalar operations (wraps the 32-byte scalar)
  struct Scalar : std::array<uint8_t, 32>
  {
    [[nodiscard]] static auto reduce(std::span<const uint8_t, 64> input) -> Scalar;
    [[nodiscard]] static auto add(const Scalar &a, const Scalar &b) -> Scalar;
    [[nodiscard]] static auto sub(const Scalar &a, const Scalar &b) -> Scalar;
    [[nodiscard]] static auto mul_sub(const Scalar &a, const Scalar &b, const Scalar &c) -> Scalar;
    [[nodiscard]] auto is_zero() const -> bool;
  };

  // Hash to scalar (reduce a hash to a valid scalar)
  [[nodiscard]] auto hash_to_scalar(std::span<const uint8_t> data) -> Scalar;

  // Hash to point (derive a curve point from data)
  [[nodiscard]] auto hash_to_point(const crypto::PublicKey &key) -> GeP3;

} // namespace crypto::ed25519