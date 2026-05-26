#pragma once

#include <crypto/types.h>
#include <cstdint>
#include <span>

namespace wallet
{
  // Key derivation (ECDH-based stealth addressing)

  // Compute shared secret: derivation = tx_public_key * view_secret_key
  [[nodiscard]] auto generate_key_derivation(
      const crypto::PublicKey &tx_public_key,
      const crypto::SecretKey &view_secret_key)
      -> crypto::KeyDerivation;

  // Derive public key for output_index:
  //   output_key = derivation * spend_public_key + output_index * G
  [[nodiscard]] auto derive_public_key(
      const crypto::KeyDerivation &derivation,
      size_t output_index,
      const crypto::PublicKey &spend_public_key)
      -> crypto::PublicKey;

  // Derive secret key for spending:
  //   output_secret = derivation * spend_secret_key + output_index
  [[nodiscard]] auto derive_secret_key(
      const crypto::KeyDerivation &derivation,
      size_t output_index,
      const crypto::SecretKey &spend_secret_key)
      -> crypto::SecretKey;

  // Generate key image from output:
  //   key_image = output_secret * Hp(output_key)
  [[nodiscard]] auto generate_key_image(
      const crypto::PublicKey &output_public_key,
      const crypto::SecretKey &output_secret_key)
      -> crypto::KeyImage;

  // Underive public key (for multisig outputs):
  //   spend_public_key = output_key - derivation * G
  [[nodiscard]] auto underive_public_key(
      const crypto::KeyDerivation &derivation,
      size_t output_index,
      const crypto::PublicKey &output_key)
      -> crypto::PublicKey;

  // View tag computation
  // Compute view tag for fast output filtering
  // view_tag = H("view_tag" || derivation || varint(output_index))[0]
  [[nodiscard]] auto compute_view_tag(
      const crypto::KeyDerivation &derivation,
      size_t output_index) -> uint8_t;

} // namespace wallet