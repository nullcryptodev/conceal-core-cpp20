#include "block_validator.h"
#include "rules.h"
#include <serialization/kv_binary.h>
#include <serialization/transaction_serialize.h>
#include <crypto/hash.h>
#include <common/int_util.h>
#include <algorithm>
#include <cmath>
#include <cassert>

using namespace common;

namespace consensus
{

  namespace
  {
    // Reward increasing factors per month (index = months since genesis)
    const std::vector<uint64_t> kRewardIncreasingFactor = {
        0, 250000, 500000, 750000,
        1000000, 1250000, 1500000, 1750000,
        2000000, 2250000, 2500000, 2750000,
        3000000, 3250000, 3500000, 3750000,
        4000000, 4250000, 4500000, 4750000,
        5000000, 5250000, 5500000, 5750000,
        6000000, 6250000, 6500000, 6750000,
        7000000, 7250000, 7500000, 7750000,
        8000000, 8250000, 8500000, 8750000,
        9000000, 9250000, 9500000, 9750000,
        10000000, 10250000, 10500000, 10750000,
        11000000, 11250000, 11500000, 11750000,
        12000000};

    auto median_value(std::vector<size_t> &values) -> size_t
    {
      if (values.empty())
        return 0;
      size_t n = values.size() / 2;
      std::nth_element(values.begin(), values.begin() + static_cast<long>(n), values.end());
      return values[n];
    }
  }

  BlockValidator::BlockValidator(storage::Database &db) : db_(db) {}

  // Full block validation
  auto BlockValidator::validate_block(
      const cn::Block &block,
      const BlockValidationContext &ctx) -> common::Result<void>
  {

    // 1. Version check
    if (!check_block_version(block, ctx.height))
    {
      return common::Result<void>::err("Wrong block major version");
    }

    // 2. Timestamp
    if (!check_timestamp(block, ctx.timestamp, ctx.recent_timestamps))
    {
      return common::Result<void>::err("Invalid block timestamp");
    }

    // 3. Cumulative size
    if (!check_cumulative_size(ctx.cumulative_block_size, ctx.height))
    {
      return common::Result<void>::err("Block cumulative size too large");
    }

    // 4. Miner transaction structure
    if (block.base_transaction.inputs.size() != 1)
    {
      return common::Result<void>::err("Coinbase must have exactly 1 input");
    }

    if (!std::holds_alternative<cn::BaseInput>(block.base_transaction.inputs[0]))
    {
      return common::Result<void>::err("Coinbase input must be BaseInput");
    }

    const auto &base_input = std::get<cn::BaseInput>(block.base_transaction.inputs[0]);
    if (base_input.block_index != ctx.height)
    {
      return common::Result<void>::err("Coinbase has wrong block index");
    }

    if (block.base_transaction.unlock_time != ctx.height + kMinedMoneyUnlockWindow)
    {
      return common::Result<void>::err("Coinbase has wrong unlock time");
    }

    // 5. Coinbase outputs valid (no zero amounts, valid keys)
    for (const auto &out : block.base_transaction.outputs)
    {
      if (out.amount == 0)
      {
        return common::Result<void>::err("Coinbase output has zero amount");
      }
      if (std::holds_alternative<cn::KeyOutput>(out.target))
      {
        // Key output is always valid structurally
      }
      else
      {
        return common::Result<void>::err("Coinbase output has invalid type");
      }
    }

    // 6. Miner reward within bounds
    uint64_t fee = 0; // Fee is computed from the block's transactions
    uint64_t reward = 0;
    int64_t emission_change = 0;

    auto result = validate_miner_tx(
        block.base_transaction, ctx.height,
        ctx.cumulative_block_size, ctx.already_generated_coins,
        fee, reward, emission_change);

    if (!result)
      return result;

    return common::Result<void>::ok();
  }

  // PoW validation
  auto BlockValidator::validate_pow(
      const cn::Block &block,
      difficulty_type current_difficulty,
      const crypto::Hash &pow_hash) -> bool
  {
    return check_hash(pow_hash, current_difficulty);
  }

  // Version check
  auto BlockValidator::check_block_version(
      const cn::Block &block, uint32_t height) -> bool
  {
    uint8_t expected = get_block_major_version(height);
    return block.major_version == expected;
  }

  // Timestamp validation
  auto BlockValidator::check_timestamp(
      const cn::Block &block,
      uint64_t adjusted_time,
      const std::vector<uint64_t> &recent_timestamps) -> bool
  {

    // Future time limit depends on version
    uint64_t ftl = (block.major_version >= kBlockMajorVersion4)
                       ? kBlockFutureTimeLimitV1
                       : kBlockFutureTimeLimit;

    if (block.timestamp > adjusted_time + ftl)
    {
      return false;
    }

    // Median timestamp check
    size_t check_window = (block.major_version >= kBlockMajorVersion4)
                              ? kTimestampCheckWindowV1
                              : kTimestampCheckWindow;

    if (recent_timestamps.size() < check_window)
    {
      return true; // Not enough history yet
    }

    // Compute median of recent timestamps
    std::vector<uint64_t> sorted = recent_timestamps;
    size_t n = sorted.size() / 2;
    std::nth_element(sorted.begin(), sorted.begin() + static_cast<long>(n), sorted.end());
    uint64_t median_ts = sorted[n];

    return block.timestamp >= median_ts;
  }

  // Cumulative size
  auto BlockValidator::check_cumulative_size(
      size_t cumulative_size, uint64_t height) -> bool
  {

    size_t max_size = kMaxBlockSizeInitial +
                      static_cast<size_t>((height * kMaxBlockSizeGrowthNum) / kMaxBlockSizeGrowthDenom);

    if (max_size < kMaxBlockSizeInitial)
      max_size = kMaxBlockSizeInitial;

    return cumulative_size <= max_size;
  }

  // Miner transaction validation
  auto BlockValidator::validate_miner_tx(
      const cn::Transaction &tx,
      uint32_t height,
      size_t cumulative_block_size,
      uint64_t already_generated_coins,
      uint64_t fee,
      uint64_t &reward,
      int64_t &emission_change) -> common::Result<void>
  {

    // Sum coinbase outputs
    uint64_t miner_reward = 0;
    for (const auto &out : tx.outputs)
    {
      miner_reward += out.amount;
    }

    // Compute expected reward
    size_t median_size = std::max(kBlockGrantedFullRewardZone, kBlockGrantedFullRewardZone);

    if (!get_block_reward(median_size, cumulative_block_size,
                          already_generated_coins, fee, height,
                          reward, emission_change))
    {
      return common::Result<void>::err("Failed to compute block reward");
    }

    // Miner can claim up to reward + dust (10 atomic units)
    if (miner_reward > reward && (miner_reward - reward) > 10)
    {
      return common::Result<void>::err("Coinbase spends too much");
    }

    // Miner must claim at least the full reward
    if (miner_reward < reward)
    {
      return common::Result<void>::err("Coinbase does not claim full reward");
    }

    return common::Result<void>::ok();
  }

  // Block reward calculation
  auto BlockValidator::base_reward(
      uint64_t already_generated_coins, uint32_t height) const -> uint64_t
  {

    // Genesis block special case
    if (height == 0)
      return 0;

    // Foundation trust at height 1
    if (height == 1)
      return kFoundationTrust;

    // Post-V8: flat reward
    if (height >= kUpgradeHeightV8)
    {
      return std::min(kMaxBlockRewardV1, kMoneySupply - already_generated_coins);
    }

    // Pre-V8: increasing reward
    uint64_t intervals = static_cast<uint64_t>(height) / kRewardIncreaseInterval;
    if (intervals >= kRewardIncreasingFactor.size())
    {
      intervals = kRewardIncreasingFactor.size() - 1;
    }

    uint64_t reward = kStartBlockReward + kRewardIncreasingFactor[intervals];
    reward = std::min(reward, kMaxBlockReward);
    reward = std::min(reward, kMoneySupply - already_generated_coins);

    return reward;
  }

  auto BlockValidator::penalize_amount(
      uint64_t amount,
      size_t median_size,
      size_t current_block_size) const -> uint64_t
  {

    if (current_block_size <= median_size)
      return amount;

    if (current_block_size > 2 * median_size)
      return 0;

    uint64_t product_hi;
    uint64_t product_lo = mul128(amount, current_block_size - median_size, &product_hi);
    uint64_t quotient_hi;
    uint64_t quotient_lo;
    div128_32(product_hi, product_lo, static_cast<uint32_t>(median_size), &quotient_hi, &quotient_lo);

    assert(quotient_hi == 0);
    return amount - quotient_lo;
  }

  auto BlockValidator::get_block_reward(
      size_t median_size,
      size_t current_block_size,
      uint64_t already_generated_coins,
      uint64_t fee,
      uint32_t height,
      uint64_t &reward,
      int64_t &emission_change) -> bool
  {

    uint64_t base = base_reward(already_generated_coins, height);

    median_size = std::max(median_size, kBlockGrantedFullRewardZone);

    if (current_block_size > UINT64_C(2) * median_size)
    {
      return false;
    }

    uint64_t penalized_base = penalize_amount(base, median_size, current_block_size);
    uint64_t penalized_fee = penalize_amount(fee, median_size, current_block_size);

    emission_change = static_cast<int64_t>(penalized_base) - static_cast<int64_t>(fee - penalized_fee);
    reward = penalized_base + penalized_fee;

    return true;
  }

} // namespace consensus