#include "difficulty.h"
#include "rules.h"
#include <common/int_util.h>
#include <algorithm>
#include <cassert>
#include <cstring>

using namespace common;

namespace consensus
{

  // Check hash against difficulty
  auto check_hash(const crypto::Hash &hash, difficulty_type difficulty) -> bool
  {
    uint64_t low, high, top, cur;

    // First check the highest word — most likely to fail for random input
    mul128(swap64le(reinterpret_cast<const uint64_t *>(hash.data())[3]),
           difficulty, &top, &high);
    if (high != 0)
      return false;

    mul128(swap64le(reinterpret_cast<const uint64_t *>(hash.data())[0]),
           difficulty, &low, &cur);
    mul128(swap64le(reinterpret_cast<const uint64_t *>(hash.data())[1]),
           difficulty, &low, &high);

    bool carry = (cur + low) < cur; // cadd
    cur = high;
    mul128(swap64le(reinterpret_cast<const uint64_t *>(hash.data())[2]),
           difficulty, &low, &high);
    carry = (cur + low < cur) || (carry && cur + low == UINT64_MAX); // cadc
    carry = (high + top < high) || (carry && high + top == UINT64_MAX);
    return !carry;
  }

  // Classic CryptoNote difficulty
  auto next_difficulty_classic(
      std::vector<uint64_t> timestamps,
      std::vector<difficulty_type> cumulative_difficulties,
      size_t window,
      size_t cut,
      uint64_t target_seconds)
      -> difficulty_type
  {

    assert(window >= 2);

    if (timestamps.size() > window)
    {
      timestamps.resize(window);
      cumulative_difficulties.resize(window);
    }

    size_t length = timestamps.size();
    assert(length == cumulative_difficulties.size());
    assert(length <= window);

    if (length <= 1)
      return 1;

    std::sort(timestamps.begin(), timestamps.end());

    size_t cut_begin, cut_end;
    assert(2 * cut <= window - 2);

    if (length <= window - 2 * cut)
    {
      cut_begin = 0;
      cut_end = length;
    }
    else
    {
      cut_begin = (length - (window - 2 * cut) + 1) / 2;
      cut_end = cut_begin + (window - 2 * cut);
    }

    assert(cut_begin + 2 <= cut_end && cut_end <= length);

    uint64_t time_span = timestamps[cut_end - 1] - timestamps[cut_begin];
    if (time_span == 0)
      time_span = 1;

    difficulty_type total_work = cumulative_difficulties[cut_end - 1] -
                                 cumulative_difficulties[cut_begin];
    assert(total_work > 0);

    uint64_t low, high;
    low = mul128(total_work, target_seconds, &high);
    if (high != 0 || low + time_span - 1 < low)
      return 0;

    return (low + time_span - 1) / time_span;
  }

  // LWMA-3 (Zawy)
  auto next_difficulty_lwma3(
      std::vector<uint64_t> timestamps,
      std::vector<difficulty_type> cumulative_difficulties)
      -> difficulty_type
  {

    constexpr uint64_t T = 120; // target seconds
    uint64_t N = 60;

    if (timestamps.size() <= 10)
      return 100;
    if (timestamps.size() < N + 1)
      N = timestamps.size() - 1;

    uint64_t L = 0;
    uint64_t sum_3_ST = 0;
    uint64_t previous_timestamp = timestamps[0];

    for (uint64_t i = 1; i <= N; ++i)
    {
      uint64_t this_timestamp = (timestamps[i] > previous_timestamp)
                                    ? timestamps[i]
                                    : previous_timestamp + 1;

      uint64_t ST = std::min(6 * T, this_timestamp - previous_timestamp);
      previous_timestamp = this_timestamp;
      L += ST * i;

      if (i > N - 3)
        sum_3_ST += ST;
    }

    uint64_t next_D = ((cumulative_difficulties[N] - cumulative_difficulties[0]) *
                       T * (N + 1) * 99) /
                      (100 * 2 * L);

    uint64_t prev_D = cumulative_difficulties[N] - cumulative_difficulties[N - 1];
    next_D = std::max((prev_D * 67) / 100, std::min(next_D, (prev_D * 150) / 100));

    // Jump rule: if last 3 solvetimes were fast, increase difficulty 8%
    if (sum_3_ST < (8 * T) / 10)
    {
      next_D = std::max(next_D, (prev_D * 108) / 100);
    }

    return next_D;
  }

  // LWMA-1 (Zawy)
  auto next_difficulty_lwma1(
      std::vector<uint64_t> timestamps,
      std::vector<difficulty_type> cumulative_difficulties,
      uint64_t height,
      bool is_testnet)
      -> difficulty_type
  {

    constexpr uint64_t T = 120;
    constexpr uint64_t N = 60;
    const difficulty_type difficulty_guess = is_testnet ? 10 : 7200000;

    assert(timestamps.size() == cumulative_difficulties.size() &&
           timestamps.size() <= N + 1);

    // Hardcoded difficulty for first N blocks after fork
    if (height >= kUpgradeHeightV8 && height < kUpgradeHeightV8 + N)
    {
      return difficulty_guess;
    }

    assert(timestamps.size() == N + 1);

    uint64_t L = 0;
    uint64_t previous_timestamp = timestamps[0] - T;

    for (uint64_t i = 1; i <= N; ++i)
    {
      uint64_t this_timestamp = (timestamps[i] > previous_timestamp)
                                    ? timestamps[i]
                                    : previous_timestamp + 1;
      L += i * std::min(6 * T, this_timestamp - previous_timestamp);
      previous_timestamp = this_timestamp;
    }

    if (L < N * N * T / 20)
      L = N * N * T / 20;

    uint64_t avg_D = (cumulative_difficulties[N] - cumulative_difficulties[0]) / N;
    uint64_t next_D;

    if (avg_D > 2000000 * N * N * T)
    {
      next_D = (avg_D / (200 * L)) * (N * (N + 1) * T * 99);
    }
    else
    {
      next_D = (avg_D * N * (N + 1) * T * 99) / (200 * L);
    }

    // Round to nice numbers
    uint64_t round = 1000000000;
    while (round > 1)
    {
      if (next_D > round * 100)
      {
        next_D = ((next_D + round / 2) / round) * round;
        break;
      }
      round /= 10;
    }

    return next_D;
  }

  // Main dispatch
  auto next_difficulty(
      uint8_t block_major_version,
      uint32_t block_height,
      std::vector<uint64_t> timestamps,
      std::vector<difficulty_type> cumulative_difficulties)
      -> difficulty_type
  {

    // Manual difficulty hack for blocks 12750-13500
    if (block_height >= 12750 && block_height < 13500)
    {
      return 2160;
    }

    if (block_major_version >= kBlockMajorVersion8)
    {
      return next_difficulty_lwma1(timestamps, cumulative_difficulties,
                                   block_height, false);
    }

    if (block_major_version >= kBlockMajorVersion4)
    {
      return next_difficulty_lwma3(timestamps, cumulative_difficulties);
    }

    // Classic algorithm with version-specific parameters
    size_t window = kDifficultyWindow;
    size_t cut = kDifficultyCut;

    if (block_major_version == kBlockMajorVersion1)
    {
      window = kDifficultyWindow;
      cut = kDifficultyCut;
    }

    return next_difficulty_classic(timestamps, cumulative_difficulties,
                                   window, cut, kDifficultyTarget);
  }

} // namespace consensus