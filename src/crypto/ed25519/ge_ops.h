#pragma once

#include "types.h"
#include <cstdint>

namespace crypto::ed25519
{

  // These functions are implemented in ge_ops.cpp
  // They are the core ed25519 group operations

  void ge_p3_tobytes(uint8_t s[32], const GeP3 &h);
  auto ge_frombytes_vartime(GeP3 &h, const uint8_t s[32]) -> int;

  void ge_scalarmult_base(GeP3 &h, const uint8_t a[32]);
  void ge_scalarmult(GeP2 &r, const uint8_t a[32], const GeP3 &A);
  void ge_double_scalarmult_base_vartime(GeP2 &r, const uint8_t a[32], const GeP3 &A, const uint8_t b[32]);
  void ge_double_scalarmult_precomp_vartime(GeP2 &r, const uint8_t a[32], const GeP3 &A, const uint8_t b[32], const GePrecomp Bi[8]);

  void ge_tobytes(uint8_t s[32], const GeP2 &h);
  void ge_p3_to_cached(GeCached &r, const GeP3 &p);
  void ge_p1p1_to_p2(GeP2 &r, const GeP1P1 &p);
  void ge_p1p1_to_p3(GeP3 &r, const GeP1P1 &p);
  void ge_p2_dbl(GeP1P1 &r, const GeP2 &p);
  void ge_p3_to_p2(GeP2 &r, const GeP3 &p);
  void ge_add(GeP1P1 &r, const GeP3 &p, const GeCached &q);
  void ge_sub(GeP1P1 &r, const GeP3 &p, const GeCached &q);

  void ge_mul8(GeP1P1 &r, const GeP2 &t);
  void ge_fromfe_frombytes_vartime(GeP2 &r, const uint8_t s[32]);

  // Field element operations (needed by key_pair.cpp and others)
  void fe_neg(Fe &h, const Fe &f);

} // namespace crypto::ed25519