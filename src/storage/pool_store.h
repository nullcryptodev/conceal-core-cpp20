#pragma once

#include "database.h"
#include <crypto/types.h>
#include <vector>
#include <span>

namespace storage
{

  // Transaction pool persistence — survives restarts
  class PoolStore
  {
  public:
    explicit PoolStore(Database &db);

    // Save pool state (replaces all previous pool data)
    auto save(Transaction &txn,
              std::span<const std::vector<uint8_t>> serialized_txs,
              std::span<const crypto::KeyImage> spent_key_images)
        -> common::Result<void>;

    // Load persisted transactions
    [[nodiscard]] auto load_transactions(Transaction &txn)
        -> std::vector<std::vector<uint8_t>>;

    // Load persisted spent key images
    [[nodiscard]] auto load_spent_key_images(Transaction &txn)
        -> std::vector<crypto::KeyImage>;

  private:
    Database &db_;

    static constexpr const char *kTxCountKey = "pool_tx_cnt";
    static constexpr const char *kKiCountKey = "pool_ki_cnt";
    static constexpr const char *kTxPrefix = "pool_tx_";
    static constexpr const char *kKiPrefix = "pool_ki_";

    static auto make_key(const char *prefix, uint32_t index)
        -> std::array<uint8_t, 16>;
  };

} // namespace storage