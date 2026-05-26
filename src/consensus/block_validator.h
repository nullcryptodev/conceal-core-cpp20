#pragma once

#include "rules.h"
#include "difficulty.h"
#include <serialization/transaction_types.h>
#include <crypto/types.h>
#include <storage/database.h>
#include <common/result.h>
#include <vector>
#include <span>

namespace consensus
{

  // Context needed for block validation
  struct BlockValidationContext
  {
    uint32_t height = 0;
    uint64_t timestamp = 0;
    uint64_t cumulative_difficulty = 0;
    uint64_t already_generated_coins = 0;
    size_t cumulative_block_size = 0;
    std::vector<uint64_t> recent_timestamps;
    std::vector<difficulty_type> recent_cumulative_difficulties;
  };

  class BlockValidator
  {
  public:
    explicit BlockValidator(storage::Database &db);

    // Full block validation (except PoW, which needs crypto context)
    [[nodiscard]] auto validate_block(
        const cn::Block &block,
        const BlockValidationContext &ctx) -> common::Result<void>;

    // PoW verification (requires crypto::pow::CnContext)
    [[nodiscard]] auto validate_pow(
        const cn::Block &block,
        difficulty_type current_difficulty,
        const crypto::Hash &pow_hash) -> bool;

    // Block version check
    [[nodiscard]] auto check_block_version(
        const cn::Block &block, uint32_t height) -> bool;

    // Timestamp validation
    [[nodiscard]] auto check_timestamp(
        const cn::Block &block,
        uint64_t adjusted_time,
        const std::vector<uint64_t> &recent_timestamps) -> bool;

    // Cumulative size check
    [[nodiscard]] auto check_cumulative_size(
        size_t cumulative_size, uint64_t height) -> bool;

    // Miner transaction validation
    [[nodiscard]] auto validate_miner_tx(
        const cn::Transaction &tx,
        uint32_t height,
        size_t cumulative_block_size,
        uint64_t already_generated_coins,
        uint64_t fee,
        uint64_t &reward,
        int64_t &emission_change) -> common::Result<void>;

  private:
    storage::Database &db_;

    [[nodiscard]] auto get_block_reward(
        size_t median_size,
        size_t current_block_size,
        uint64_t already_generated_coins,
        uint64_t fee,
        uint32_t height,
        uint64_t &reward,
        int64_t &emission_change) -> bool;

    [[nodiscard]] auto base_reward(
        uint64_t already_generated_coins,
        uint32_t height) const -> uint64_t;

    [[nodiscard]] auto penalize_amount(
        uint64_t amount,
        size_t median_size,
        size_t current_block_size) const -> uint64_t;
  };

} // namespace consensus