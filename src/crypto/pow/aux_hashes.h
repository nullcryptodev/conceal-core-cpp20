#pragma once

#include <cstdint>

namespace crypto::pow
{

  // All four hashes are optimized for exactly 200 bytes input
  // (the CryptoNight keccak state). Not general-purpose.

  void blake256_hash(const uint8_t *data, uint8_t *hashval);
  void groestl_hash(const uint8_t *data, uint8_t *hashval);
  void jh_hash(const uint8_t *data, uint8_t *hashval);
  void skein_hash(const uint8_t *data, uint8_t *hashval);

} // namespace crypto::pow