#pragma once

#include "types.h"
#include <span>
#include <cstddef>

namespace crypto
{

  // cn_fast_hash — keccak-256 (matches original chain exactly)
  // Takes arbitrary data, produces a 32-byte Hash
  [[nodiscard]] auto cn_fast_hash(std::span<const uint8_t> data) -> Hash;
  void cn_fast_hash(std::span<const uint8_t> data, Hash &out);

  // Tree hash — for merkle root computation from transaction hashes
  [[nodiscard]] auto tree_hash(std::span<const Hash> hashes) -> Hash;

  // Final PoW hash selection — one of Blake256, Groestl, JH, Skein
  // Selected by bottom 2 bits of the keccak state byte 0
  void final_hash(const uint8_t keccak_state[200], uint8_t output[32]);

} // namespace crypto