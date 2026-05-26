#pragma once

#include <cstdint>

namespace common
{

  // 128-bit multiplication: returns low 64 bits, stores high 64 bits
  inline auto mul128(uint64_t a, uint64_t b, uint64_t *high) -> uint64_t
  {
#ifdef __SIZEOF_INT128__
    using uint128_t = unsigned __int128;
    uint128_t result = static_cast<uint128_t>(a) * static_cast<uint128_t>(b);
    *high = static_cast<uint64_t>(result >> 64);
    return static_cast<uint64_t>(result);
#else
    uint64_t a_lo = static_cast<uint32_t>(a);
    uint64_t a_hi = a >> 32;
    uint64_t b_lo = static_cast<uint32_t>(b);
    uint64_t b_hi = b >> 32;

    uint64_t p0 = a_lo * b_lo;
    uint64_t p1 = a_lo * b_hi;
    uint64_t p2 = a_hi * b_lo;
    uint64_t p3 = a_hi * b_hi;

    uint64_t cy;
    uint64_t mid = p1 + p2;
    cy = (mid < p1) ? 1 : 0;
    uint64_t low = p0 + (mid << 32);
    cy += (low < p0) ? 1 : 0;
    *high = p3 + (mid >> 32) + cy;
    return low;
#endif
  }

  // 4-arg overload: stores both low and high
  inline void mul128(uint64_t a, uint64_t b, uint64_t *low, uint64_t *high)
  {
    *low = mul128(a, b, high);
  }

  // 128-bit / 32-bit division: (hi, lo) / divisor → quotient_hi, quotient_lo
  inline void div128_32(uint64_t hi, uint64_t lo, uint32_t divisor,
                        uint64_t *quotient_hi, uint64_t *quotient_lo)
  {
#ifdef __SIZEOF_INT128__
    using uint128_t = unsigned __int128;
    uint128_t dividend = (static_cast<uint128_t>(hi) << 64) | lo;
    uint128_t quotient = dividend / divisor;
    *quotient_hi = static_cast<uint64_t>(quotient >> 64);
    *quotient_lo = static_cast<uint64_t>(quotient);
#else
    if (hi == 0)
    {
      *quotient_hi = 0;
      *quotient_lo = lo / divisor;
      return;
    }
    uint64_t r = hi % divisor;
    uint64_t q_hi = hi / divisor;
    uint64_t q_lo = (lo >> 32) + (r << 32);
    r = q_lo % divisor;
    q_lo = (q_lo / divisor) << 32;
    q_lo |= ((lo & 0xFFFFFFFF) + (r << 32)) / divisor;
    *quotient_hi = q_hi;
    *quotient_lo = q_lo;
#endif
  }

  // Swap endianness of a uint64_t
  inline auto swap64le(uint64_t x) -> uint64_t
  {
    return __builtin_bswap64(x);
  }

} // namespace common