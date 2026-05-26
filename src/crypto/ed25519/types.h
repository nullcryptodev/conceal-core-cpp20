#pragma once

#include <array>
#include <cstdint>

namespace crypto::ed25519
{

  // Field element — 10 x 32-bit limbs
  using Fe = std::array<int32_t, 10>;

  // Group element types
  struct GeP2
  {
    Fe X, Y, Z;
  };

  struct GeP3
  {
    Fe X, Y, Z, T;
  };

  struct GeP1P1
  {
    Fe X, Y, Z, T;
  };

  struct GePrecomp
  {
    Fe yplusx;
    Fe yminusx;
    Fe xy2d;
  };

  struct GeCached
  {
    Fe YplusX;
    Fe YminusX;
    Fe Z;
    Fe T2d;
  };

  // Constants
  extern const Fe kFeD;                  // -121665 / 121666
  extern const Fe kFeD2;                 // 2 * kFeD
  extern const Fe kFeSqrtM1;             // sqrt(-1)
  extern const GePrecomp kGeBase[32][8]; // base point precomputation

} // namespace crypto::ed25519