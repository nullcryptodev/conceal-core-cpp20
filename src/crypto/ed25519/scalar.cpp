#include "scalar.h"
#include <cstdint>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wsign-conversion"

namespace crypto::ed25519
{

  namespace
  {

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

    // l = 2^252 + 27742317777372353535851937790883648493
    // Barrett reduction constants for mod l
    constexpr int64_t kReduceCoeff0 = 666643;
    constexpr int64_t kReduceCoeff1 = 470296;
    constexpr int64_t kReduceCoeff2 = 654183;
    constexpr int64_t kReduceCoeff3 = -997805;
    constexpr int64_t kReduceCoeff4 = 136657;
    constexpr int64_t kReduceCoeff5 = -683901;

  } // namespace

  void sc_reduce(uint8_t s[32])
  {
    int64_t s0 = 2097151 & load_3(s);
    int64_t s1 = 2097151 & (load_4(s + 2) >> 5);
    int64_t s2 = 2097151 & (load_3(s + 5) >> 2);
    int64_t s3 = 2097151 & (load_4(s + 7) >> 7);
    int64_t s4 = 2097151 & (load_4(s + 10) >> 4);
    int64_t s5 = 2097151 & (load_3(s + 13) >> 1);
    int64_t s6 = 2097151 & (load_4(s + 15) >> 6);
    int64_t s7 = 2097151 & (load_3(s + 18) >> 3);
    int64_t s8 = 2097151 & load_3(s + 21);
    int64_t s9 = 2097151 & (load_4(s + 23) >> 5);
    int64_t s10 = 2097151 & (load_3(s + 26) >> 2);
    int64_t s11 = 2097151 & (load_4(s + 28) >> 7);
    int64_t s12 = 2097151 & (load_4(s + 31) >> 4);
    int64_t s13 = 2097151 & (load_3(s + 34) >> 1);
    int64_t s14 = 2097151 & (load_4(s + 36) >> 6);
    int64_t s15 = 2097151 & (load_3(s + 39) >> 3);
    int64_t s16 = 2097151 & load_3(s + 42);
    int64_t s17 = 2097151 & (load_4(s + 44) >> 5);
    int64_t s18 = 2097151 & (load_3(s + 47) >> 2);
    int64_t s19 = 2097151 & (load_4(s + 49) >> 7);
    int64_t s20 = 2097151 & (load_4(s + 52) >> 4);
    int64_t s21 = 2097151 & (load_3(s + 55) >> 1);
    int64_t s22 = 2097151 & (load_4(s + 57) >> 6);
    int64_t s23 = (load_4(s + 60) >> 3);

    int64_t carry0, carry1, carry2, carry3, carry4, carry5, carry6,
        carry7, carry8, carry9, carry10, carry11, carry12,
        carry13, carry14, carry15, carry16;

    s11 += s23 * kReduceCoeff0;
    s12 += s23 * kReduceCoeff1;
    s13 += s23 * kReduceCoeff2;
    s14 -= s23 * kReduceCoeff3;
    s15 += s23 * kReduceCoeff4;
    s16 -= s23 * kReduceCoeff5;

    s10 += s22 * kReduceCoeff0;
    s11 += s22 * kReduceCoeff1;
    s12 += s22 * kReduceCoeff2;
    s13 -= s22 * kReduceCoeff3;
    s14 += s22 * kReduceCoeff4;
    s15 -= s22 * kReduceCoeff5;

    s9 += s21 * kReduceCoeff0;
    s10 += s21 * kReduceCoeff1;
    s11 += s21 * kReduceCoeff2;
    s12 -= s21 * kReduceCoeff3;
    s13 += s21 * kReduceCoeff4;
    s14 -= s21 * kReduceCoeff5;

    s8 += s20 * kReduceCoeff0;
    s9 += s20 * kReduceCoeff1;
    s10 += s20 * kReduceCoeff2;
    s11 -= s20 * kReduceCoeff3;
    s12 += s20 * kReduceCoeff4;
    s13 -= s20 * kReduceCoeff5;

    s7 += s19 * kReduceCoeff0;
    s8 += s19 * kReduceCoeff1;
    s9 += s19 * kReduceCoeff2;
    s10 -= s19 * kReduceCoeff3;
    s11 += s19 * kReduceCoeff4;
    s12 -= s19 * kReduceCoeff5;

    s6 += s18 * kReduceCoeff0;
    s7 += s18 * kReduceCoeff1;
    s8 += s18 * kReduceCoeff2;
    s9 -= s18 * kReduceCoeff3;
    s10 += s18 * kReduceCoeff4;
    s11 -= s18 * kReduceCoeff5;

    carry6 = (s6 + (1 << 20)) >> 21;
    s7 += carry6;
    s6 -= carry6 << 21;
    carry8 = (s8 + (1 << 20)) >> 21;
    s9 += carry8;
    s8 -= carry8 << 21;
    carry10 = (s10 + (1 << 20)) >> 21;
    s11 += carry10;
    s10 -= carry10 << 21;
    carry12 = (s12 + (1 << 20)) >> 21;
    s13 += carry12;
    s12 -= carry12 << 21;
    carry14 = (s14 + (1 << 20)) >> 21;
    s15 += carry14;
    s14 -= carry14 << 21;
    carry16 = (s16 + (1 << 20)) >> 21;
    s17 += carry16;
    s16 -= carry16 << 21;

    carry7 = (s7 + (1 << 20)) >> 21;
    s8 += carry7;
    s7 -= carry7 << 21;
    carry9 = (s9 + (1 << 20)) >> 21;
    s10 += carry9;
    s9 -= carry9 << 21;
    carry11 = (s11 + (1 << 20)) >> 21;
    s12 += carry11;
    s11 -= carry11 << 21;
    carry13 = (s13 + (1 << 20)) >> 21;
    s14 += carry13;
    s13 -= carry13 << 21;
    carry15 = (s15 + (1 << 20)) >> 21;
    s16 += carry15;
    s15 -= carry15 << 21;

    s5 += s17 * kReduceCoeff0;
    s6 += s17 * kReduceCoeff1;
    s7 += s17 * kReduceCoeff2;
    s8 -= s17 * kReduceCoeff3;
    s9 += s17 * kReduceCoeff4;
    s10 -= s17 * kReduceCoeff5;

    s4 += s16 * kReduceCoeff0;
    s5 += s16 * kReduceCoeff1;
    s6 += s16 * kReduceCoeff2;
    s7 -= s16 * kReduceCoeff3;
    s8 += s16 * kReduceCoeff4;
    s9 -= s16 * kReduceCoeff5;

    s3 += s15 * kReduceCoeff0;
    s4 += s15 * kReduceCoeff1;
    s5 += s15 * kReduceCoeff2;
    s6 -= s15 * kReduceCoeff3;
    s7 += s15 * kReduceCoeff4;
    s8 -= s15 * kReduceCoeff5;

    s2 += s14 * kReduceCoeff0;
    s3 += s14 * kReduceCoeff1;
    s4 += s14 * kReduceCoeff2;
    s5 -= s14 * kReduceCoeff3;
    s6 += s14 * kReduceCoeff4;
    s7 -= s14 * kReduceCoeff5;

    s1 += s13 * kReduceCoeff0;
    s2 += s13 * kReduceCoeff1;
    s3 += s13 * kReduceCoeff2;
    s4 -= s13 * kReduceCoeff3;
    s5 += s13 * kReduceCoeff4;
    s6 -= s13 * kReduceCoeff5;

    s0 += s12 * kReduceCoeff0;
    s1 += s12 * kReduceCoeff1;
    s2 += s12 * kReduceCoeff2;
    s3 -= s12 * kReduceCoeff3;
    s4 += s12 * kReduceCoeff4;
    s5 -= s12 * kReduceCoeff5;
    s12 = 0;

    carry0 = (s0 + (1 << 20)) >> 21;
    s1 += carry0;
    s0 -= carry0 << 21;
    carry2 = (s2 + (1 << 20)) >> 21;
    s3 += carry2;
    s2 -= carry2 << 21;
    carry4 = (s4 + (1 << 20)) >> 21;
    s5 += carry4;
    s4 -= carry4 << 21;
    carry6 = (s6 + (1 << 20)) >> 21;
    s7 += carry6;
    s6 -= carry6 << 21;
    carry8 = (s8 + (1 << 20)) >> 21;
    s9 += carry8;
    s8 -= carry8 << 21;
    carry10 = (s10 + (1 << 20)) >> 21;
    s11 += carry10;
    s10 -= carry10 << 21;

    carry1 = (s1 + (1 << 20)) >> 21;
    s2 += carry1;
    s1 -= carry1 << 21;
    carry3 = (s3 + (1 << 20)) >> 21;
    s4 += carry3;
    s3 -= carry3 << 21;
    carry5 = (s5 + (1 << 20)) >> 21;
    s6 += carry5;
    s5 -= carry5 << 21;
    carry7 = (s7 + (1 << 20)) >> 21;
    s8 += carry7;
    s7 -= carry7 << 21;
    carry9 = (s9 + (1 << 20)) >> 21;
    s10 += carry9;
    s9 -= carry9 << 21;
    carry11 = (s11 + (1 << 20)) >> 21;
    s12 += carry11;
    s11 -= carry11 << 21;

    s0 += s12 * kReduceCoeff0;
    s1 += s12 * kReduceCoeff1;
    s2 += s12 * kReduceCoeff2;
    s3 -= s12 * kReduceCoeff3;
    s4 += s12 * kReduceCoeff4;
    s5 -= s12 * kReduceCoeff5;
    s12 = 0;

    carry0 = s0 >> 21;
    s1 += carry0;
    s0 -= carry0 << 21;
    carry1 = s1 >> 21;
    s2 += carry1;
    s1 -= carry1 << 21;
    carry2 = s2 >> 21;
    s3 += carry2;
    s2 -= carry2 << 21;
    carry3 = s3 >> 21;
    s4 += carry3;
    s3 -= carry3 << 21;
    carry4 = s4 >> 21;
    s5 += carry4;
    s4 -= carry4 << 21;
    carry5 = s5 >> 21;
    s6 += carry5;
    s5 -= carry5 << 21;
    carry6 = s6 >> 21;
    s7 += carry6;
    s6 -= carry6 << 21;
    carry7 = s7 >> 21;
    s8 += carry7;
    s7 -= carry7 << 21;
    carry8 = s8 >> 21;
    s9 += carry8;
    s8 -= carry8 << 21;
    carry9 = s9 >> 21;
    s10 += carry9;
    s9 -= carry9 << 21;
    carry10 = s10 >> 21;
    s11 += carry10;
    s10 -= carry10 << 21;
    carry11 = s11 >> 21;
    s12 += carry11;
    s11 -= carry11 << 21;

    s0 += s12 * kReduceCoeff0;
    s1 += s12 * kReduceCoeff1;
    s2 += s12 * kReduceCoeff2;
    s3 -= s12 * kReduceCoeff3;
    s4 += s12 * kReduceCoeff4;
    s5 -= s12 * kReduceCoeff5;

    carry0 = s0 >> 21;
    s1 += carry0;
    s0 -= carry0 << 21;
    carry1 = s1 >> 21;
    s2 += carry1;
    s1 -= carry1 << 21;
    carry2 = s2 >> 21;
    s3 += carry2;
    s2 -= carry2 << 21;
    carry3 = s3 >> 21;
    s4 += carry3;
    s3 -= carry3 << 21;
    carry4 = s4 >> 21;
    s5 += carry4;
    s4 -= carry4 << 21;
    carry5 = s5 >> 21;
    s6 += carry5;
    s5 -= carry5 << 21;
    carry6 = s6 >> 21;
    s7 += carry6;
    s6 -= carry6 << 21;
    carry7 = s7 >> 21;
    s8 += carry7;
    s7 -= carry7 << 21;
    carry8 = s8 >> 21;
    s9 += carry8;
    s8 -= carry8 << 21;
    carry9 = s9 >> 21;
    s10 += carry9;
    s9 -= carry9 << 21;
    carry10 = s10 >> 21;
    s11 += carry10;
    s10 -= carry10 << 21;

    s[0] = static_cast<uint8_t>(s0);
    s[1] = static_cast<uint8_t>(s0 >> 8);
    s[2] = static_cast<uint8_t>((s0 >> 16) | (s1 << 5));
    s[3] = static_cast<uint8_t>(s1 >> 3);
    s[4] = static_cast<uint8_t>(s1 >> 11);
    s[5] = static_cast<uint8_t>((s1 >> 19) | (s2 << 2));
    s[6] = static_cast<uint8_t>(s2 >> 6);
    s[7] = static_cast<uint8_t>((s2 >> 14) | (s3 << 7));
    s[8] = static_cast<uint8_t>(s3 >> 1);
    s[9] = static_cast<uint8_t>(s3 >> 9);
    s[10] = static_cast<uint8_t>((s3 >> 17) | (s4 << 4));
    s[11] = static_cast<uint8_t>(s4 >> 4);
    s[12] = static_cast<uint8_t>(s4 >> 12);
    s[13] = static_cast<uint8_t>((s4 >> 20) | (s5 << 1));
    s[14] = static_cast<uint8_t>(s5 >> 7);
    s[15] = static_cast<uint8_t>((s5 >> 15) | (s6 << 6));
    s[16] = static_cast<uint8_t>(s6 >> 2);
    s[17] = static_cast<uint8_t>(s6 >> 10);
    s[18] = static_cast<uint8_t>((s6 >> 18) | (s7 << 3));
    s[19] = static_cast<uint8_t>(s7 >> 5);
    s[20] = static_cast<uint8_t>(s7 >> 13);
    s[21] = static_cast<uint8_t>(s8);
    s[22] = static_cast<uint8_t>(s8 >> 8);
    s[23] = static_cast<uint8_t>((s8 >> 16) | (s9 << 5));
    s[24] = static_cast<uint8_t>(s9 >> 3);
    s[25] = static_cast<uint8_t>(s9 >> 11);
    s[26] = static_cast<uint8_t>((s9 >> 19) | (s10 << 2));
    s[27] = static_cast<uint8_t>(s10 >> 6);
    s[28] = static_cast<uint8_t>((s10 >> 14) | (s11 << 7));
    s[29] = static_cast<uint8_t>(s11 >> 1);
    s[30] = static_cast<uint8_t>(s11 >> 9);
    s[31] = static_cast<uint8_t>(s11 >> 17);
  }

  void sc_reduce32(uint8_t s[32])
  {
    int64_t s0 = 2097151 & load_3(s);
    int64_t s1 = 2097151 & (load_4(s + 2) >> 5);
    int64_t s2 = 2097151 & (load_3(s + 5) >> 2);
    int64_t s3 = 2097151 & (load_4(s + 7) >> 7);
    int64_t s4 = 2097151 & (load_4(s + 10) >> 4);
    int64_t s5 = 2097151 & (load_3(s + 13) >> 1);
    int64_t s6 = 2097151 & (load_4(s + 15) >> 6);
    int64_t s7 = 2097151 & (load_3(s + 18) >> 3);
    int64_t s8 = 2097151 & load_3(s + 21);
    int64_t s9 = 2097151 & (load_4(s + 23) >> 5);
    int64_t s10 = 2097151 & (load_3(s + 26) >> 2);
    int64_t s11 = (load_4(s + 28) >> 7);
    int64_t s12 = 0;

    int64_t carry0, carry1, carry2, carry3, carry4, carry5,
        carry6, carry7, carry8, carry9, carry10, carry11;

    carry0 = (s0 + (1 << 20)) >> 21;
    s1 += carry0;
    s0 -= carry0 << 21;
    carry2 = (s2 + (1 << 20)) >> 21;
    s3 += carry2;
    s2 -= carry2 << 21;
    carry4 = (s4 + (1 << 20)) >> 21;
    s5 += carry4;
    s4 -= carry4 << 21;
    carry6 = (s6 + (1 << 20)) >> 21;
    s7 += carry6;
    s6 -= carry6 << 21;
    carry8 = (s8 + (1 << 20)) >> 21;
    s9 += carry8;
    s8 -= carry8 << 21;
    carry10 = (s10 + (1 << 20)) >> 21;
    s11 += carry10;
    s10 -= carry10 << 21;

    carry1 = (s1 + (1 << 20)) >> 21;
    s2 += carry1;
    s1 -= carry1 << 21;
    carry3 = (s3 + (1 << 20)) >> 21;
    s4 += carry3;
    s3 -= carry3 << 21;
    carry5 = (s5 + (1 << 20)) >> 21;
    s6 += carry5;
    s5 -= carry5 << 21;
    carry7 = (s7 + (1 << 20)) >> 21;
    s8 += carry7;
    s7 -= carry7 << 21;
    carry9 = (s9 + (1 << 20)) >> 21;
    s10 += carry9;
    s9 -= carry9 << 21;
    carry11 = (s11 + (1 << 20)) >> 21;
    s12 += carry11;
    s11 -= carry11 << 21;

    s0 += s12 * kReduceCoeff0;
    s1 += s12 * kReduceCoeff1;
    s2 += s12 * kReduceCoeff2;
    s3 -= s12 * kReduceCoeff3;
    s4 += s12 * kReduceCoeff4;
    s5 -= s12 * kReduceCoeff5;
    s12 = 0;

    carry0 = s0 >> 21;
    s1 += carry0;
    s0 -= carry0 << 21;
    carry1 = s1 >> 21;
    s2 += carry1;
    s1 -= carry1 << 21;
    carry2 = s2 >> 21;
    s3 += carry2;
    s2 -= carry2 << 21;
    carry3 = s3 >> 21;
    s4 += carry3;
    s3 -= carry3 << 21;
    carry4 = s4 >> 21;
    s5 += carry4;
    s4 -= carry4 << 21;
    carry5 = s5 >> 21;
    s6 += carry5;
    s5 -= carry5 << 21;
    carry6 = s6 >> 21;
    s7 += carry6;
    s6 -= carry6 << 21;
    carry7 = s7 >> 21;
    s8 += carry7;
    s7 -= carry7 << 21;
    carry8 = s8 >> 21;
    s9 += carry8;
    s8 -= carry8 << 21;
    carry9 = s9 >> 21;
    s10 += carry9;
    s9 -= carry9 << 21;
    carry10 = s10 >> 21;
    s11 += carry10;
    s10 -= carry10 << 21;
    carry11 = s11 >> 21;
    s12 += carry11;
    s11 -= carry11 << 21;

    s0 += s12 * kReduceCoeff0;
    s1 += s12 * kReduceCoeff1;
    s2 += s12 * kReduceCoeff2;
    s3 -= s12 * kReduceCoeff3;
    s4 += s12 * kReduceCoeff4;
    s5 -= s12 * kReduceCoeff5;

    carry0 = s0 >> 21;
    s1 += carry0;
    s0 -= carry0 << 21;
    carry1 = s1 >> 21;
    s2 += carry1;
    s1 -= carry1 << 21;
    carry2 = s2 >> 21;
    s3 += carry2;
    s2 -= carry2 << 21;
    carry3 = s3 >> 21;
    s4 += carry3;
    s3 -= carry3 << 21;
    carry4 = s4 >> 21;
    s5 += carry4;
    s4 -= carry4 << 21;
    carry5 = s5 >> 21;
    s6 += carry5;
    s5 -= carry5 << 21;
    carry6 = s6 >> 21;
    s7 += carry6;
    s6 -= carry6 << 21;
    carry7 = s7 >> 21;
    s8 += carry7;
    s7 -= carry7 << 21;
    carry8 = s8 >> 21;
    s9 += carry8;
    s8 -= carry8 << 21;
    carry9 = s9 >> 21;
    s10 += carry9;
    s9 -= carry9 << 21;
    carry10 = s10 >> 21;
    s11 += carry10;
    s10 -= carry10 << 21;

    s[0] = static_cast<uint8_t>(s0);
    s[1] = static_cast<uint8_t>(s0 >> 8);
    s[2] = static_cast<uint8_t>((s0 >> 16) | (s1 << 5));
    s[3] = static_cast<uint8_t>(s1 >> 3);
    s[4] = static_cast<uint8_t>(s1 >> 11);
    s[5] = static_cast<uint8_t>((s1 >> 19) | (s2 << 2));
    s[6] = static_cast<uint8_t>(s2 >> 6);
    s[7] = static_cast<uint8_t>((s2 >> 14) | (s3 << 7));
    s[8] = static_cast<uint8_t>(s3 >> 1);
    s[9] = static_cast<uint8_t>(s3 >> 9);
    s[10] = static_cast<uint8_t>((s3 >> 17) | (s4 << 4));
    s[11] = static_cast<uint8_t>(s4 >> 4);
    s[12] = static_cast<uint8_t>(s4 >> 12);
    s[13] = static_cast<uint8_t>((s4 >> 20) | (s5 << 1));
    s[14] = static_cast<uint8_t>(s5 >> 7);
    s[15] = static_cast<uint8_t>((s5 >> 15) | (s6 << 6));
    s[16] = static_cast<uint8_t>(s6 >> 2);
    s[17] = static_cast<uint8_t>(s6 >> 10);
    s[18] = static_cast<uint8_t>((s6 >> 18) | (s7 << 3));
    s[19] = static_cast<uint8_t>(s7 >> 5);
    s[20] = static_cast<uint8_t>(s7 >> 13);
    s[21] = static_cast<uint8_t>(s8);
    s[22] = static_cast<uint8_t>(s8 >> 8);
    s[23] = static_cast<uint8_t>((s8 >> 16) | (s9 << 5));
    s[24] = static_cast<uint8_t>(s9 >> 3);
    s[25] = static_cast<uint8_t>(s9 >> 11);
    s[26] = static_cast<uint8_t>((s9 >> 19) | (s10 << 2));
    s[27] = static_cast<uint8_t>(s10 >> 6);
    s[28] = static_cast<uint8_t>((s10 >> 14) | (s11 << 7));
    s[29] = static_cast<uint8_t>(s11 >> 1);
    s[30] = static_cast<uint8_t>(s11 >> 9);
    s[31] = static_cast<uint8_t>(s11 >> 17);
  }

  void sc_add(uint8_t r[32], const uint8_t a[32], const uint8_t b[32])
  {
    int64_t a0 = 2097151 & load_3(a);
    int64_t a1 = 2097151 & (load_4(a + 2) >> 5);
    int64_t a2 = 2097151 & (load_3(a + 5) >> 2);
    int64_t a3 = 2097151 & (load_4(a + 7) >> 7);
    int64_t a4 = 2097151 & (load_4(a + 10) >> 4);
    int64_t a5 = 2097151 & (load_3(a + 13) >> 1);
    int64_t a6 = 2097151 & (load_4(a + 15) >> 6);
    int64_t a7 = 2097151 & (load_3(a + 18) >> 3);
    int64_t a8 = 2097151 & load_3(a + 21);
    int64_t a9 = 2097151 & (load_4(a + 23) >> 5);
    int64_t a10 = 2097151 & (load_3(a + 26) >> 2);
    int64_t a11 = (load_4(a + 28) >> 7);
    int64_t b0 = 2097151 & load_3(b);
    int64_t b1 = 2097151 & (load_4(b + 2) >> 5);
    int64_t b2 = 2097151 & (load_3(b + 5) >> 2);
    int64_t b3 = 2097151 & (load_4(b + 7) >> 7);
    int64_t b4 = 2097151 & (load_4(b + 10) >> 4);
    int64_t b5 = 2097151 & (load_3(b + 13) >> 1);
    int64_t b6 = 2097151 & (load_4(b + 15) >> 6);
    int64_t b7 = 2097151 & (load_3(b + 18) >> 3);
    int64_t b8 = 2097151 & load_3(b + 21);
    int64_t b9 = 2097151 & (load_4(b + 23) >> 5);
    int64_t b10 = 2097151 & (load_3(b + 26) >> 2);
    int64_t b11 = (load_4(b + 28) >> 7);
    int64_t s0 = a0 + b0;
    int64_t s1 = a1 + b1;
    int64_t s2 = a2 + b2;
    int64_t s3 = a3 + b3;
    int64_t s4 = a4 + b4;
    int64_t s5 = a5 + b5;
    int64_t s6 = a6 + b6;
    int64_t s7 = a7 + b7;
    int64_t s8 = a8 + b8;
    int64_t s9 = a9 + b9;
    int64_t s10 = a10 + b10;
    int64_t s11 = a11 + b11;
    int64_t s12 = 0;
    int64_t carry0, carry1, carry2, carry3, carry4, carry5,
        carry6, carry7, carry8, carry9, carry10, carry11;

    carry0 = (s0 + (1 << 20)) >> 21;
    s1 += carry0;
    s0 -= carry0 << 21;
    carry2 = (s2 + (1 << 20)) >> 21;
    s3 += carry2;
    s2 -= carry2 << 21;
    carry4 = (s4 + (1 << 20)) >> 21;
    s5 += carry4;
    s4 -= carry4 << 21;
    carry6 = (s6 + (1 << 20)) >> 21;
    s7 += carry6;
    s6 -= carry6 << 21;
    carry8 = (s8 + (1 << 20)) >> 21;
    s9 += carry8;
    s8 -= carry8 << 21;
    carry10 = (s10 + (1 << 20)) >> 21;
    s11 += carry10;
    s10 -= carry10 << 21;

    carry1 = (s1 + (1 << 20)) >> 21;
    s2 += carry1;
    s1 -= carry1 << 21;
    carry3 = (s3 + (1 << 20)) >> 21;
    s4 += carry3;
    s3 -= carry3 << 21;
    carry5 = (s5 + (1 << 20)) >> 21;
    s6 += carry5;
    s5 -= carry5 << 21;
    carry7 = (s7 + (1 << 20)) >> 21;
    s8 += carry7;
    s7 -= carry7 << 21;
    carry9 = (s9 + (1 << 20)) >> 21;
    s10 += carry9;
    s9 -= carry9 << 21;
    carry11 = (s11 + (1 << 20)) >> 21;
    s12 += carry11;
    s11 -= carry11 << 21;

    s0 += s12 * kReduceCoeff0;
    s1 += s12 * kReduceCoeff1;
    s2 += s12 * kReduceCoeff2;
    s3 -= s12 * kReduceCoeff3;
    s4 += s12 * kReduceCoeff4;
    s5 -= s12 * kReduceCoeff5;
    s12 = 0;

    carry0 = s0 >> 21;
    s1 += carry0;
    s0 -= carry0 << 21;
    carry1 = s1 >> 21;
    s2 += carry1;
    s1 -= carry1 << 21;
    carry2 = s2 >> 21;
    s3 += carry2;
    s2 -= carry2 << 21;
    carry3 = s3 >> 21;
    s4 += carry3;
    s3 -= carry3 << 21;
    carry4 = s4 >> 21;
    s5 += carry4;
    s4 -= carry4 << 21;
    carry5 = s5 >> 21;
    s6 += carry5;
    s5 -= carry5 << 21;
    carry6 = s6 >> 21;
    s7 += carry6;
    s6 -= carry6 << 21;
    carry7 = s7 >> 21;
    s8 += carry7;
    s7 -= carry7 << 21;
    carry8 = s8 >> 21;
    s9 += carry8;
    s8 -= carry8 << 21;
    carry9 = s9 >> 21;
    s10 += carry9;
    s9 -= carry9 << 21;
    carry10 = s10 >> 21;
    s11 += carry10;
    s10 -= carry10 << 21;
    carry11 = s11 >> 21;
    s12 += carry11;
    s11 -= carry11 << 21;

    s0 += s12 * kReduceCoeff0;
    s1 += s12 * kReduceCoeff1;
    s2 += s12 * kReduceCoeff2;
    s3 -= s12 * kReduceCoeff3;
    s4 += s12 * kReduceCoeff4;
    s5 -= s12 * kReduceCoeff5;

    carry0 = s0 >> 21;
    s1 += carry0;
    s0 -= carry0 << 21;
    carry1 = s1 >> 21;
    s2 += carry1;
    s1 -= carry1 << 21;
    carry2 = s2 >> 21;
    s3 += carry2;
    s2 -= carry2 << 21;
    carry3 = s3 >> 21;
    s4 += carry3;
    s3 -= carry3 << 21;
    carry4 = s4 >> 21;
    s5 += carry4;
    s4 -= carry4 << 21;
    carry5 = s5 >> 21;
    s6 += carry5;
    s5 -= carry5 << 21;
    carry6 = s6 >> 21;
    s7 += carry6;
    s6 -= carry6 << 21;
    carry7 = s7 >> 21;
    s8 += carry7;
    s7 -= carry7 << 21;
    carry8 = s8 >> 21;
    s9 += carry8;
    s8 -= carry8 << 21;
    carry9 = s9 >> 21;
    s10 += carry9;
    s9 -= carry9 << 21;
    carry10 = s10 >> 21;
    s11 += carry10;
    s10 -= carry10 << 21;

    r[0] = static_cast<uint8_t>(s0);
    r[1] = static_cast<uint8_t>(s0 >> 8);
    r[2] = static_cast<uint8_t>((s0 >> 16) | (s1 << 5));
    r[3] = static_cast<uint8_t>(s1 >> 3);
    r[4] = static_cast<uint8_t>(s1 >> 11);
    r[5] = static_cast<uint8_t>((s1 >> 19) | (s2 << 2));
    r[6] = static_cast<uint8_t>(s2 >> 6);
    r[7] = static_cast<uint8_t>((s2 >> 14) | (s3 << 7));
    r[8] = static_cast<uint8_t>(s3 >> 1);
    r[9] = static_cast<uint8_t>(s3 >> 9);
    r[10] = static_cast<uint8_t>((s3 >> 17) | (s4 << 4));
    r[11] = static_cast<uint8_t>(s4 >> 4);
    r[12] = static_cast<uint8_t>(s4 >> 12);
    r[13] = static_cast<uint8_t>((s4 >> 20) | (s5 << 1));
    r[14] = static_cast<uint8_t>(s5 >> 7);
    r[15] = static_cast<uint8_t>((s5 >> 15) | (s6 << 6));
    r[16] = static_cast<uint8_t>(s6 >> 2);
    r[17] = static_cast<uint8_t>(s6 >> 10);
    r[18] = static_cast<uint8_t>((s6 >> 18) | (s7 << 3));
    r[19] = static_cast<uint8_t>(s7 >> 5);
    r[20] = static_cast<uint8_t>(s7 >> 13);
    r[21] = static_cast<uint8_t>(s8);
    r[22] = static_cast<uint8_t>(s8 >> 8);
    r[23] = static_cast<uint8_t>((s8 >> 16) | (s9 << 5));
    r[24] = static_cast<uint8_t>(s9 >> 3);
    r[25] = static_cast<uint8_t>(s9 >> 11);
    r[26] = static_cast<uint8_t>((s9 >> 19) | (s10 << 2));
    r[27] = static_cast<uint8_t>(s10 >> 6);
    r[28] = static_cast<uint8_t>((s10 >> 14) | (s11 << 7));
    r[29] = static_cast<uint8_t>(s11 >> 1);
    r[30] = static_cast<uint8_t>(s11 >> 9);
    r[31] = static_cast<uint8_t>(s11 >> 17);
  }

  void sc_sub(uint8_t r[32], const uint8_t a[32], const uint8_t b[32])
  {
    int64_t a0 = 2097151 & load_3(a);
    int64_t a1 = 2097151 & (load_4(a + 2) >> 5);
    int64_t a2 = 2097151 & (load_3(a + 5) >> 2);
    int64_t a3 = 2097151 & (load_4(a + 7) >> 7);
    int64_t a4 = 2097151 & (load_4(a + 10) >> 4);
    int64_t a5 = 2097151 & (load_3(a + 13) >> 1);
    int64_t a6 = 2097151 & (load_4(a + 15) >> 6);
    int64_t a7 = 2097151 & (load_3(a + 18) >> 3);
    int64_t a8 = 2097151 & load_3(a + 21);
    int64_t a9 = 2097151 & (load_4(a + 23) >> 5);
    int64_t a10 = 2097151 & (load_3(a + 26) >> 2);
    int64_t a11 = (load_4(a + 28) >> 7);
    int64_t b0 = 2097151 & load_3(b);
    int64_t b1 = 2097151 & (load_4(b + 2) >> 5);
    int64_t b2 = 2097151 & (load_3(b + 5) >> 2);
    int64_t b3 = 2097151 & (load_4(b + 7) >> 7);
    int64_t b4 = 2097151 & (load_4(b + 10) >> 4);
    int64_t b5 = 2097151 & (load_3(b + 13) >> 1);
    int64_t b6 = 2097151 & (load_4(b + 15) >> 6);
    int64_t b7 = 2097151 & (load_3(b + 18) >> 3);
    int64_t b8 = 2097151 & load_3(b + 21);
    int64_t b9 = 2097151 & (load_4(b + 23) >> 5);
    int64_t b10 = 2097151 & (load_3(b + 26) >> 2);
    int64_t b11 = (load_4(b + 28) >> 7);
    int64_t s0 = a0 - b0;
    int64_t s1 = a1 - b1;
    int64_t s2 = a2 - b2;
    int64_t s3 = a3 - b3;
    int64_t s4 = a4 - b4;
    int64_t s5 = a5 - b5;
    int64_t s6 = a6 - b6;
    int64_t s7 = a7 - b7;
    int64_t s8 = a8 - b8;
    int64_t s9 = a9 - b9;
    int64_t s10 = a10 - b10;
    int64_t s11 = a11 - b11;
    int64_t s12 = 0;

    int64_t carry0, carry1, carry2, carry3, carry4, carry5,
        carry6, carry7, carry8, carry9, carry10, carry11;

    carry0 = (s0 + (1 << 20)) >> 21;
    s1 += carry0;
    s0 -= carry0 << 21;
    carry2 = (s2 + (1 << 20)) >> 21;
    s3 += carry2;
    s2 -= carry2 << 21;
    carry4 = (s4 + (1 << 20)) >> 21;
    s5 += carry4;
    s4 -= carry4 << 21;
    carry6 = (s6 + (1 << 20)) >> 21;
    s7 += carry6;
    s6 -= carry6 << 21;
    carry8 = (s8 + (1 << 20)) >> 21;
    s9 += carry8;
    s8 -= carry8 << 21;
    carry10 = (s10 + (1 << 20)) >> 21;
    s11 += carry10;
    s10 -= carry10 << 21;

    carry1 = (s1 + (1 << 20)) >> 21;
    s2 += carry1;
    s1 -= carry1 << 21;
    carry3 = (s3 + (1 << 20)) >> 21;
    s4 += carry3;
    s3 -= carry3 << 21;
    carry5 = (s5 + (1 << 20)) >> 21;
    s6 += carry5;
    s5 -= carry5 << 21;
    carry7 = (s7 + (1 << 20)) >> 21;
    s8 += carry7;
    s7 -= carry7 << 21;
    carry9 = (s9 + (1 << 20)) >> 21;
    s10 += carry9;
    s9 -= carry9 << 21;
    carry11 = (s11 + (1 << 20)) >> 21;
    s12 += carry11;
    s11 -= carry11 << 21;

    s0 += s12 * kReduceCoeff0;
    s1 += s12 * kReduceCoeff1;
    s2 += s12 * kReduceCoeff2;
    s3 -= s12 * kReduceCoeff3;
    s4 += s12 * kReduceCoeff4;
    s5 -= s12 * kReduceCoeff5;
    s12 = 0;

    carry0 = s0 >> 21;
    s1 += carry0;
    s0 -= carry0 << 21;
    carry1 = s1 >> 21;
    s2 += carry1;
    s1 -= carry1 << 21;
    carry2 = s2 >> 21;
    s3 += carry2;
    s2 -= carry2 << 21;
    carry3 = s3 >> 21;
    s4 += carry3;
    s3 -= carry3 << 21;
    carry4 = s4 >> 21;
    s5 += carry4;
    s4 -= carry4 << 21;
    carry5 = s5 >> 21;
    s6 += carry5;
    s5 -= carry5 << 21;
    carry6 = s6 >> 21;
    s7 += carry6;
    s6 -= carry6 << 21;
    carry7 = s7 >> 21;
    s8 += carry7;
    s7 -= carry7 << 21;
    carry8 = s8 >> 21;
    s9 += carry8;
    s8 -= carry8 << 21;
    carry9 = s9 >> 21;
    s10 += carry9;
    s9 -= carry9 << 21;
    carry10 = s10 >> 21;
    s11 += carry10;
    s10 -= carry10 << 21;
    carry11 = s11 >> 21;
    s12 += carry11;
    s11 -= carry11 << 21;

    s0 += s12 * kReduceCoeff0;
    s1 += s12 * kReduceCoeff1;
    s2 += s12 * kReduceCoeff2;
    s3 -= s12 * kReduceCoeff3;
    s4 += s12 * kReduceCoeff4;
    s5 -= s12 * kReduceCoeff5;

    carry0 = s0 >> 21;
    s1 += carry0;
    s0 -= carry0 << 21;
    carry1 = s1 >> 21;
    s2 += carry1;
    s1 -= carry1 << 21;
    carry2 = s2 >> 21;
    s3 += carry2;
    s2 -= carry2 << 21;
    carry3 = s3 >> 21;
    s4 += carry3;
    s3 -= carry3 << 21;
    carry4 = s4 >> 21;
    s5 += carry4;
    s4 -= carry4 << 21;
    carry5 = s5 >> 21;
    s6 += carry5;
    s5 -= carry5 << 21;
    carry6 = s6 >> 21;
    s7 += carry6;
    s6 -= carry6 << 21;
    carry7 = s7 >> 21;
    s8 += carry7;
    s7 -= carry7 << 21;
    carry8 = s8 >> 21;
    s9 += carry8;
    s8 -= carry8 << 21;
    carry9 = s9 >> 21;
    s10 += carry9;
    s9 -= carry9 << 21;
    carry10 = s10 >> 21;
    s11 += carry10;
    s10 -= carry10 << 21;

    r[0] = static_cast<uint8_t>(s0);
    r[1] = static_cast<uint8_t>(s0 >> 8);
    r[2] = static_cast<uint8_t>((s0 >> 16) | (s1 << 5));
    r[3] = static_cast<uint8_t>(s1 >> 3);
    r[4] = static_cast<uint8_t>(s1 >> 11);
    r[5] = static_cast<uint8_t>((s1 >> 19) | (s2 << 2));
    r[6] = static_cast<uint8_t>(s2 >> 6);
    r[7] = static_cast<uint8_t>((s2 >> 14) | (s3 << 7));
    r[8] = static_cast<uint8_t>(s3 >> 1);
    r[9] = static_cast<uint8_t>(s3 >> 9);
    r[10] = static_cast<uint8_t>((s3 >> 17) | (s4 << 4));
    r[11] = static_cast<uint8_t>(s4 >> 4);
    r[12] = static_cast<uint8_t>(s4 >> 12);
    r[13] = static_cast<uint8_t>((s4 >> 20) | (s5 << 1));
    r[14] = static_cast<uint8_t>(s5 >> 7);
    r[15] = static_cast<uint8_t>((s5 >> 15) | (s6 << 6));
    r[16] = static_cast<uint8_t>(s6 >> 2);
    r[17] = static_cast<uint8_t>(s6 >> 10);
    r[18] = static_cast<uint8_t>((s6 >> 18) | (s7 << 3));
    r[19] = static_cast<uint8_t>(s7 >> 5);
    r[20] = static_cast<uint8_t>(s7 >> 13);
    r[21] = static_cast<uint8_t>(s8);
    r[22] = static_cast<uint8_t>(s8 >> 8);
    r[23] = static_cast<uint8_t>((s8 >> 16) | (s9 << 5));
    r[24] = static_cast<uint8_t>(s9 >> 3);
    r[25] = static_cast<uint8_t>(s9 >> 11);
    r[26] = static_cast<uint8_t>((s9 >> 19) | (s10 << 2));
    r[27] = static_cast<uint8_t>(s10 >> 6);
    r[28] = static_cast<uint8_t>((s10 >> 14) | (s11 << 7));
    r[29] = static_cast<uint8_t>(s11 >> 1);
    r[30] = static_cast<uint8_t>(s11 >> 9);
    r[31] = static_cast<uint8_t>(s11 >> 17);
  }

  void sc_mulsub(uint8_t r[32], const uint8_t a[32], const uint8_t b[32], const uint8_t c[32])
  {
    int64_t a0 = 2097151 & load_3(a);
    int64_t a1 = 2097151 & (load_4(a + 2) >> 5);
    int64_t a2 = 2097151 & (load_3(a + 5) >> 2);
    int64_t a3 = 2097151 & (load_4(a + 7) >> 7);
    int64_t a4 = 2097151 & (load_4(a + 10) >> 4);
    int64_t a5 = 2097151 & (load_3(a + 13) >> 1);
    int64_t a6 = 2097151 & (load_4(a + 15) >> 6);
    int64_t a7 = 2097151 & (load_3(a + 18) >> 3);
    int64_t a8 = 2097151 & load_3(a + 21);
    int64_t a9 = 2097151 & (load_4(a + 23) >> 5);
    int64_t a10 = 2097151 & (load_3(a + 26) >> 2);
    int64_t a11 = (load_4(a + 28) >> 7);
    int64_t b0 = 2097151 & load_3(b);
    int64_t b1 = 2097151 & (load_4(b + 2) >> 5);
    int64_t b2 = 2097151 & (load_3(b + 5) >> 2);
    int64_t b3 = 2097151 & (load_4(b + 7) >> 7);
    int64_t b4 = 2097151 & (load_4(b + 10) >> 4);
    int64_t b5 = 2097151 & (load_3(b + 13) >> 1);
    int64_t b6 = 2097151 & (load_4(b + 15) >> 6);
    int64_t b7 = 2097151 & (load_3(b + 18) >> 3);
    int64_t b8 = 2097151 & load_3(b + 21);
    int64_t b9 = 2097151 & (load_4(b + 23) >> 5);
    int64_t b10 = 2097151 & (load_3(b + 26) >> 2);
    int64_t b11 = (load_4(b + 28) >> 7);
    int64_t c0 = 2097151 & load_3(c);
    int64_t c1 = 2097151 & (load_4(c + 2) >> 5);
    int64_t c2 = 2097151 & (load_3(c + 5) >> 2);
    int64_t c3 = 2097151 & (load_4(c + 7) >> 7);
    int64_t c4 = 2097151 & (load_4(c + 10) >> 4);
    int64_t c5 = 2097151 & (load_3(c + 13) >> 1);
    int64_t c6 = 2097151 & (load_4(c + 15) >> 6);
    int64_t c7 = 2097151 & (load_3(c + 18) >> 3);
    int64_t c8 = 2097151 & load_3(c + 21);
    int64_t c9 = 2097151 & (load_4(c + 23) >> 5);
    int64_t c10 = 2097151 & (load_3(c + 26) >> 2);
    int64_t c11 = (load_4(c + 28) >> 7);

    int64_t s0 = c0 - a0 * b0;
    int64_t s1 = c1 - (a0 * b1 + a1 * b0);
    int64_t s2 = c2 - (a0 * b2 + a1 * b1 + a2 * b0);
    int64_t s3 = c3 - (a0 * b3 + a1 * b2 + a2 * b1 + a3 * b0);
    int64_t s4 = c4 - (a0 * b4 + a1 * b3 + a2 * b2 + a3 * b1 + a4 * b0);
    int64_t s5 = c5 - (a0 * b5 + a1 * b4 + a2 * b3 + a3 * b2 + a4 * b1 + a5 * b0);
    int64_t s6 = c6 - (a0 * b6 + a1 * b5 + a2 * b4 + a3 * b3 + a4 * b2 + a5 * b1 + a6 * b0);
    int64_t s7 = c7 - (a0 * b7 + a1 * b6 + a2 * b5 + a3 * b4 + a4 * b3 + a5 * b2 + a6 * b1 + a7 * b0);
    int64_t s8 = c8 - (a0 * b8 + a1 * b7 + a2 * b6 + a3 * b5 + a4 * b4 + a5 * b3 + a6 * b2 + a7 * b1 + a8 * b0);
    int64_t s9 = c9 - (a0 * b9 + a1 * b8 + a2 * b7 + a3 * b6 + a4 * b5 + a5 * b4 + a6 * b3 + a7 * b2 + a8 * b1 + a9 * b0);
    int64_t s10 = c10 - (a0 * b10 + a1 * b9 + a2 * b8 + a3 * b7 + a4 * b6 + a5 * b5 + a6 * b4 + a7 * b3 + a8 * b2 + a9 * b1 + a10 * b0);
    int64_t s11 = c11 - (a0 * b11 + a1 * b10 + a2 * b9 + a3 * b8 + a4 * b7 + a5 * b6 + a6 * b5 + a7 * b4 + a8 * b3 + a9 * b2 + a10 * b1 + a11 * b0);
    int64_t s12 = -(a1 * b11 + a2 * b10 + a3 * b9 + a4 * b8 + a5 * b7 + a6 * b6 + a7 * b5 + a8 * b4 + a9 * b3 + a10 * b2 + a11 * b1);
    int64_t s13 = -(a2 * b11 + a3 * b10 + a4 * b9 + a5 * b8 + a6 * b7 + a7 * b6 + a8 * b5 + a9 * b4 + a10 * b3 + a11 * b2);
    int64_t s14 = -(a3 * b11 + a4 * b10 + a5 * b9 + a6 * b8 + a7 * b7 + a8 * b6 + a9 * b5 + a10 * b4 + a11 * b3);
    int64_t s15 = -(a4 * b11 + a5 * b10 + a6 * b9 + a7 * b8 + a8 * b7 + a9 * b6 + a10 * b5 + a11 * b4);
    int64_t s16 = -(a5 * b11 + a6 * b10 + a7 * b9 + a8 * b8 + a9 * b7 + a10 * b6 + a11 * b5);
    int64_t s17 = -(a6 * b11 + a7 * b10 + a8 * b9 + a9 * b8 + a10 * b7 + a11 * b6);
    int64_t s18 = -(a7 * b11 + a8 * b10 + a9 * b9 + a10 * b8 + a11 * b7);
    int64_t s19 = -(a8 * b11 + a9 * b10 + a10 * b9 + a11 * b8);
    int64_t s20 = -(a9 * b11 + a10 * b10 + a11 * b9);
    int64_t s21 = -(a10 * b11 + a11 * b10);
    int64_t s22 = -a11 * b11;
    int64_t s23 = 0;

    int64_t carry0, carry1, carry2, carry3, carry4, carry5, carry6, carry7,
        carry8, carry9, carry10, carry11, carry12, carry13, carry14,
        carry15, carry16, carry17, carry18, carry19, carry20, carry21, carry22;

    carry0 = (s0 + (1 << 20)) >> 21;
    s1 += carry0;
    s0 -= carry0 << 21;
    carry2 = (s2 + (1 << 20)) >> 21;
    s3 += carry2;
    s2 -= carry2 << 21;
    carry4 = (s4 + (1 << 20)) >> 21;
    s5 += carry4;
    s4 -= carry4 << 21;
    carry6 = (s6 + (1 << 20)) >> 21;
    s7 += carry6;
    s6 -= carry6 << 21;
    carry8 = (s8 + (1 << 20)) >> 21;
    s9 += carry8;
    s8 -= carry8 << 21;
    carry10 = (s10 + (1 << 20)) >> 21;
    s11 += carry10;
    s10 -= carry10 << 21;
    carry12 = (s12 + (1 << 20)) >> 21;
    s13 += carry12;
    s12 -= carry12 << 21;
    carry14 = (s14 + (1 << 20)) >> 21;
    s15 += carry14;
    s14 -= carry14 << 21;
    carry16 = (s16 + (1 << 20)) >> 21;
    s17 += carry16;
    s16 -= carry16 << 21;
    carry18 = (s18 + (1 << 20)) >> 21;
    s19 += carry18;
    s18 -= carry18 << 21;
    carry20 = (s20 + (1 << 20)) >> 21;
    s21 += carry20;
    s20 -= carry20 << 21;
    carry22 = (s22 + (1 << 20)) >> 21;
    s23 += carry22;
    s22 -= carry22 << 21;

    carry1 = (s1 + (1 << 20)) >> 21;
    s2 += carry1;
    s1 -= carry1 << 21;
    carry3 = (s3 + (1 << 20)) >> 21;
    s4 += carry3;
    s3 -= carry3 << 21;
    carry5 = (s5 + (1 << 20)) >> 21;
    s6 += carry5;
    s5 -= carry5 << 21;
    carry7 = (s7 + (1 << 20)) >> 21;
    s8 += carry7;
    s7 -= carry7 << 21;
    carry9 = (s9 + (1 << 20)) >> 21;
    s10 += carry9;
    s9 -= carry9 << 21;
    carry11 = (s11 + (1 << 20)) >> 21;
    s12 += carry11;
    s11 -= carry11 << 21;
    carry13 = (s13 + (1 << 20)) >> 21;
    s14 += carry13;
    s13 -= carry13 << 21;
    carry15 = (s15 + (1 << 20)) >> 21;
    s16 += carry15;
    s15 -= carry15 << 21;
    carry17 = (s17 + (1 << 20)) >> 21;
    s18 += carry17;
    s17 -= carry17 << 21;
    carry19 = (s19 + (1 << 20)) >> 21;
    s20 += carry19;
    s19 -= carry19 << 21;
    carry21 = (s21 + (1 << 20)) >> 21;
    s22 += carry21;
    s21 -= carry21 << 21;

    s11 += s23 * kReduceCoeff0;
    s12 += s23 * kReduceCoeff1;
    s13 += s23 * kReduceCoeff2;
    s14 -= s23 * kReduceCoeff3;
    s15 += s23 * kReduceCoeff4;
    s16 -= s23 * kReduceCoeff5;

    s10 += s22 * kReduceCoeff0;
    s11 += s22 * kReduceCoeff1;
    s12 += s22 * kReduceCoeff2;
    s13 -= s22 * kReduceCoeff3;
    s14 += s22 * kReduceCoeff4;
    s15 -= s22 * kReduceCoeff5;

    s9 += s21 * kReduceCoeff0;
    s10 += s21 * kReduceCoeff1;
    s11 += s21 * kReduceCoeff2;
    s12 -= s21 * kReduceCoeff3;
    s13 += s21 * kReduceCoeff4;
    s14 -= s21 * kReduceCoeff5;

    s8 += s20 * kReduceCoeff0;
    s9 += s20 * kReduceCoeff1;
    s10 += s20 * kReduceCoeff2;
    s11 -= s20 * kReduceCoeff3;
    s12 += s20 * kReduceCoeff4;
    s13 -= s20 * kReduceCoeff5;

    s7 += s19 * kReduceCoeff0;
    s8 += s19 * kReduceCoeff1;
    s9 += s19 * kReduceCoeff2;
    s10 -= s19 * kReduceCoeff3;
    s11 += s19 * kReduceCoeff4;
    s12 -= s19 * kReduceCoeff5;

    s6 += s18 * kReduceCoeff0;
    s7 += s18 * kReduceCoeff1;
    s8 += s18 * kReduceCoeff2;
    s9 -= s18 * kReduceCoeff3;
    s10 += s18 * kReduceCoeff4;
    s11 -= s18 * kReduceCoeff5;

    carry6 = (s6 + (1 << 20)) >> 21;
    s7 += carry6;
    s6 -= carry6 << 21;
    carry8 = (s8 + (1 << 20)) >> 21;
    s9 += carry8;
    s8 -= carry8 << 21;
    carry10 = (s10 + (1 << 20)) >> 21;
    s11 += carry10;
    s10 -= carry10 << 21;
    carry12 = (s12 + (1 << 20)) >> 21;
    s13 += carry12;
    s12 -= carry12 << 21;
    carry14 = (s14 + (1 << 20)) >> 21;
    s15 += carry14;
    s14 -= carry14 << 21;
    carry16 = (s16 + (1 << 20)) >> 21;
    s17 += carry16;
    s16 -= carry16 << 21;

    carry7 = (s7 + (1 << 20)) >> 21;
    s8 += carry7;
    s7 -= carry7 << 21;
    carry9 = (s9 + (1 << 20)) >> 21;
    s10 += carry9;
    s9 -= carry9 << 21;
    carry11 = (s11 + (1 << 20)) >> 21;
    s12 += carry11;
    s11 -= carry11 << 21;
    carry13 = (s13 + (1 << 20)) >> 21;
    s14 += carry13;
    s13 -= carry13 << 21;
    carry15 = (s15 + (1 << 20)) >> 21;
    s16 += carry15;
    s15 -= carry15 << 21;

    s5 += s17 * kReduceCoeff0;
    s6 += s17 * kReduceCoeff1;
    s7 += s17 * kReduceCoeff2;
    s8 -= s17 * kReduceCoeff3;
    s9 += s17 * kReduceCoeff4;
    s10 -= s17 * kReduceCoeff5;

    s4 += s16 * kReduceCoeff0;
    s5 += s16 * kReduceCoeff1;
    s6 += s16 * kReduceCoeff2;
    s7 -= s16 * kReduceCoeff3;
    s8 += s16 * kReduceCoeff4;
    s9 -= s16 * kReduceCoeff5;

    s3 += s15 * kReduceCoeff0;
    s4 += s15 * kReduceCoeff1;
    s5 += s15 * kReduceCoeff2;
    s6 -= s15 * kReduceCoeff3;
    s7 += s15 * kReduceCoeff4;
    s8 -= s15 * kReduceCoeff5;

    s2 += s14 * kReduceCoeff0;
    s3 += s14 * kReduceCoeff1;
    s4 += s14 * kReduceCoeff2;
    s5 -= s14 * kReduceCoeff3;
    s6 += s14 * kReduceCoeff4;
    s7 -= s14 * kReduceCoeff5;

    s1 += s13 * kReduceCoeff0;
    s2 += s13 * kReduceCoeff1;
    s3 += s13 * kReduceCoeff2;
    s4 -= s13 * kReduceCoeff3;
    s5 += s13 * kReduceCoeff4;
    s6 -= s13 * kReduceCoeff5;

    s0 += s12 * kReduceCoeff0;
    s1 += s12 * kReduceCoeff1;
    s2 += s12 * kReduceCoeff2;
    s3 -= s12 * kReduceCoeff3;
    s4 += s12 * kReduceCoeff4;
    s5 -= s12 * kReduceCoeff5;
    s12 = 0;

    carry0 = (s0 + (1 << 20)) >> 21;
    s1 += carry0;
    s0 -= carry0 << 21;
    carry2 = (s2 + (1 << 20)) >> 21;
    s3 += carry2;
    s2 -= carry2 << 21;
    carry4 = (s4 + (1 << 20)) >> 21;
    s5 += carry4;
    s4 -= carry4 << 21;
    carry6 = (s6 + (1 << 20)) >> 21;
    s7 += carry6;
    s6 -= carry6 << 21;
    carry8 = (s8 + (1 << 20)) >> 21;
    s9 += carry8;
    s8 -= carry8 << 21;
    carry10 = (s10 + (1 << 20)) >> 21;
    s11 += carry10;
    s10 -= carry10 << 21;

    carry1 = (s1 + (1 << 20)) >> 21;
    s2 += carry1;
    s1 -= carry1 << 21;
    carry3 = (s3 + (1 << 20)) >> 21;
    s4 += carry3;
    s3 -= carry3 << 21;
    carry5 = (s5 + (1 << 20)) >> 21;
    s6 += carry5;
    s5 -= carry5 << 21;
    carry7 = (s7 + (1 << 20)) >> 21;
    s8 += carry7;
    s7 -= carry7 << 21;
    carry9 = (s9 + (1 << 20)) >> 21;
    s10 += carry9;
    s9 -= carry9 << 21;
    carry11 = (s11 + (1 << 20)) >> 21;
    s12 += carry11;
    s11 -= carry11 << 21;

    s0 += s12 * kReduceCoeff0;
    s1 += s12 * kReduceCoeff1;
    s2 += s12 * kReduceCoeff2;
    s3 -= s12 * kReduceCoeff3;
    s4 += s12 * kReduceCoeff4;
    s5 -= s12 * kReduceCoeff5;
    s12 = 0;

    carry0 = s0 >> 21;
    s1 += carry0;
    s0 -= carry0 << 21;
    carry1 = s1 >> 21;
    s2 += carry1;
    s1 -= carry1 << 21;
    carry2 = s2 >> 21;
    s3 += carry2;
    s2 -= carry2 << 21;
    carry3 = s3 >> 21;
    s4 += carry3;
    s3 -= carry3 << 21;
    carry4 = s4 >> 21;
    s5 += carry4;
    s4 -= carry4 << 21;
    carry5 = s5 >> 21;
    s6 += carry5;
    s5 -= carry5 << 21;
    carry6 = s6 >> 21;
    s7 += carry6;
    s6 -= carry6 << 21;
    carry7 = s7 >> 21;
    s8 += carry7;
    s7 -= carry7 << 21;
    carry8 = s8 >> 21;
    s9 += carry8;
    s8 -= carry8 << 21;
    carry9 = s9 >> 21;
    s10 += carry9;
    s9 -= carry9 << 21;
    carry10 = s10 >> 21;
    s11 += carry10;
    s10 -= carry10 << 21;
    carry11 = s11 >> 21;
    s12 += carry11;
    s11 -= carry11 << 21;

    s0 += s12 * kReduceCoeff0;
    s1 += s12 * kReduceCoeff1;
    s2 += s12 * kReduceCoeff2;
    s3 -= s12 * kReduceCoeff3;
    s4 += s12 * kReduceCoeff4;
    s5 -= s12 * kReduceCoeff5;

    carry0 = s0 >> 21;
    s1 += carry0;
    s0 -= carry0 << 21;
    carry1 = s1 >> 21;
    s2 += carry1;
    s1 -= carry1 << 21;
    carry2 = s2 >> 21;
    s3 += carry2;
    s2 -= carry2 << 21;
    carry3 = s3 >> 21;
    s4 += carry3;
    s3 -= carry3 << 21;
    carry4 = s4 >> 21;
    s5 += carry4;
    s4 -= carry4 << 21;
    carry5 = s5 >> 21;
    s6 += carry5;
    s5 -= carry5 << 21;
    carry6 = s6 >> 21;
    s7 += carry6;
    s6 -= carry6 << 21;
    carry7 = s7 >> 21;
    s8 += carry7;
    s7 -= carry7 << 21;
    carry8 = s8 >> 21;
    s9 += carry8;
    s8 -= carry8 << 21;
    carry9 = s9 >> 21;
    s10 += carry9;
    s9 -= carry9 << 21;
    carry10 = s10 >> 21;
    s11 += carry10;
    s10 -= carry10 << 21;

    r[0] = static_cast<uint8_t>(s0);
    r[1] = static_cast<uint8_t>(s0 >> 8);
    r[2] = static_cast<uint8_t>((s0 >> 16) | (s1 << 5));
    r[3] = static_cast<uint8_t>(s1 >> 3);
    r[4] = static_cast<uint8_t>(s1 >> 11);
    r[5] = static_cast<uint8_t>((s1 >> 19) | (s2 << 2));
    r[6] = static_cast<uint8_t>(s2 >> 6);
    r[7] = static_cast<uint8_t>((s2 >> 14) | (s3 << 7));
    r[8] = static_cast<uint8_t>(s3 >> 1);
    r[9] = static_cast<uint8_t>(s3 >> 9);
    r[10] = static_cast<uint8_t>((s3 >> 17) | (s4 << 4));
    r[11] = static_cast<uint8_t>(s4 >> 4);
    r[12] = static_cast<uint8_t>(s4 >> 12);
    r[13] = static_cast<uint8_t>((s4 >> 20) | (s5 << 1));
    r[14] = static_cast<uint8_t>(s5 >> 7);
    r[15] = static_cast<uint8_t>((s5 >> 15) | (s6 << 6));
    r[16] = static_cast<uint8_t>(s6 >> 2);
    r[17] = static_cast<uint8_t>(s6 >> 10);
    r[18] = static_cast<uint8_t>((s6 >> 18) | (s7 << 3));
    r[19] = static_cast<uint8_t>(s7 >> 5);
    r[20] = static_cast<uint8_t>(s7 >> 13);
    r[21] = static_cast<uint8_t>(s8);
    r[22] = static_cast<uint8_t>(s8 >> 8);
    r[23] = static_cast<uint8_t>((s8 >> 16) | (s9 << 5));
    r[24] = static_cast<uint8_t>(s9 >> 3);
    r[25] = static_cast<uint8_t>(s9 >> 11);
    r[26] = static_cast<uint8_t>((s9 >> 19) | (s10 << 2));
    r[27] = static_cast<uint8_t>(s10 >> 6);
    r[28] = static_cast<uint8_t>((s10 >> 14) | (s11 << 7));
    r[29] = static_cast<uint8_t>(s11 >> 1);
    r[30] = static_cast<uint8_t>(s11 >> 9);
    r[31] = static_cast<uint8_t>(s11 >> 17);
  }

  auto sc_check(const uint8_t s[32]) -> int
  {
    int64_t s0 = static_cast<int64_t>(load_4(s));
    int64_t s1 = static_cast<int64_t>(load_4(s + 4));
    int64_t s2 = static_cast<int64_t>(load_4(s + 8));
    int64_t s3 = static_cast<int64_t>(load_4(s + 12));
    int64_t s4 = static_cast<int64_t>(load_4(s + 16));
    int64_t s5 = static_cast<int64_t>(load_4(s + 20));
    int64_t s6 = static_cast<int64_t>(load_4(s + 24));
    int64_t s7 = static_cast<int64_t>(load_4(s + 28));

    auto signum = [](int64_t a) -> int64_t
    {
      return (a >> 63) - ((-a) >> 63);
    };

    return static_cast<int>(
        (signum(1559614444 - s0) +
         (signum(1477600026 - s1) << 1) +
         (signum(2734136534 - s2) << 2) +
         (signum(350157278 - s3) << 3) +
         (signum(-s4) << 4) +
         (signum(-s5) << 5) +
         (signum(-s6) << 6) +
         (signum(268435456 - s7) << 7)) >>
        8);
  }

  auto sc_isnonzero(const uint8_t s[32]) -> int
  {
    uint8_t acc = 0;
    for (int i = 0; i < 32; ++i)
    {
      acc |= s[i];
    }
    return static_cast<int>(((static_cast<int>(acc) - 1) >> 8) + 1);
  }

} // namespace crypto::ed25519

#pragma GCC diagnostic pop
