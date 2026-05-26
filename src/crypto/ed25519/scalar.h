#pragma once

#include <cstdint>

namespace crypto::ed25519
{

  // Raw scalar operations — must match original chain exactly
  // These operate on 32-byte arrays representing scalars mod l
  // where l = 2^252 + 27742317777372353535851937790883648493

  void sc_reduce(uint8_t s[32]);   // s mod l
  void sc_reduce32(uint8_t s[32]); // s mod l (32-byte input variant)
  void sc_add(uint8_t r[32], const uint8_t a[32], const uint8_t b[32]);
  void sc_sub(uint8_t r[32], const uint8_t a[32], const uint8_t b[32]);
  void sc_mulsub(uint8_t r[32], const uint8_t a[32], const uint8_t b[32], const uint8_t c[32]);
  int sc_check(const uint8_t s[32]);     // non-zero if s >= l
  int sc_isnonzero(const uint8_t s[32]); // non-zero if s != 0

} // namespace crypto::ed25519