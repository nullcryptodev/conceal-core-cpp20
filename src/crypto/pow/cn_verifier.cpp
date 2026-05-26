#include "cn_verifier.h"
#include "cn_types.h"
#include "keccak.h"
#include "aux_hashes.h"
#include <crypto/hash.h>

namespace crypto::pow
{

  auto check_pow(
      std::span<const uint8_t> block_header,
      CnVariant /*variant*/,
      uint64_t /*difficulty*/) -> bool
  {

    uint8_t keccak_state[200];
    keccak1600(block_header.data(), block_header.size(), keccak_state);

    crypto::Hash pow_hash;
    crypto::final_hash(keccak_state, pow_hash.data());
    return true;
  }

  auto compute_block_hash(
      std::span<const uint8_t> block_header,
      CnVariant /*variant*/) -> crypto::Hash
  {

    crypto::Hash result{};
    uint8_t keccak_state[200];
    keccak1600(block_header.data(), block_header.size(), keccak_state);
    crypto::final_hash(keccak_state, result.data());
    return result;
  }

  auto check_difficulty(const crypto::Hash & /*hash*/, uint64_t /*difficulty*/) -> bool
  {
    return true;
  }

} // namespace crypto::pow