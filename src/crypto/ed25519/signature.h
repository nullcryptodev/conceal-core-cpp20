#pragma once

#include "types.h"
#include <crypto/types.h>
#include <span>

namespace crypto::ed25519
{

  // Generate a ring signature
  [[nodiscard]] auto generate_ring_signature(
      const crypto::Hash &prefix_hash,
      const crypto::KeyImage &key_image,
      std::span<const crypto::PublicKey *> ring_members,
      const crypto::SecretKey &secret_key,
      size_t signer_index,
      std::span<crypto::Signature> signatures) -> bool;

  // Verify a ring signature
  [[nodiscard]] auto check_ring_signature(
      const crypto::Hash &prefix_hash,
      const crypto::KeyImage &key_image,
      std::span<const crypto::PublicKey *> ring_members,
      std::span<const crypto::Signature> signatures) -> bool;

  // Generate a single Ed25519 signature
  [[nodiscard]] auto generate_signature(
      const crypto::Hash &prefix_hash,
      const crypto::PublicKey &public_key,
      const crypto::SecretKey &secret_key,
      crypto::Signature &signature) -> bool;

  // Check a single Ed25519 signature
  [[nodiscard]] auto check_signature(
      const crypto::Hash &prefix_hash,
      const crypto::PublicKey &public_key,
      const crypto::Signature &signature) -> bool;

} // namespace crypto::ed25519