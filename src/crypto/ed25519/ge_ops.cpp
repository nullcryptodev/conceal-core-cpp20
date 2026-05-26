#include "ge_ops.h"
#include "scalar.h"
#include <cstring>
#include <cassert>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wsign-conversion"
#pragma GCC diagnostic ignored "-Wconversion"
#pragma GCC diagnostic ignored "-Wshadow"
#pragma GCC diagnostic ignored "-Wunused-function"

namespace crypto::ed25519
{

  // Field element helpers
  inline auto load_3(const uint8_t *in) -> uint64_t
  {
    return static_cast<uint64_t>(in[0]) |
           (static_cast<uint64_t>(in[1]) << 8) |
           (static_cast<uint64_t>(in[2]) << 16);
  }

  inline auto load_4(const uint8_t *in) -> uint64_t
  {
    return static_cast<uint64_t>(in[0]) |
           (static_cast<uint64_t>(in[1]) << 8) |
           (static_cast<uint64_t>(in[2]) << 16) |
           (static_cast<uint64_t>(in[3]) << 24);
  }

  void fe_0(Fe &h)
  {
    for (auto &v : h)
      v = 0;
  }

  void fe_1(Fe &h)
  {
    h[0] = 1;
    for (size_t i = 1; i < 10; ++i)
      h[i] = 0;
  }

  void fe_copy(Fe &h, const Fe &f)
  {
    h = f;
  }

  void fe_neg(Fe &h, const Fe &f)
  {
    for (size_t i = 0; i < 10; ++i)
      h[i] = -f[i];
  }

  void fe_add(Fe &h, const Fe &f, const Fe &g)
  {
    for (size_t i = 0; i < 10; ++i)
      h[i] = f[i] + g[i];
  }

  void fe_sub(Fe &h, const Fe &f, const Fe &g)
  {
    for (size_t i = 0; i < 10; ++i)
      h[i] = f[i] - g[i];
  }

  void fe_cmov(Fe &f, const Fe &g, unsigned int b)
  {
    int32_t mask = -static_cast<int32_t>(b);
    for (size_t i = 0; i < 10; ++i)
    {
      int32_t x = f[i] ^ g[i];
      x &= mask;
      f[i] ^= x;
    }
  }

  void fe_mul(Fe &h, const Fe &f, const Fe &g)
  {
    int32_t f0 = f[0];
    int32_t f1 = f[1];
    int32_t f2 = f[2];
    int32_t f3 = f[3];
    int32_t f4 = f[4];
    int32_t f5 = f[5];
    int32_t f6 = f[6];
    int32_t f7 = f[7];
    int32_t f8 = f[8];
    int32_t f9 = f[9];
    int32_t g0 = g[0];
    int32_t g1 = g[1];
    int32_t g2 = g[2];
    int32_t g3 = g[3];
    int32_t g4 = g[4];
    int32_t g5 = g[5];
    int32_t g6 = g[6];
    int32_t g7 = g[7];
    int32_t g8 = g[8];
    int32_t g9 = g[9];

    int32_t g1_19 = 19 * g1;
    int32_t g2_19 = 19 * g2;
    int32_t g3_19 = 19 * g3;
    int32_t g4_19 = 19 * g4;
    int32_t g5_19 = 19 * g5;
    int32_t g6_19 = 19 * g6;
    int32_t g7_19 = 19 * g7;
    int32_t g8_19 = 19 * g8;
    int32_t g9_19 = 19 * g9;
    int32_t f1_2 = 2 * f1;
    int32_t f3_2 = 2 * f3;
    int32_t f5_2 = 2 * f5;
    int32_t f7_2 = 2 * f7;
    int32_t f9_2 = 2 * f9;

    int64_t f0g0 = f0 * static_cast<int64_t>(g0);
    int64_t f0g1 = f0 * static_cast<int64_t>(g1);
    int64_t f0g2 = f0 * static_cast<int64_t>(g2);
    int64_t f0g3 = f0 * static_cast<int64_t>(g3);
    int64_t f0g4 = f0 * static_cast<int64_t>(g4);
    int64_t f0g5 = f0 * static_cast<int64_t>(g5);
    int64_t f0g6 = f0 * static_cast<int64_t>(g6);
    int64_t f0g7 = f0 * static_cast<int64_t>(g7);
    int64_t f0g8 = f0 * static_cast<int64_t>(g8);
    int64_t f0g9 = f0 * static_cast<int64_t>(g9);
    int64_t f1g0 = f1 * static_cast<int64_t>(g0);
    int64_t f1g1_2 = f1_2 * static_cast<int64_t>(g1);
    int64_t f1g2 = f1 * static_cast<int64_t>(g2);
    int64_t f1g3_2 = f1_2 * static_cast<int64_t>(g3);
    int64_t f1g4 = f1 * static_cast<int64_t>(g4);
    int64_t f1g5_2 = f1_2 * static_cast<int64_t>(g5);
    int64_t f1g6 = f1 * static_cast<int64_t>(g6);
    int64_t f1g7_2 = f1_2 * static_cast<int64_t>(g7);
    int64_t f1g8 = f1 * static_cast<int64_t>(g8);
    int64_t f1g9_38 = f1_2 * static_cast<int64_t>(g9_19);
    int64_t f2g0 = f2 * static_cast<int64_t>(g0);
    int64_t f2g1 = f2 * static_cast<int64_t>(g1);
    int64_t f2g2 = f2 * static_cast<int64_t>(g2);
    int64_t f2g3 = f2 * static_cast<int64_t>(g3);
    int64_t f2g4 = f2 * static_cast<int64_t>(g4);
    int64_t f2g5 = f2 * static_cast<int64_t>(g5);
    int64_t f2g6 = f2 * static_cast<int64_t>(g6);
    int64_t f2g7 = f2 * static_cast<int64_t>(g7);
    int64_t f2g8_19 = f2 * static_cast<int64_t>(g8_19);
    int64_t f2g9_19 = f2 * static_cast<int64_t>(g9_19);
    int64_t f3g0 = f3 * static_cast<int64_t>(g0);
    int64_t f3g1_2 = f3_2 * static_cast<int64_t>(g1);
    int64_t f3g2 = f3 * static_cast<int64_t>(g2);
    int64_t f3g3_2 = f3_2 * static_cast<int64_t>(g3);
    int64_t f3g4 = f3 * static_cast<int64_t>(g4);
    int64_t f3g5_2 = f3_2 * static_cast<int64_t>(g5);
    int64_t f3g6 = f3 * static_cast<int64_t>(g6);
    int64_t f3g7_38 = f3_2 * static_cast<int64_t>(g7_19);
    int64_t f3g8_19 = f3 * static_cast<int64_t>(g8_19);
    int64_t f3g9_38 = f3_2 * static_cast<int64_t>(g9_19);
    int64_t f4g0 = f4 * static_cast<int64_t>(g0);
    int64_t f4g1 = f4 * static_cast<int64_t>(g1);
    int64_t f4g2 = f4 * static_cast<int64_t>(g2);
    int64_t f4g3 = f4 * static_cast<int64_t>(g3);
    int64_t f4g4 = f4 * static_cast<int64_t>(g4);
    int64_t f4g5 = f4 * static_cast<int64_t>(g5);
    int64_t f4g6_19 = f4 * static_cast<int64_t>(g6_19);
    int64_t f4g7_19 = f4 * static_cast<int64_t>(g7_19);
    int64_t f4g8_19 = f4 * static_cast<int64_t>(g8_19);
    int64_t f4g9_19 = f4 * static_cast<int64_t>(g9_19);
    int64_t f5g0 = f5 * static_cast<int64_t>(g0);
    int64_t f5g1_2 = f5_2 * static_cast<int64_t>(g1);
    int64_t f5g2 = f5 * static_cast<int64_t>(g2);
    int64_t f5g3_2 = f5_2 * static_cast<int64_t>(g3);
    int64_t f5g4 = f5 * static_cast<int64_t>(g4);
    int64_t f5g5_38 = f5_2 * static_cast<int64_t>(g5_19);
    int64_t f5g6_19 = f5 * static_cast<int64_t>(g6_19);
    int64_t f5g7_38 = f5_2 * static_cast<int64_t>(g7_19);
    int64_t f5g8_19 = f5 * static_cast<int64_t>(g8_19);
    int64_t f5g9_38 = f5_2 * static_cast<int64_t>(g9_19);
    int64_t f6g0 = f6 * static_cast<int64_t>(g0);
    int64_t f6g1 = f6 * static_cast<int64_t>(g1);
    int64_t f6g2 = f6 * static_cast<int64_t>(g2);
    int64_t f6g3 = f6 * static_cast<int64_t>(g3);
    int64_t f6g4_19 = f6 * static_cast<int64_t>(g4_19);
    int64_t f6g5_19 = f6 * static_cast<int64_t>(g5_19);
    int64_t f6g6_19 = f6 * static_cast<int64_t>(g6_19);
    int64_t f6g7_19 = f6 * static_cast<int64_t>(g7_19);
    int64_t f6g8_19 = f6 * static_cast<int64_t>(g8_19);
    int64_t f6g9_19 = f6 * static_cast<int64_t>(g9_19);
    int64_t f7g0 = f7 * static_cast<int64_t>(g0);
    int64_t f7g1_2 = f7_2 * static_cast<int64_t>(g1);
    int64_t f7g2 = f7 * static_cast<int64_t>(g2);
    int64_t f7g3_38 = f7_2 * static_cast<int64_t>(g3_19);
    int64_t f7g4_19 = f7 * static_cast<int64_t>(g4_19);
    int64_t f7g5_38 = f7_2 * static_cast<int64_t>(g5_19);
    int64_t f7g6_19 = f7 * static_cast<int64_t>(g6_19);
    int64_t f7g7_38 = f7_2 * static_cast<int64_t>(g7_19);
    int64_t f7g8_19 = f7 * static_cast<int64_t>(g8_19);
    int64_t f7g9_38 = f7_2 * static_cast<int64_t>(g9_19);
    int64_t f8g0 = f8 * static_cast<int64_t>(g0);
    int64_t f8g1 = f8 * static_cast<int64_t>(g1);
    int64_t f8g2_19 = f8 * static_cast<int64_t>(g2_19);
    int64_t f8g3_19 = f8 * static_cast<int64_t>(g3_19);
    int64_t f8g4_19 = f8 * static_cast<int64_t>(g4_19);
    int64_t f8g5_19 = f8 * static_cast<int64_t>(g5_19);
    int64_t f8g6_19 = f8 * static_cast<int64_t>(g6_19);
    int64_t f8g7_19 = f8 * static_cast<int64_t>(g7_19);
    int64_t f8g8_19 = f8 * static_cast<int64_t>(g8_19);
    int64_t f8g9_19 = f8 * static_cast<int64_t>(g9_19);
    int64_t f9g0 = f9 * static_cast<int64_t>(g0);
    int64_t f9g1_38 = f9_2 * static_cast<int64_t>(g1_19);
    int64_t f9g2_19 = f9 * static_cast<int64_t>(g2_19);
    int64_t f9g3_38 = f9_2 * static_cast<int64_t>(g3_19);
    int64_t f9g4_19 = f9 * static_cast<int64_t>(g4_19);
    int64_t f9g5_38 = f9_2 * static_cast<int64_t>(g5_19);
    int64_t f9g6_19 = f9 * static_cast<int64_t>(g6_19);
    int64_t f9g7_38 = f9_2 * static_cast<int64_t>(g7_19);
    int64_t f9g8_19 = f9 * static_cast<int64_t>(g8_19);
    int64_t f9g9_38 = f9_2 * static_cast<int64_t>(g9_19);

    int64_t h0 = f0g0 + f1g9_38 + f2g8_19 + f3g7_38 + f4g6_19 + f5g5_38 + f6g4_19 + f7g3_38 + f8g2_19 + f9g1_38;
    int64_t h1 = f0g1 + f1g0 + f2g9_19 + f3g8_19 + f4g7_19 + f5g6_19 + f6g5_19 + f7g4_19 + f8g3_19 + f9g2_19;
    int64_t h2 = f0g2 + f1g1_2 + f2g0 + f3g9_38 + f4g8_19 + f5g7_38 + f6g6_19 + f7g5_38 + f8g4_19 + f9g3_38;
    int64_t h3 = f0g3 + f1g2 + f2g1 + f3g0 + f4g9_19 + f5g8_19 + f6g7_19 + f7g6_19 + f8g5_19 + f9g4_19;
    int64_t h4 = f0g4 + f1g3_2 + f2g2 + f3g1_2 + f4g0 + f5g9_38 + f6g8_19 + f7g7_38 + f8g6_19 + f9g5_38;
    int64_t h5 = f0g5 + f1g4 + f2g3 + f3g2 + f4g1 + f5g0 + f6g9_19 + f7g8_19 + f8g7_19 + f9g6_19;
    int64_t h6 = f0g6 + f1g5_2 + f2g4 + f3g3_2 + f4g2 + f5g1_2 + f6g0 + f7g9_38 + f8g8_19 + f9g7_38;
    int64_t h7 = f0g7 + f1g6 + f2g5 + f3g4 + f4g3 + f5g2 + f6g1 + f7g0 + f8g9_19 + f9g8_19;
    int64_t h8 = f0g8 + f1g7_2 + f2g6 + f3g5_2 + f4g4 + f5g3_2 + f6g2 + f7g1_2 + f8g0 + f9g9_38;
    int64_t h9 = f0g9 + f1g8 + f2g7 + f3g6 + f4g5 + f5g4 + f6g3 + f7g2 + f8g1 + f9g0;

    int64_t carry0, carry1, carry2, carry3, carry4, carry5, carry6, carry7, carry8, carry9;

    carry0 = (h0 + (static_cast<int64_t>(1) << 25)) >> 26;
    h1 += carry0;
    h0 -= carry0 << 26;
    carry4 = (h4 + (static_cast<int64_t>(1) << 25)) >> 26;
    h5 += carry4;
    h4 -= carry4 << 26;
    carry1 = (h1 + (static_cast<int64_t>(1) << 24)) >> 25;
    h2 += carry1;
    h1 -= carry1 << 25;
    carry5 = (h5 + (static_cast<int64_t>(1) << 24)) >> 25;
    h6 += carry5;
    h5 -= carry5 << 25;
    carry2 = (h2 + (static_cast<int64_t>(1) << 25)) >> 26;
    h3 += carry2;
    h2 -= carry2 << 26;
    carry6 = (h6 + (static_cast<int64_t>(1) << 25)) >> 26;
    h7 += carry6;
    h6 -= carry6 << 26;
    carry3 = (h3 + (static_cast<int64_t>(1) << 24)) >> 25;
    h4 += carry3;
    h3 -= carry3 << 25;
    carry7 = (h7 + (static_cast<int64_t>(1) << 24)) >> 25;
    h8 += carry7;
    h7 -= carry7 << 25;
    carry4 = (h4 + (static_cast<int64_t>(1) << 25)) >> 26;
    h5 += carry4;
    h4 -= carry4 << 26;
    carry8 = (h8 + (static_cast<int64_t>(1) << 25)) >> 26;
    h9 += carry8;
    h8 -= carry8 << 26;
    carry9 = (h9 + (static_cast<int64_t>(1) << 24)) >> 25;
    h0 += carry9 * 19;
    h9 -= carry9 << 25;
    carry0 = (h0 + (static_cast<int64_t>(1) << 25)) >> 26;
    h1 += carry0;
    h0 -= carry0 << 26;

    h[0] = static_cast<int32_t>(h0);
    h[1] = static_cast<int32_t>(h1);
    h[2] = static_cast<int32_t>(h2);
    h[3] = static_cast<int32_t>(h3);
    h[4] = static_cast<int32_t>(h4);
    h[5] = static_cast<int32_t>(h5);
    h[6] = static_cast<int32_t>(h6);
    h[7] = static_cast<int32_t>(h7);
    h[8] = static_cast<int32_t>(h8);
    h[9] = static_cast<int32_t>(h9);
  }

  void fe_sq(Fe &h, const Fe &f)
  {
    int32_t f0 = f[0];
    int32_t f1 = f[1];
    int32_t f2 = f[2];
    int32_t f3 = f[3];
    int32_t f4 = f[4];
    int32_t f5 = f[5];
    int32_t f6 = f[6];
    int32_t f7 = f[7];
    int32_t f8 = f[8];
    int32_t f9 = f[9];
    int32_t f0_2 = 2 * f0;
    int32_t f1_2 = 2 * f1;
    int32_t f2_2 = 2 * f2;
    int32_t f3_2 = 2 * f3;
    int32_t f4_2 = 2 * f4;
    int32_t f5_2 = 2 * f5;
    int32_t f6_2 = 2 * f6;
    int32_t f7_2 = 2 * f7;
    int32_t f5_38 = 38 * f5;
    int32_t f6_19 = 19 * f6;
    int32_t f7_38 = 38 * f7;
    int32_t f8_19 = 19 * f8;
    int32_t f9_38 = 38 * f9;

    int64_t f0f0 = f0 * static_cast<int64_t>(f0);
    int64_t f0f1_2 = f0_2 * static_cast<int64_t>(f1);
    int64_t f0f2_2 = f0_2 * static_cast<int64_t>(f2);
    int64_t f0f3_2 = f0_2 * static_cast<int64_t>(f3);
    int64_t f0f4_2 = f0_2 * static_cast<int64_t>(f4);
    int64_t f0f5_2 = f0_2 * static_cast<int64_t>(f5);
    int64_t f0f6_2 = f0_2 * static_cast<int64_t>(f6);
    int64_t f0f7_2 = f0_2 * static_cast<int64_t>(f7);
    int64_t f0f8_2 = f0_2 * static_cast<int64_t>(f8);
    int64_t f0f9_2 = f0_2 * static_cast<int64_t>(f9);
    int64_t f1f1_2 = f1_2 * static_cast<int64_t>(f1);
    int64_t f1f2_2 = f1_2 * static_cast<int64_t>(f2);
    int64_t f1f3_4 = f1_2 * static_cast<int64_t>(f3_2);
    int64_t f1f4_2 = f1_2 * static_cast<int64_t>(f4);
    int64_t f1f5_4 = f1_2 * static_cast<int64_t>(f5_2);
    int64_t f1f6_2 = f1_2 * static_cast<int64_t>(f6);
    int64_t f1f7_4 = f1_2 * static_cast<int64_t>(f7_2);
    int64_t f1f8_2 = f1_2 * static_cast<int64_t>(f8);
    int64_t f1f9_76 = f1_2 * static_cast<int64_t>(f9_38);
    int64_t f2f2 = f2 * static_cast<int64_t>(f2);
    int64_t f2f3_2 = f2_2 * static_cast<int64_t>(f3);
    int64_t f2f4_2 = f2_2 * static_cast<int64_t>(f4);
    int64_t f2f5_2 = f2_2 * static_cast<int64_t>(f5);
    int64_t f2f6_2 = f2_2 * static_cast<int64_t>(f6);
    int64_t f2f7_2 = f2_2 * static_cast<int64_t>(f7);
    int64_t f2f8_38 = f2_2 * static_cast<int64_t>(f8_19);
    int64_t f2f9_38 = f2 * static_cast<int64_t>(f9_38);
    int64_t f3f3_2 = f3_2 * static_cast<int64_t>(f3);
    int64_t f3f4_2 = f3_2 * static_cast<int64_t>(f4);
    int64_t f3f5_4 = f3_2 * static_cast<int64_t>(f5_2);
    int64_t f3f6_2 = f3_2 * static_cast<int64_t>(f6);
    int64_t f3f7_76 = f3_2 * static_cast<int64_t>(f7_38);
    int64_t f3f8_38 = f3_2 * static_cast<int64_t>(f8_19);
    int64_t f3f9_76 = f3_2 * static_cast<int64_t>(f9_38);
    int64_t f4f4 = f4 * static_cast<int64_t>(f4);
    int64_t f4f5_2 = f4_2 * static_cast<int64_t>(f5);
    int64_t f4f6_38 = f4_2 * static_cast<int64_t>(f6_19);
    int64_t f4f7_38 = f4 * static_cast<int64_t>(f7_38);
    int64_t f4f8_38 = f4_2 * static_cast<int64_t>(f8_19);
    int64_t f4f9_38 = f4 * static_cast<int64_t>(f9_38);
    int64_t f5f5_38 = f5 * static_cast<int64_t>(f5_38);
    int64_t f5f6_38 = f5_2 * static_cast<int64_t>(f6_19);
    int64_t f5f7_76 = f5_2 * static_cast<int64_t>(f7_38);
    int64_t f5f8_38 = f5_2 * static_cast<int64_t>(f8_19);
    int64_t f5f9_76 = f5_2 * static_cast<int64_t>(f9_38);
    int64_t f6f6_19 = f6 * static_cast<int64_t>(f6_19);
    int64_t f6f7_38 = f6 * static_cast<int64_t>(f7_38);
    int64_t f6f8_38 = f6_2 * static_cast<int64_t>(f8_19);
    int64_t f6f9_38 = f6 * static_cast<int64_t>(f9_38);
    int64_t f7f7_38 = f7 * static_cast<int64_t>(f7_38);
    int64_t f7f8_38 = f7_2 * static_cast<int64_t>(f8_19);
    int64_t f7f9_76 = f7_2 * static_cast<int64_t>(f9_38);
    int64_t f8f8_19 = f8 * static_cast<int64_t>(f8_19);
    int64_t f8f9_38 = f8 * static_cast<int64_t>(f9_38);
    int64_t f9f9_38 = f9 * static_cast<int64_t>(f9_38);

    int64_t h0 = f0f0 + f1f9_76 + f2f8_38 + f3f7_76 + f4f6_38 + f5f5_38;
    int64_t h1 = f0f1_2 + f2f9_38 + f3f8_38 + f4f7_38 + f5f6_38;
    int64_t h2 = f0f2_2 + f1f1_2 + f3f9_76 + f4f8_38 + f5f7_76 + f6f6_19;
    int64_t h3 = f0f3_2 + f1f2_2 + f4f9_38 + f5f8_38 + f6f7_38;
    int64_t h4 = f0f4_2 + f1f3_4 + f2f2 + f5f9_76 + f6f8_38 + f7f7_38;
    int64_t h5 = f0f5_2 + f1f4_2 + f2f3_2 + f6f9_38 + f7f8_38;
    int64_t h6 = f0f6_2 + f1f5_4 + f2f4_2 + f3f3_2 + f7f9_76 + f8f8_19;
    int64_t h7 = f0f7_2 + f1f6_2 + f2f5_2 + f3f4_2 + f8f9_38;
    int64_t h8 = f0f8_2 + f1f7_4 + f2f6_2 + f3f5_4 + f4f4 + f9f9_38;
    int64_t h9 = f0f9_2 + f1f8_2 + f2f7_2 + f3f6_2 + f4f5_2;

    int64_t carry0, carry1, carry2, carry3, carry4, carry5, carry6, carry7, carry8, carry9;

    carry0 = (h0 + (static_cast<int64_t>(1) << 25)) >> 26;
    h1 += carry0;
    h0 -= carry0 << 26;
    carry4 = (h4 + (static_cast<int64_t>(1) << 25)) >> 26;
    h5 += carry4;
    h4 -= carry4 << 26;
    carry1 = (h1 + (static_cast<int64_t>(1) << 24)) >> 25;
    h2 += carry1;
    h1 -= carry1 << 25;
    carry5 = (h5 + (static_cast<int64_t>(1) << 24)) >> 25;
    h6 += carry5;
    h5 -= carry5 << 25;
    carry2 = (h2 + (static_cast<int64_t>(1) << 25)) >> 26;
    h3 += carry2;
    h2 -= carry2 << 26;
    carry6 = (h6 + (static_cast<int64_t>(1) << 25)) >> 26;
    h7 += carry6;
    h6 -= carry6 << 26;
    carry3 = (h3 + (static_cast<int64_t>(1) << 24)) >> 25;
    h4 += carry3;
    h3 -= carry3 << 25;
    carry7 = (h7 + (static_cast<int64_t>(1) << 24)) >> 25;
    h8 += carry7;
    h7 -= carry7 << 25;
    carry4 = (h4 + (static_cast<int64_t>(1) << 25)) >> 26;
    h5 += carry4;
    h4 -= carry4 << 26;
    carry8 = (h8 + (static_cast<int64_t>(1) << 25)) >> 26;
    h9 += carry8;
    h8 -= carry8 << 26;
    carry9 = (h9 + (static_cast<int64_t>(1) << 24)) >> 25;
    h0 += carry9 * 19;
    h9 -= carry9 << 25;
    carry0 = (h0 + (static_cast<int64_t>(1) << 25)) >> 26;
    h1 += carry0;
    h0 -= carry0 << 26;

    h[0] = static_cast<int32_t>(h0);
    h[1] = static_cast<int32_t>(h1);
    h[2] = static_cast<int32_t>(h2);
    h[3] = static_cast<int32_t>(h3);
    h[4] = static_cast<int32_t>(h4);
    h[5] = static_cast<int32_t>(h5);
    h[6] = static_cast<int32_t>(h6);
    h[7] = static_cast<int32_t>(h7);
    h[8] = static_cast<int32_t>(h8);
    h[9] = static_cast<int32_t>(h9);
  }

  void fe_sq2(Fe &h, const Fe &f)
  {
    int32_t f0 = f[0];
    int32_t f1 = f[1];
    int32_t f2 = f[2];
    int32_t f3 = f[3];
    int32_t f4 = f[4];
    int32_t f5 = f[5];
    int32_t f6 = f[6];
    int32_t f7 = f[7];
    int32_t f8 = f[8];
    int32_t f9 = f[9];
    int32_t f0_2 = 2 * f0;
    int32_t f1_2 = 2 * f1;
    int32_t f2_2 = 2 * f2;
    int32_t f3_2 = 2 * f3;
    int32_t f4_2 = 2 * f4;
    int32_t f5_2 = 2 * f5;
    int32_t f6_2 = 2 * f6;
    int32_t f7_2 = 2 * f7;
    int32_t f5_38 = 38 * f5;
    int32_t f6_19 = 19 * f6;
    int32_t f7_38 = 38 * f7;
    int32_t f8_19 = 19 * f8;
    int32_t f9_38 = 38 * f9;

    int64_t f0f0 = f0 * static_cast<int64_t>(f0);
    int64_t f0f1_2 = f0_2 * static_cast<int64_t>(f1);
    int64_t f0f2_2 = f0_2 * static_cast<int64_t>(f2);
    int64_t f0f3_2 = f0_2 * static_cast<int64_t>(f3);
    int64_t f0f4_2 = f0_2 * static_cast<int64_t>(f4);
    int64_t f0f5_2 = f0_2 * static_cast<int64_t>(f5);
    int64_t f0f6_2 = f0_2 * static_cast<int64_t>(f6);
    int64_t f0f7_2 = f0_2 * static_cast<int64_t>(f7);
    int64_t f0f8_2 = f0_2 * static_cast<int64_t>(f8);
    int64_t f0f9_2 = f0_2 * static_cast<int64_t>(f9);
    int64_t f1f1_2 = f1_2 * static_cast<int64_t>(f1);
    int64_t f1f2_2 = f1_2 * static_cast<int64_t>(f2);
    int64_t f1f3_4 = f1_2 * static_cast<int64_t>(f3_2);
    int64_t f1f4_2 = f1_2 * static_cast<int64_t>(f4);
    int64_t f1f5_4 = f1_2 * static_cast<int64_t>(f5_2);
    int64_t f1f6_2 = f1_2 * static_cast<int64_t>(f6);
    int64_t f1f7_4 = f1_2 * static_cast<int64_t>(f7_2);
    int64_t f1f8_2 = f1_2 * static_cast<int64_t>(f8);
    int64_t f1f9_76 = f1_2 * static_cast<int64_t>(f9_38);
    int64_t f2f2 = f2 * static_cast<int64_t>(f2);
    int64_t f2f3_2 = f2_2 * static_cast<int64_t>(f3);
    int64_t f2f4_2 = f2_2 * static_cast<int64_t>(f4);
    int64_t f2f5_2 = f2_2 * static_cast<int64_t>(f5);
    int64_t f2f6_2 = f2_2 * static_cast<int64_t>(f6);
    int64_t f2f7_2 = f2_2 * static_cast<int64_t>(f7);
    int64_t f2f8_38 = f2_2 * static_cast<int64_t>(f8_19);
    int64_t f2f9_38 = f2 * static_cast<int64_t>(f9_38);
    int64_t f3f3_2 = f3_2 * static_cast<int64_t>(f3);
    int64_t f3f4_2 = f3_2 * static_cast<int64_t>(f4);
    int64_t f3f5_4 = f3_2 * static_cast<int64_t>(f5_2);
    int64_t f3f6_2 = f3_2 * static_cast<int64_t>(f6);
    int64_t f3f7_76 = f3_2 * static_cast<int64_t>(f7_38);
    int64_t f3f8_38 = f3_2 * static_cast<int64_t>(f8_19);
    int64_t f3f9_76 = f3_2 * static_cast<int64_t>(f9_38);
    int64_t f4f4 = f4 * static_cast<int64_t>(f4);
    int64_t f4f5_2 = f4_2 * static_cast<int64_t>(f5);
    int64_t f4f6_38 = f4_2 * static_cast<int64_t>(f6_19);
    int64_t f4f7_38 = f4 * static_cast<int64_t>(f7_38);
    int64_t f4f8_38 = f4_2 * static_cast<int64_t>(f8_19);
    int64_t f4f9_38 = f4 * static_cast<int64_t>(f9_38);
    int64_t f5f5_38 = f5 * static_cast<int64_t>(f5_38);
    int64_t f5f6_38 = f5_2 * static_cast<int64_t>(f6_19);
    int64_t f5f7_76 = f5_2 * static_cast<int64_t>(f7_38);
    int64_t f5f8_38 = f5_2 * static_cast<int64_t>(f8_19);
    int64_t f5f9_76 = f5_2 * static_cast<int64_t>(f9_38);
    int64_t f6f6_19 = f6 * static_cast<int64_t>(f6_19);
    int64_t f6f7_38 = f6 * static_cast<int64_t>(f7_38);
    int64_t f6f8_38 = f6_2 * static_cast<int64_t>(f8_19);
    int64_t f6f9_38 = f6 * static_cast<int64_t>(f9_38);
    int64_t f7f7_38 = f7 * static_cast<int64_t>(f7_38);
    int64_t f7f8_38 = f7_2 * static_cast<int64_t>(f8_19);
    int64_t f7f9_76 = f7_2 * static_cast<int64_t>(f9_38);
    int64_t f8f8_19 = f8 * static_cast<int64_t>(f8_19);
    int64_t f8f9_38 = f8 * static_cast<int64_t>(f9_38);
    int64_t f9f9_38 = f9 * static_cast<int64_t>(f9_38);

    int64_t h0 = f0f0 + f1f9_76 + f2f8_38 + f3f7_76 + f4f6_38 + f5f5_38;
    int64_t h1 = f0f1_2 + f2f9_38 + f3f8_38 + f4f7_38 + f5f6_38;
    int64_t h2 = f0f2_2 + f1f1_2 + f3f9_76 + f4f8_38 + f5f7_76 + f6f6_19;
    int64_t h3 = f0f3_2 + f1f2_2 + f4f9_38 + f5f8_38 + f6f7_38;
    int64_t h4 = f0f4_2 + f1f3_4 + f2f2 + f5f9_76 + f6f8_38 + f7f7_38;
    int64_t h5 = f0f5_2 + f1f4_2 + f2f3_2 + f6f9_38 + f7f8_38;
    int64_t h6 = f0f6_2 + f1f5_4 + f2f4_2 + f3f3_2 + f7f9_76 + f8f8_19;
    int64_t h7 = f0f7_2 + f1f6_2 + f2f5_2 + f3f4_2 + f8f9_38;
    int64_t h8 = f0f8_2 + f1f7_4 + f2f6_2 + f3f5_4 + f4f4 + f9f9_38;
    int64_t h9 = f0f9_2 + f1f8_2 + f2f7_2 + f3f6_2 + f4f5_2;

    int64_t carry0, carry1, carry2, carry3, carry4, carry5, carry6, carry7, carry8, carry9;

    h0 += h0;
    h1 += h1;
    h2 += h2;
    h3 += h3;
    h4 += h4;
    h5 += h5;
    h6 += h6;
    h7 += h7;
    h8 += h8;
    h9 += h9;

    carry0 = (h0 + (static_cast<int64_t>(1) << 25)) >> 26;
    h1 += carry0;
    h0 -= carry0 << 26;
    carry4 = (h4 + (static_cast<int64_t>(1) << 25)) >> 26;
    h5 += carry4;
    h4 -= carry4 << 26;
    carry1 = (h1 + (static_cast<int64_t>(1) << 24)) >> 25;
    h2 += carry1;
    h1 -= carry1 << 25;
    carry5 = (h5 + (static_cast<int64_t>(1) << 24)) >> 25;
    h6 += carry5;
    h5 -= carry5 << 25;
    carry2 = (h2 + (static_cast<int64_t>(1) << 25)) >> 26;
    h3 += carry2;
    h2 -= carry2 << 26;
    carry6 = (h6 + (static_cast<int64_t>(1) << 25)) >> 26;
    h7 += carry6;
    h6 -= carry6 << 26;
    carry3 = (h3 + (static_cast<int64_t>(1) << 24)) >> 25;
    h4 += carry3;
    h3 -= carry3 << 25;
    carry7 = (h7 + (static_cast<int64_t>(1) << 24)) >> 25;
    h8 += carry7;
    h7 -= carry7 << 25;
    carry4 = (h4 + (static_cast<int64_t>(1) << 25)) >> 26;
    h5 += carry4;
    h4 -= carry4 << 26;
    carry8 = (h8 + (static_cast<int64_t>(1) << 25)) >> 26;
    h9 += carry8;
    h8 -= carry8 << 26;
    carry9 = (h9 + (static_cast<int64_t>(1) << 24)) >> 25;
    h0 += carry9 * 19;
    h9 -= carry9 << 25;
    carry0 = (h0 + (static_cast<int64_t>(1) << 25)) >> 26;
    h1 += carry0;
    h0 -= carry0 << 26;

    h[0] = static_cast<int32_t>(h0);
    h[1] = static_cast<int32_t>(h1);
    h[2] = static_cast<int32_t>(h2);
    h[3] = static_cast<int32_t>(h3);
    h[4] = static_cast<int32_t>(h4);
    h[5] = static_cast<int32_t>(h5);
    h[6] = static_cast<int32_t>(h6);
    h[7] = static_cast<int32_t>(h7);
    h[8] = static_cast<int32_t>(h8);
    h[9] = static_cast<int32_t>(h9);
  }

  void fe_invert(Fe &out, const Fe &z)
  {
    Fe t0, t1, t2, t3;
    fe_sq(t0, z);
    fe_sq(t1, t0);
    fe_sq(t1, t1);
    fe_mul(t1, z, t1);
    fe_mul(t0, t0, t1);
    fe_sq(t2, t0);
    fe_mul(t1, t1, t2);
    fe_sq(t2, t1);
    for (int i = 0; i < 4; ++i)
      fe_sq(t2, t2);
    fe_mul(t1, t2, t1);
    fe_sq(t2, t1);
    for (int i = 0; i < 9; ++i)
      fe_sq(t2, t2);
    fe_mul(t2, t2, t1);
    fe_sq(t3, t2);
    for (int i = 0; i < 19; ++i)
      fe_sq(t3, t3);
    fe_mul(t2, t3, t2);
    fe_sq(t2, t2);
    for (int i = 0; i < 9; ++i)
      fe_sq(t2, t2);
    fe_mul(t1, t2, t1);
    fe_sq(t2, t1);
    for (int i = 0; i < 49; ++i)
      fe_sq(t2, t2);
    fe_mul(t2, t2, t1);
    fe_sq(t3, t2);
    for (int i = 0; i < 99; ++i)
      fe_sq(t3, t3);
    fe_mul(t2, t3, t2);
    fe_sq(t2, t2);
    for (int i = 0; i < 49; ++i)
      fe_sq(t2, t2);
    fe_mul(t1, t2, t1);
    fe_sq(t1, t1);
    for (int i = 0; i < 4; ++i)
      fe_sq(t1, t1);
    fe_mul(out, t1, t0);
  }

  auto fe_isnegative(const Fe &f) -> int
  {
    uint8_t s[32];
    Fe h = f;
    int32_t q = (19 * h[9] + (1 << 24)) >> 25;
    q = (h[0] + q) >> 26;
    q = (h[1] + q) >> 25;
    q = (h[2] + q) >> 26;
    q = (h[3] + q) >> 25;
    q = (h[4] + q) >> 26;
    q = (h[5] + q) >> 25;
    q = (h[6] + q) >> 26;
    q = (h[7] + q) >> 25;
    q = (h[8] + q) >> 26;
    q = (h[9] + q) >> 25;
    h[0] += 19 * q;
    int32_t carry0 = h[0] >> 26;
    h[1] += carry0;
    h[0] -= carry0 << 26;
    int32_t carry1 = h[1] >> 25;
    h[2] += carry1;
    h[1] -= carry1 << 25;
    int32_t carry2 = h[2] >> 26;
    h[3] += carry2;
    h[2] -= carry2 << 26;
    int32_t carry3 = h[3] >> 25;
    h[4] += carry3;
    h[3] -= carry3 << 25;
    int32_t carry4 = h[4] >> 26;
    h[5] += carry4;
    h[4] -= carry4 << 26;
    int32_t carry5 = h[5] >> 25;
    h[6] += carry5;
    h[5] -= carry5 << 25;
    int32_t carry6 = h[6] >> 26;
    h[7] += carry6;
    h[6] -= carry6 << 26;
    int32_t carry7 = h[7] >> 25;
    h[8] += carry7;
    h[7] -= carry7 << 25;
    int32_t carry8 = h[8] >> 26;
    h[9] += carry8;
    h[8] -= carry8 << 26;
    int32_t carry9 = h[9] >> 25;
    h[9] -= carry9 << 25;
    s[0] = static_cast<uint8_t>(h[0]);
    return s[0] & 1;
  }

  auto fe_isnonzero(const Fe &f) -> int
  {
    uint8_t s[32];
    Fe h = f;
    int32_t q = (19 * h[9] + (1 << 24)) >> 25;
    q = (h[0] + q) >> 26;
    q = (h[1] + q) >> 25;
    q = (h[2] + q) >> 26;
    q = (h[3] + q) >> 25;
    q = (h[4] + q) >> 26;
    q = (h[5] + q) >> 25;
    q = (h[6] + q) >> 26;
    q = (h[7] + q) >> 25;
    q = (h[8] + q) >> 26;
    q = (h[9] + q) >> 25;
    h[0] += 19 * q;
    int32_t c0 = h[0] >> 26;
    h[1] += c0;
    h[0] -= c0 << 26;
    int32_t c1 = h[1] >> 25;
    h[2] += c1;
    h[1] -= c1 << 25;
    int32_t c2 = h[2] >> 26;
    h[3] += c2;
    h[2] -= c2 << 26;
    int32_t c3 = h[3] >> 25;
    h[4] += c3;
    h[3] -= c3 << 25;
    int32_t c4 = h[4] >> 26;
    h[5] += c4;
    h[4] -= c4 << 26;
    int32_t c5 = h[5] >> 25;
    h[6] += c5;
    h[5] -= c5 << 25;
    int32_t c6 = h[6] >> 26;
    h[7] += c6;
    h[6] -= c6 << 26;
    int32_t c7 = h[7] >> 25;
    h[8] += c7;
    h[7] -= c7 << 25;
    int32_t c8 = h[8] >> 26;
    h[9] += c8;
    h[8] -= c8 << 26;
    int32_t c9 = h[9] >> 25;
    h[9] -= c9 << 25;
    s[0] = static_cast<uint8_t>(h[0]);
    s[1] = static_cast<uint8_t>(h[0] >> 8);
    s[2] = static_cast<uint8_t>(h[0] >> 16);
    s[3] = static_cast<uint8_t>((h[0] >> 24) | (h[1] << 2));
    s[4] = static_cast<uint8_t>(h[1] >> 6);
    s[5] = static_cast<uint8_t>(h[1] >> 14);
    s[6] = static_cast<uint8_t>((h[1] >> 22) | (h[2] << 3));
    s[7] = static_cast<uint8_t>(h[2] >> 5);
    s[8] = static_cast<uint8_t>(h[2] >> 13);
    s[9] = static_cast<uint8_t>((h[2] >> 21) | (h[3] << 5));
    s[10] = static_cast<uint8_t>(h[3] >> 3);
    s[11] = static_cast<uint8_t>(h[3] >> 11);
    s[12] = static_cast<uint8_t>((h[3] >> 19) | (h[4] << 6));
    s[13] = static_cast<uint8_t>(h[4] >> 2);
    s[14] = static_cast<uint8_t>(h[4] >> 10);
    s[15] = static_cast<uint8_t>(h[4] >> 18);
    s[16] = static_cast<uint8_t>(h[5]);
    s[17] = static_cast<uint8_t>(h[5] >> 8);
    s[18] = static_cast<uint8_t>(h[5] >> 16);
    s[19] = static_cast<uint8_t>((h[5] >> 24) | (h[6] << 1));
    s[20] = static_cast<uint8_t>(h[6] >> 7);
    s[21] = static_cast<uint8_t>(h[6] >> 15);
    s[22] = static_cast<uint8_t>((h[6] >> 23) | (h[7] << 3));
    s[23] = static_cast<uint8_t>(h[7] >> 5);
    s[24] = static_cast<uint8_t>(h[7] >> 13);
    s[25] = static_cast<uint8_t>((h[7] >> 21) | (h[8] << 4));
    s[26] = static_cast<uint8_t>(h[8] >> 4);
    s[27] = static_cast<uint8_t>(h[8] >> 12);
    s[28] = static_cast<uint8_t>((h[8] >> 20) | (h[9] << 6));
    s[29] = static_cast<uint8_t>(h[9] >> 2);
    s[30] = static_cast<uint8_t>(h[9] >> 10);
    s[31] = static_cast<uint8_t>(h[9] >> 18);
    uint8_t acc = 0;
    for (int i = 0; i < 32; ++i)
      acc |= s[i];
    return ((static_cast<int>(acc) - 1) >> 8) + 1;
  }

  void fe_divpowm1(Fe &r, const Fe &u, const Fe &v)
  {
    Fe v3, uv7, t0, t1, t2;
    fe_sq(v3, v);
    fe_mul(v3, v3, v);
    fe_sq(uv7, v3);
    fe_mul(uv7, uv7, v);
    fe_mul(uv7, uv7, u);
    fe_sq(t0, uv7);
    fe_sq(t1, t0);
    fe_sq(t1, t1);
    fe_mul(t1, uv7, t1);
    fe_mul(t0, t0, t1);
    fe_sq(t0, t0);
    fe_mul(t0, t1, t0);
    fe_sq(t1, t0);
    for (int i = 0; i < 4; ++i)
      fe_sq(t1, t1);
    fe_mul(t0, t1, t0);
    fe_sq(t1, t0);
    for (int i = 0; i < 9; ++i)
      fe_sq(t1, t1);
    fe_mul(t1, t1, t0);
    fe_sq(t2, t1);
    for (int i = 0; i < 19; ++i)
      fe_sq(t2, t2);
    fe_mul(t1, t2, t1);
    for (int i = 0; i < 10; ++i)
      fe_sq(t1, t1);
    fe_mul(t0, t1, t0);
    fe_sq(t1, t0);
    for (int i = 0; i < 49; ++i)
      fe_sq(t1, t1);
    fe_mul(t1, t1, t0);
    fe_sq(t2, t1);
    for (int i = 0; i < 99; ++i)
      fe_sq(t2, t2);
    fe_mul(t1, t2, t1);
    for (int i = 0; i < 50; ++i)
      fe_sq(t1, t1);
    fe_mul(t0, t1, t0);
    fe_sq(t0, t0);
    fe_sq(t0, t0);
    fe_mul(t0, t0, uv7);
    fe_mul(t0, t0, v3);
    fe_mul(r, t0, u);
  }

  // Base point precomputation
  void ge_precomp_0(GePrecomp &h)
  {
    fe_1(h.yplusx);
    fe_1(h.yminusx);
    fe_0(h.xy2d);
  }

  // Point operations
  void ge_p3_tobytes(uint8_t s[32], const GeP3 &h)
  {
    Fe recip, x, y;
    fe_invert(recip, h.Z);
    fe_mul(x, h.X, recip);
    fe_mul(y, h.Y, recip);
    Fe hy = y;
    int32_t q = (19 * hy[9] + (1 << 24)) >> 25;
    q = (hy[0] + q) >> 26;
    q = (hy[1] + q) >> 25;
    q = (hy[2] + q) >> 26;
    q = (hy[3] + q) >> 25;
    q = (hy[4] + q) >> 26;
    q = (hy[5] + q) >> 25;
    q = (hy[6] + q) >> 26;
    q = (hy[7] + q) >> 25;
    q = (hy[8] + q) >> 26;
    q = (hy[9] + q) >> 25;
    hy[0] += 19 * q;
    int32_t c0 = hy[0] >> 26;
    hy[1] += c0;
    hy[0] -= c0 << 26;
    int32_t c1 = hy[1] >> 25;
    hy[2] += c1;
    hy[1] -= c1 << 25;
    int32_t c2 = hy[2] >> 26;
    hy[3] += c2;
    hy[2] -= c2 << 26;
    int32_t c3 = hy[3] >> 25;
    hy[4] += c3;
    hy[3] -= c3 << 25;
    int32_t c4 = hy[4] >> 26;
    hy[5] += c4;
    hy[4] -= c4 << 26;
    int32_t c5 = hy[5] >> 25;
    hy[6] += c5;
    hy[5] -= c5 << 25;
    int32_t c6 = hy[6] >> 26;
    hy[7] += c6;
    hy[6] -= c6 << 26;
    int32_t c7 = hy[7] >> 25;
    hy[8] += c7;
    hy[7] -= c7 << 25;
    int32_t c8 = hy[8] >> 26;
    hy[9] += c8;
    hy[8] -= c8 << 26;
    int32_t c9 = hy[9] >> 25;
    hy[9] -= c9 << 25;
    s[0] = static_cast<uint8_t>(hy[0]);
    s[1] = static_cast<uint8_t>(hy[0] >> 8);
    s[2] = static_cast<uint8_t>(hy[0] >> 16);
    s[3] = static_cast<uint8_t>((hy[0] >> 24) | (hy[1] << 2));
    s[4] = static_cast<uint8_t>(hy[1] >> 6);
    s[5] = static_cast<uint8_t>(hy[1] >> 14);
    s[6] = static_cast<uint8_t>((hy[1] >> 22) | (hy[2] << 3));
    s[7] = static_cast<uint8_t>(hy[2] >> 5);
    s[8] = static_cast<uint8_t>(hy[2] >> 13);
    s[9] = static_cast<uint8_t>((hy[2] >> 21) | (hy[3] << 5));
    s[10] = static_cast<uint8_t>(hy[3] >> 3);
    s[11] = static_cast<uint8_t>(hy[3] >> 11);
    s[12] = static_cast<uint8_t>((hy[3] >> 19) | (hy[4] << 6));
    s[13] = static_cast<uint8_t>(hy[4] >> 2);
    s[14] = static_cast<uint8_t>(hy[4] >> 10);
    s[15] = static_cast<uint8_t>(hy[4] >> 18);
    s[16] = static_cast<uint8_t>(hy[5]);
    s[17] = static_cast<uint8_t>(hy[5] >> 8);
    s[18] = static_cast<uint8_t>(hy[5] >> 16);
    s[19] = static_cast<uint8_t>((hy[5] >> 24) | (hy[6] << 1));
    s[20] = static_cast<uint8_t>(hy[6] >> 7);
    s[21] = static_cast<uint8_t>(hy[6] >> 15);
    s[22] = static_cast<uint8_t>((hy[6] >> 23) | (hy[7] << 3));
    s[23] = static_cast<uint8_t>(hy[7] >> 5);
    s[24] = static_cast<uint8_t>(hy[7] >> 13);
    s[25] = static_cast<uint8_t>((hy[7] >> 21) | (hy[8] << 4));
    s[26] = static_cast<uint8_t>(hy[8] >> 4);
    s[27] = static_cast<uint8_t>(hy[8] >> 12);
    s[28] = static_cast<uint8_t>((hy[8] >> 20) | (hy[9] << 6));
    s[29] = static_cast<uint8_t>(hy[9] >> 2);
    s[30] = static_cast<uint8_t>(hy[9] >> 10);
    s[31] = static_cast<uint8_t>(hy[9] >> 18);
    s[31] ^= static_cast<uint8_t>(fe_isnegative(x) << 7);
  }

  auto ge_frombytes_vartime(GeP3 &h, const uint8_t s[32]) -> int
  {
    Fe u, v, vxx, check;

    int64_t h0 = static_cast<int64_t>(load_4(s));
    int64_t h1 = static_cast<int64_t>(load_3(s + 4)) << 6;
    int64_t h2 = static_cast<int64_t>(load_3(s + 7)) << 5;
    int64_t h3 = static_cast<int64_t>(load_3(s + 10)) << 3;
    int64_t h4 = static_cast<int64_t>(load_3(s + 13)) << 2;
    int64_t h5 = static_cast<int64_t>(load_4(s + 16));
    int64_t h6 = static_cast<int64_t>(load_3(s + 20)) << 7;
    int64_t h7 = static_cast<int64_t>(load_3(s + 23)) << 5;
    int64_t h8 = static_cast<int64_t>(load_3(s + 26)) << 4;
    int64_t h9 = (static_cast<int64_t>(load_3(s + 29)) & 8388607) << 2;

    // Chain-specific canonical check
    if (h9 == 33554428 && h8 == 268435440 && h7 == 536870880 && h6 == 2147483520 &&
        h5 == 4294967295 && h4 == 67108860 && h3 == 134217720 && h2 == 536870880 &&
        h1 == 1073741760 && h0 >= 4294967277)
    {
      return -1;
    }

    int64_t carry9 = (h9 + (static_cast<int64_t>(1) << 24)) >> 25;
    h0 += carry9 * 19;
    h9 -= carry9 << 25;
    int64_t carry1 = (h1 + (static_cast<int64_t>(1) << 24)) >> 25;
    h2 += carry1;
    h1 -= carry1 << 25;
    int64_t carry3 = (h3 + (static_cast<int64_t>(1) << 24)) >> 25;
    h4 += carry3;
    h3 -= carry3 << 25;
    int64_t carry5 = (h5 + (static_cast<int64_t>(1) << 24)) >> 25;
    h6 += carry5;
    h5 -= carry5 << 25;
    int64_t carry7 = (h7 + (static_cast<int64_t>(1) << 24)) >> 25;
    h8 += carry7;
    h7 -= carry7 << 25;
    int64_t carry0 = (h0 + (static_cast<int64_t>(1) << 25)) >> 26;
    h1 += carry0;
    h0 -= carry0 << 26;
    int64_t carry2 = (h2 + (static_cast<int64_t>(1) << 25)) >> 26;
    h3 += carry2;
    h2 -= carry2 << 26;
    int64_t carry4 = (h4 + (static_cast<int64_t>(1) << 25)) >> 26;
    h5 += carry4;
    h4 -= carry4 << 26;
    int64_t carry6 = (h6 + (static_cast<int64_t>(1) << 25)) >> 26;
    h7 += carry6;
    h6 -= carry6 << 26;
    int64_t carry8 = (h8 + (static_cast<int64_t>(1) << 25)) >> 26;
    h9 += carry8;
    h8 -= carry8 << 26;

    h.Y[0] = static_cast<int32_t>(h0);
    h.Y[1] = static_cast<int32_t>(h1);
    h.Y[2] = static_cast<int32_t>(h2);
    h.Y[3] = static_cast<int32_t>(h3);
    h.Y[4] = static_cast<int32_t>(h4);
    h.Y[5] = static_cast<int32_t>(h5);
    h.Y[6] = static_cast<int32_t>(h6);
    h.Y[7] = static_cast<int32_t>(h7);
    h.Y[8] = static_cast<int32_t>(h8);
    h.Y[9] = static_cast<int32_t>(h9);

    fe_1(h.Z);
    fe_sq(u, h.Y);
    fe_mul(v, u, kFeD);
    fe_sub(u, u, h.Z);
    fe_add(v, v, h.Z);
    fe_divpowm1(h.X, u, v);
    fe_sq(vxx, h.X);
    fe_mul(vxx, vxx, v);
    fe_sub(check, vxx, u);
    if (fe_isnonzero(check))
    {
      fe_add(check, vxx, u);
      if (fe_isnonzero(check))
        return -1;
      fe_mul(h.X, h.X, kFeSqrtM1);
    }
    if (fe_isnegative(h.X) != (s[31] >> 7))
    {
      if (!fe_isnonzero(h.X))
        return -1;
      fe_neg(h.X, h.X);
    }
    fe_mul(h.T, h.X, h.Y);
    return 0;
  }

  void ge_p2_0(GeP2 &h)
  {
    fe_0(h.X);
    fe_1(h.Y);
    fe_1(h.Z);
  }

  void ge_p3_0(GeP3 &h)
  {
    fe_0(h.X);
    fe_1(h.Y);
    fe_1(h.Z);
    fe_0(h.T);
  }

  void ge_p3_to_p2(GeP2 &r, const GeP3 &p)
  {
    fe_copy(r.X, p.X);
    fe_copy(r.Y, p.Y);
    fe_copy(r.Z, p.Z);
  }

  void ge_p3_to_cached(GeCached &r, const GeP3 &p)
  {
    fe_add(r.YplusX, p.Y, p.X);
    fe_sub(r.YminusX, p.Y, p.X);
    fe_copy(r.Z, p.Z);
    fe_mul(r.T2d, p.T, kFeD2);
  }

  void ge_p1p1_to_p2(GeP2 &r, const GeP1P1 &p)
  {
    fe_mul(r.X, p.X, p.T);
    fe_mul(r.Y, p.Y, p.Z);
    fe_mul(r.Z, p.Z, p.T);
  }

  void ge_p1p1_to_p3(GeP3 &r, const GeP1P1 &p)
  {
    fe_mul(r.X, p.X, p.T);
    fe_mul(r.Y, p.Y, p.Z);
    fe_mul(r.Z, p.Z, p.T);
    fe_mul(r.T, p.X, p.Y);
  }

  void ge_p2_dbl(GeP1P1 &r, const GeP2 &p)
  {
    Fe t0;
    fe_sq(r.X, p.X);
    fe_sq(r.Z, p.Y);
    fe_sq2(r.T, p.Z);
    fe_add(r.Y, p.X, p.Y);
    fe_sq(t0, r.Y);
    fe_add(r.Y, r.Z, r.X);
    fe_sub(r.Z, r.Z, r.X);
    fe_sub(r.X, t0, r.Y);
    fe_sub(r.T, r.T, r.Z);
  }

  void ge_add(GeP1P1 &r, const GeP3 &p, const GeCached &q)
  {
    Fe t0;
    fe_add(r.X, p.Y, p.X);
    fe_sub(r.Y, p.Y, p.X);
    fe_mul(r.Z, r.X, q.YplusX);
    fe_mul(r.Y, r.Y, q.YminusX);
    fe_mul(r.T, q.T2d, p.T);
    fe_mul(r.X, p.Z, q.Z);
    fe_add(t0, r.X, r.X);
    fe_sub(r.X, r.Z, r.Y);
    fe_add(r.Y, r.Z, r.Y);
    fe_add(r.Z, t0, r.T);
    fe_sub(r.T, t0, r.T);
  }

  void ge_sub(GeP1P1 &r, const GeP3 &p, const GeCached &q)
  {
    Fe t0;
    fe_add(r.X, p.Y, p.X);
    fe_sub(r.Y, p.Y, p.X);
    fe_mul(r.Z, r.X, q.YminusX);
    fe_mul(r.Y, r.Y, q.YplusX);
    fe_mul(r.T, q.T2d, p.T);
    fe_mul(r.X, p.Z, q.Z);
    fe_add(t0, r.X, r.X);
    fe_sub(r.X, r.Z, r.Y);
    fe_add(r.Y, r.Z, r.Y);
    fe_sub(r.Z, t0, r.T);
    fe_add(r.T, t0, r.T);
  }

  void ge_madd(GeP1P1 &r, const GeP3 &p, const GePrecomp &q)
  {
    Fe t0;
    fe_add(r.X, p.Y, p.X);
    fe_sub(r.Y, p.Y, p.X);
    fe_mul(r.Z, r.X, q.yplusx);
    fe_mul(r.Y, r.Y, q.yminusx);
    fe_mul(r.T, q.xy2d, p.T);
    fe_add(t0, p.Z, p.Z);
    fe_sub(r.X, r.Z, r.Y);
    fe_add(r.Y, r.Z, r.Y);
    fe_add(r.Z, t0, r.T);
    fe_sub(r.T, t0, r.T);
  }

  void ge_msub(GeP1P1 &r, const GeP3 &p, const GePrecomp &q)
  {
    Fe t0;
    fe_add(r.X, p.Y, p.X);
    fe_sub(r.Y, p.Y, p.X);
    fe_mul(r.Z, r.X, q.yminusx);
    fe_mul(r.Y, r.Y, q.yplusx);
    fe_mul(r.T, q.xy2d, p.T);
    fe_add(t0, p.Z, p.Z);
    fe_sub(r.X, r.Z, r.Y);
    fe_add(r.Y, r.Z, r.Y);
    fe_sub(r.Z, t0, r.T);
    fe_add(r.T, t0, r.T);
  }

  void ge_tobytes(uint8_t s[32], const GeP2 &h)
  {
    Fe recip, x, y;
    fe_invert(recip, h.Z);
    fe_mul(x, h.X, recip);
    fe_mul(y, h.Y, recip);
    Fe hy = y;
    int32_t q = (19 * hy[9] + (1 << 24)) >> 25;
    q = (hy[0] + q) >> 26;
    q = (hy[1] + q) >> 25;
    q = (hy[2] + q) >> 26;
    q = (hy[3] + q) >> 25;
    q = (hy[4] + q) >> 26;
    q = (hy[5] + q) >> 25;
    q = (hy[6] + q) >> 26;
    q = (hy[7] + q) >> 25;
    q = (hy[8] + q) >> 26;
    q = (hy[9] + q) >> 25;
    hy[0] += 19 * q;
    int32_t c0 = hy[0] >> 26;
    hy[1] += c0;
    hy[0] -= c0 << 26;
    int32_t c1 = hy[1] >> 25;
    hy[2] += c1;
    hy[1] -= c1 << 25;
    int32_t c2 = hy[2] >> 26;
    hy[3] += c2;
    hy[2] -= c2 << 26;
    int32_t c3 = hy[3] >> 25;
    hy[4] += c3;
    hy[3] -= c3 << 25;
    int32_t c4 = hy[4] >> 26;
    hy[5] += c4;
    hy[4] -= c4 << 26;
    int32_t c5 = hy[5] >> 25;
    hy[6] += c5;
    hy[5] -= c5 << 25;
    int32_t c6 = hy[6] >> 26;
    hy[7] += c6;
    hy[6] -= c6 << 26;
    int32_t c7 = hy[7] >> 25;
    hy[8] += c7;
    hy[7] -= c7 << 25;
    int32_t c8 = hy[8] >> 26;
    hy[9] += c8;
    hy[8] -= c8 << 26;
    int32_t c9 = hy[9] >> 25;
    hy[9] -= c9 << 25;
    s[0] = static_cast<uint8_t>(hy[0]);
    s[1] = static_cast<uint8_t>(hy[0] >> 8);
    s[2] = static_cast<uint8_t>(hy[0] >> 16);
    s[3] = static_cast<uint8_t>((hy[0] >> 24) | (hy[1] << 2));
    s[4] = static_cast<uint8_t>(hy[1] >> 6);
    s[5] = static_cast<uint8_t>(hy[1] >> 14);
    s[6] = static_cast<uint8_t>((hy[1] >> 22) | (hy[2] << 3));
    s[7] = static_cast<uint8_t>(hy[2] >> 5);
    s[8] = static_cast<uint8_t>(hy[2] >> 13);
    s[9] = static_cast<uint8_t>((hy[2] >> 21) | (hy[3] << 5));
    s[10] = static_cast<uint8_t>(hy[3] >> 3);
    s[11] = static_cast<uint8_t>(hy[3] >> 11);
    s[12] = static_cast<uint8_t>((hy[3] >> 19) | (hy[4] << 6));
    s[13] = static_cast<uint8_t>(hy[4] >> 2);
    s[14] = static_cast<uint8_t>(hy[4] >> 10);
    s[15] = static_cast<uint8_t>(hy[4] >> 18);
    s[16] = static_cast<uint8_t>(hy[5]);
    s[17] = static_cast<uint8_t>(hy[5] >> 8);
    s[18] = static_cast<uint8_t>(hy[5] >> 16);
    s[19] = static_cast<uint8_t>((hy[5] >> 24) | (hy[6] << 1));
    s[20] = static_cast<uint8_t>(hy[6] >> 7);
    s[21] = static_cast<uint8_t>(hy[6] >> 15);
    s[22] = static_cast<uint8_t>((hy[6] >> 23) | (hy[7] << 3));
    s[23] = static_cast<uint8_t>(hy[7] >> 5);
    s[24] = static_cast<uint8_t>(hy[7] >> 13);
    s[25] = static_cast<uint8_t>((hy[7] >> 21) | (hy[8] << 4));
    s[26] = static_cast<uint8_t>(hy[8] >> 4);
    s[27] = static_cast<uint8_t>(hy[8] >> 12);
    s[28] = static_cast<uint8_t>((hy[8] >> 20) | (hy[9] << 6));
    s[29] = static_cast<uint8_t>(hy[9] >> 2);
    s[30] = static_cast<uint8_t>(hy[9] >> 10);
    s[31] = static_cast<uint8_t>(hy[9] >> 18);
    s[31] ^= static_cast<uint8_t>(fe_isnegative(x) << 7);
  }

  // ge_p3_dbl is used internally by scalar multiplication
  void ge_p3_dbl(GeP1P1 &r, const GeP3 &p)
  {
    GeP2 q;
    ge_p3_to_p2(q, p);
    ge_p2_dbl(r, q);
  }

  // Scalar multiplication
  void ge_scalarmult_base(GeP3 &h, const uint8_t a[32])
  {
    signed char e[64];
    signed char carry;
    GeP1P1 r;
    GeP2 s;
    GePrecomp t;

    for (int i = 0; i < 32; ++i)
    {
      e[2 * i + 0] = static_cast<signed char>((a[i] >> 0) & 15);
      e[2 * i + 1] = static_cast<signed char>((a[i] >> 4) & 15);
    }

    carry = 0;
    for (int i = 0; i < 63; ++i)
    {
      e[i] = static_cast<signed char>(e[i] + carry);
      carry = (e[i] + 8) >> 4;
      e[i] = static_cast<signed char>(e[i] - (carry << 4));
    }
    e[63] = static_cast<signed char>(e[63] + carry);

    ge_p3_0(h);
    for (int i = 1; i < 64; i += 2)
    {
      int b = e[i];
      unsigned char bneg = static_cast<unsigned char>(-(b < 0));
      unsigned char babs = static_cast<unsigned char>(b - (((-bneg) & b) << 1));
      ge_precomp_0(t);
      auto cmov_precomp = [](GePrecomp &tt, const GePrecomp &u, unsigned char bb)
      {
        fe_cmov(tt.yplusx, u.yplusx, bb);
        fe_cmov(tt.yminusx, u.yminusx, bb);
        fe_cmov(tt.xy2d, u.xy2d, bb);
      };
      cmov_precomp(t, kGeBase[i / 2][0], static_cast<unsigned char>(babs == 1));
      cmov_precomp(t, kGeBase[i / 2][1], static_cast<unsigned char>(babs == 2));
      cmov_precomp(t, kGeBase[i / 2][2], static_cast<unsigned char>(babs == 3));
      cmov_precomp(t, kGeBase[i / 2][3], static_cast<unsigned char>(babs == 4));
      cmov_precomp(t, kGeBase[i / 2][4], static_cast<unsigned char>(babs == 5));
      cmov_precomp(t, kGeBase[i / 2][5], static_cast<unsigned char>(babs == 6));
      cmov_precomp(t, kGeBase[i / 2][6], static_cast<unsigned char>(babs == 7));
      cmov_precomp(t, kGeBase[i / 2][7], static_cast<unsigned char>(babs == 8));
      GePrecomp minust;
      fe_copy(minust.yplusx, t.yminusx);
      fe_copy(minust.yminusx, t.yplusx);
      fe_neg(minust.xy2d, t.xy2d);
      cmov_precomp(t, minust, bneg);
      ge_madd(r, h, t);
      ge_p1p1_to_p3(h, r);
    }

    ge_p3_dbl(r, h);
    ge_p1p1_to_p2(s, r);
    ge_p2_dbl(r, s);
    ge_p1p1_to_p2(s, r);
    ge_p2_dbl(r, s);
    ge_p1p1_to_p2(s, r);
    ge_p2_dbl(r, s);
    ge_p1p1_to_p3(h, r);

    for (int i = 0; i < 64; i += 2)
    {
      int b = e[i];
      unsigned char bneg = static_cast<unsigned char>(-(b < 0));
      unsigned char babs = static_cast<unsigned char>(b - (((-bneg) & b) << 1));
      ge_precomp_0(t);
      auto cmov_precomp = [](GePrecomp &tt, const GePrecomp &u, unsigned char bb)
      {
        fe_cmov(tt.yplusx, u.yplusx, bb);
        fe_cmov(tt.yminusx, u.yminusx, bb);
        fe_cmov(tt.xy2d, u.xy2d, bb);
      };
      cmov_precomp(t, kGeBase[i / 2][0], static_cast<unsigned char>(babs == 1));
      cmov_precomp(t, kGeBase[i / 2][1], static_cast<unsigned char>(babs == 2));
      cmov_precomp(t, kGeBase[i / 2][2], static_cast<unsigned char>(babs == 3));
      cmov_precomp(t, kGeBase[i / 2][3], static_cast<unsigned char>(babs == 4));
      cmov_precomp(t, kGeBase[i / 2][4], static_cast<unsigned char>(babs == 5));
      cmov_precomp(t, kGeBase[i / 2][5], static_cast<unsigned char>(babs == 6));
      cmov_precomp(t, kGeBase[i / 2][6], static_cast<unsigned char>(babs == 7));
      cmov_precomp(t, kGeBase[i / 2][7], static_cast<unsigned char>(babs == 8));
      GePrecomp minust;
      fe_copy(minust.yplusx, t.yminusx);
      fe_copy(minust.yminusx, t.yplusx);
      fe_neg(minust.xy2d, t.xy2d);
      cmov_precomp(t, minust, bneg);
      ge_madd(r, h, t);
      ge_p1p1_to_p3(h, r);
    }
  }

  void ge_scalarmult(GeP2 &r, const uint8_t a[32], const GeP3 &A)
  {
    signed char e[64];
    int carry, carry2;
    GeCached Ai[8];
    GeP1P1 t;
    GeP3 u;

    carry = 0;
    for (int i = 0; i < 31; ++i)
    {
      carry += a[i];
      carry2 = (carry + 8) >> 4;
      e[2 * i] = static_cast<signed char>(carry - (carry2 << 4));
      carry = (carry2 + 8) >> 4;
      e[2 * i + 1] = static_cast<signed char>(carry2 - (carry << 4));
    }
    carry += a[31];
    carry2 = (carry + 8) >> 4;
    e[62] = static_cast<signed char>(carry - (carry2 << 4));
    e[63] = static_cast<signed char>(carry2);

    ge_p3_to_cached(Ai[0], A);
    for (int i = 0; i < 7; ++i)
    {
      ge_add(t, A, Ai[i]);
      ge_p1p1_to_p3(u, t);
      ge_p3_to_cached(Ai[i + 1], u);
    }

    ge_p2_0(r);
    for (int i = 63; i >= 0; --i)
    {
      signed char b = e[i];
      unsigned char bneg = static_cast<unsigned char>(-(b < 0));
      unsigned char babs = static_cast<unsigned char>(b - (((-bneg) & b) << 1));

      GeCached cur;
      Fe minusT2d;
      ge_p2_dbl(t, r);
      ge_p1p1_to_p2(r, t);
      ge_p2_dbl(t, r);
      ge_p1p1_to_p2(r, t);
      ge_p2_dbl(t, r);
      ge_p1p1_to_p2(r, t);
      ge_p2_dbl(t, r);
      ge_p1p1_to_p3(u, t);

      fe_1(cur.YplusX);
      fe_1(cur.YminusX);
      fe_1(cur.Z);
      fe_0(cur.T2d);
      auto cmov_cached = [](GeCached &ct, const GeCached &cu, unsigned char cb)
      {
        fe_cmov(ct.YplusX, cu.YplusX, cb);
        fe_cmov(ct.YminusX, cu.YminusX, cb);
        fe_cmov(ct.Z, cu.Z, cb);
        fe_cmov(ct.T2d, cu.T2d, cb);
      };
      cmov_cached(cur, Ai[0], static_cast<unsigned char>(babs == 1));
      cmov_cached(cur, Ai[1], static_cast<unsigned char>(babs == 2));
      cmov_cached(cur, Ai[2], static_cast<unsigned char>(babs == 3));
      cmov_cached(cur, Ai[3], static_cast<unsigned char>(babs == 4));
      cmov_cached(cur, Ai[4], static_cast<unsigned char>(babs == 5));
      cmov_cached(cur, Ai[5], static_cast<unsigned char>(babs == 6));
      cmov_cached(cur, Ai[6], static_cast<unsigned char>(babs == 7));
      cmov_cached(cur, Ai[7], static_cast<unsigned char>(babs == 8));

      fe_copy(minusT2d, cur.YminusX);
      fe_cmov(cur.YminusX, cur.YplusX, 1);
      fe_copy(cur.YplusX, minusT2d);
      fe_neg(cur.T2d, cur.T2d);
      cmov_cached(cur, cur, static_cast<unsigned char>(1 - bneg));

      ge_add(t, u, cur);
      ge_p1p1_to_p2(r, t);
    }
  }

  void ge_double_scalarmult_base_vartime(GeP2 &r, const uint8_t a[32], const GeP3 &A, const uint8_t b[32])
  {
    signed char aslide[256], bslide[256];
    GePrecomp Ai[8];
    GeP1P1 t;
    GeP3 u;

    for (int i = 0; i < 256; ++i)
    {
      aslide[i] = static_cast<signed char>(1 & (a[i >> 3] >> (i & 7)));
      bslide[i] = static_cast<signed char>(1 & (b[i >> 3] >> (i & 7)));
    }
    for (int i = 0; i < 256; ++i)
    {
      if (aslide[i])
      {
        for (int m = 1; m <= 6 && i + m < 256; ++m)
        {
          if (aslide[i + m])
          {
            if (aslide[i] + (aslide[i + m] << m) <= 15)
            {
              aslide[i] = static_cast<signed char>(aslide[i] + (aslide[i + m] << m));
              aslide[i + m] = 0;
            }
            else if (aslide[i] - (aslide[i + m] << m) >= -15)
            {
              aslide[i] = static_cast<signed char>(aslide[i] - (aslide[i + m] << m));
              for (int k = i + m; k < 256; ++k)
              {
                if (!aslide[k])
                {
                  aslide[k] = 1;
                  break;
                }
                aslide[k] = 0;
              }
            }
            else
              break;
          }
        }
      }
      if (bslide[i])
      {
        for (int m = 1; m <= 6 && i + m < 256; ++m)
        {
          if (bslide[i + m])
          {
            if (bslide[i] + (bslide[i + m] << m) <= 15)
            {
              bslide[i] = static_cast<signed char>(bslide[i] + (bslide[i + m] << m));
              bslide[i + m] = 0;
            }
            else if (bslide[i] - (bslide[i + m] << m) >= -15)
            {
              bslide[i] = static_cast<signed char>(bslide[i] - (bslide[i + m] << m));
              for (int k = i + m; k < 256; ++k)
              {
                if (!bslide[k])
                {
                  bslide[k] = 1;
                  break;
                }
                bslide[k] = 0;
              }
            }
            else
              break;
          }
        }
      }
    }

    GeCached Ac;
    ge_p3_to_cached(Ac, A);
    Ai[0].yplusx = Ac.YplusX;
    Ai[0].yminusx = Ac.YminusX;
    Ai[0].xy2d = Ac.T2d;
    ge_p3_dbl(t, A);
    ge_p1p1_to_p3(u, t);
    ge_p3_to_cached(Ac, u);
    Ai[1].yplusx = Ac.YplusX;
    Ai[1].yminusx = Ac.YminusX;
    Ai[1].xy2d = Ac.T2d;
    ge_add(t, u, Ac);
    ge_p1p1_to_p3(u, t);
    ge_p3_to_cached(Ac, u);
    Ai[2].yplusx = Ac.YplusX;
    Ai[2].yminusx = Ac.YminusX;
    Ai[2].xy2d = Ac.T2d;
    ge_add(t, u, Ac);
    ge_p1p1_to_p3(u, t);
    ge_p3_to_cached(Ac, u);
    Ai[3].yplusx = Ac.YplusX;
    Ai[3].yminusx = Ac.YminusX;
    Ai[3].xy2d = Ac.T2d;
    ge_add(t, u, Ac);
    ge_p1p1_to_p3(u, t);
    ge_p3_to_cached(Ac, u);
    Ai[4].yplusx = Ac.YplusX;
    Ai[4].yminusx = Ac.YminusX;
    Ai[4].xy2d = Ac.T2d;
    ge_add(t, u, Ac);
    ge_p1p1_to_p3(u, t);
    ge_p3_to_cached(Ac, u);
    Ai[5].yplusx = Ac.YplusX;
    Ai[5].yminusx = Ac.YminusX;
    Ai[5].xy2d = Ac.T2d;
    ge_add(t, u, Ac);
    ge_p1p1_to_p3(u, t);
    ge_p3_to_cached(Ac, u);
    Ai[6].yplusx = Ac.YplusX;
    Ai[6].yminusx = Ac.YminusX;
    Ai[6].xy2d = Ac.T2d;
    ge_add(t, u, Ac);
    ge_p1p1_to_p3(u, t);
    ge_p3_to_cached(Ac, u);
    Ai[7].yplusx = Ac.YplusX;
    Ai[7].yminusx = Ac.YminusX;
    Ai[7].xy2d = Ac.T2d;

    ge_p2_0(r);
    int i;
    for (i = 255; i >= 0; --i)
    {
      if (aslide[i] || bslide[i])
        break;
    }
    for (; i >= 0; --i)
    {
      ge_p2_dbl(t, r);
      if (aslide[i] > 0)
      {
        ge_p1p1_to_p3(u, t);
        ge_madd(t, u, Ai[aslide[i] / 2]);
      }
      else if (aslide[i] < 0)
      {
        ge_p1p1_to_p3(u, t);
        ge_msub(t, u, Ai[(-aslide[i]) / 2]);
      }
      if (bslide[i] > 0)
      {
        ge_p1p1_to_p3(u, t);
        ge_madd(t, u, kGeBase[bslide[i] / 2][0]);
      }
      else if (bslide[i] < 0)
      {
        ge_p1p1_to_p3(u, t);
        ge_msub(t, u, kGeBase[(-bslide[i]) / 2][0]);
      }
      ge_p1p1_to_p2(r, t);
    }
  }

  void ge_mul8(GeP1P1 &r, const GeP2 &t)
  {
    GeP2 u;
    ge_p2_dbl(r, t);
    ge_p1p1_to_p2(u, r);
    ge_p2_dbl(r, u);
    ge_p1p1_to_p2(u, r);
    ge_p2_dbl(r, u);
  }

  void ge_fromfe_frombytes_vartime(GeP2 &r, const uint8_t s[32])
  {
    Fe u, v, w, x, y, z;
    unsigned char sign;

    int64_t h0 = static_cast<int64_t>(load_4(s));
    int64_t h1 = static_cast<int64_t>(load_3(s + 4)) << 6;
    int64_t h2 = static_cast<int64_t>(load_3(s + 7)) << 5;
    int64_t h3 = static_cast<int64_t>(load_3(s + 10)) << 3;
    int64_t h4 = static_cast<int64_t>(load_3(s + 13)) << 2;
    int64_t h5 = static_cast<int64_t>(load_4(s + 16));
    int64_t h6 = static_cast<int64_t>(load_3(s + 20)) << 7;
    int64_t h7 = static_cast<int64_t>(load_3(s + 23)) << 5;
    int64_t h8 = static_cast<int64_t>(load_3(s + 26)) << 4;
    int64_t h9 = static_cast<int64_t>(load_3(s + 29)) << 2;

    int64_t c9 = (h9 + (static_cast<int64_t>(1) << 24)) >> 25;
    h0 += c9 * 19;
    h9 -= c9 << 25;
    int64_t c1 = (h1 + (static_cast<int64_t>(1) << 24)) >> 25;
    h2 += c1;
    h1 -= c1 << 25;
    int64_t c3 = (h3 + (static_cast<int64_t>(1) << 24)) >> 25;
    h4 += c3;
    h3 -= c3 << 25;
    int64_t c5 = (h5 + (static_cast<int64_t>(1) << 24)) >> 25;
    h6 += c5;
    h5 -= c5 << 25;
    int64_t c7 = (h7 + (static_cast<int64_t>(1) << 24)) >> 25;
    h8 += c7;
    h7 -= c7 << 25;
    int64_t c0 = (h0 + (static_cast<int64_t>(1) << 25)) >> 26;
    h1 += c0;
    h0 -= c0 << 26;
    int64_t c2 = (h2 + (static_cast<int64_t>(1) << 25)) >> 26;
    h3 += c2;
    h2 -= c2 << 26;
    int64_t c4 = (h4 + (static_cast<int64_t>(1) << 25)) >> 26;
    h5 += c4;
    h4 -= c4 << 26;
    int64_t c6 = (h6 + (static_cast<int64_t>(1) << 25)) >> 26;
    h7 += c6;
    h6 -= c6 << 26;
    int64_t c8 = (h8 + (static_cast<int64_t>(1) << 25)) >> 26;
    h9 += c8;
    h8 -= c8 << 26;

    u[0] = static_cast<int32_t>(h0);
    u[1] = static_cast<int32_t>(h1);
    u[2] = static_cast<int32_t>(h2);
    u[3] = static_cast<int32_t>(h3);
    u[4] = static_cast<int32_t>(h4);
    u[5] = static_cast<int32_t>(h5);
    u[6] = static_cast<int32_t>(h6);
    u[7] = static_cast<int32_t>(h7);
    u[8] = static_cast<int32_t>(h8);
    u[9] = static_cast<int32_t>(h9);

    static const Fe kFeMa = {-486662, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    static const Fe kFeMa2 = {-1272118, -262, 0, 0, 0, 0, 0, 0, 0, 0};
    static const Fe kFeFffb1 = {-39696837, -3541, 0, 0, 0, 0, 0, 0, 0, 0};
    static const Fe kFeFffb2 = {22115116, -5555837, 443, 0, 0, 0, 0, 0, 0, 0};
    static const Fe kFeFffb3 = {79385674, 7082, 0, 0, 0, 0, 0, 0, 0, 0};
    static const Fe kFeFffb4 = {-44230232, -16667520, 531, 0, 0, 0, 0, 0, 0, 0};

    fe_sq2(v, u);
    fe_1(w);
    fe_add(w, v, w);
    fe_sq(x, w);
    fe_mul(y, kFeMa2, v);
    fe_add(x, x, y);
    fe_divpowm1(r.X, w, x);
    fe_sq(y, r.X);
    fe_mul(x, y, x);
    fe_sub(y, w, x);
    fe_copy(z, kFeMa);

    if (fe_isnonzero(y))
    {
      fe_add(y, w, x);
      if (fe_isnonzero(y))
      {
        sign = 1;
        goto negative;
      }
      else
      {
        fe_mul(r.X, r.X, kFeFffb1);
      }
    }
    else
    {
      fe_mul(r.X, r.X, kFeFffb2);
    }
    fe_mul(r.X, r.X, u);
    fe_mul(z, z, v);
    sign = 0;
    goto setsign;

  negative:
    fe_mul(x, x, kFeSqrtM1);
    fe_sub(y, w, x);
    if (fe_isnonzero(y))
    {
      fe_add(y, w, x);
      fe_mul(r.X, r.X, kFeFffb3);
    }
    else
    {
      fe_mul(r.X, r.X, kFeFffb4);
    }
    sign = 1;

  setsign:
    if (fe_isnegative(r.X) != sign)
    {
      fe_neg(r.X, r.X);
    }
    fe_add(r.Z, z, w);
    fe_sub(r.Y, z, w);
    fe_mul(r.X, r.X, r.Z);
  }

} // namespace crypto::ed25519

#pragma GCC diagnostic pop