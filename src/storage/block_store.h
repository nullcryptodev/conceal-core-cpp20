#pragma once

#include "database.h"
#include <serialization/transaction_types.h>
#include <crypto/types.h>
#include <vector>
#include <span>

namespace storage
{

  struct BlockHeaderRecord
  {
    uint32_t major_version = 0;
    uint32_t minor_version = 0;
    uint64_t timestamp = 0;
    crypto::Hash previous_block_hash;
    uint32_t nonce = 0;
    uint64_t cumulative_size = 0;
    uint64_t cumulative_difficulty = 0;
    uint64_t already_generated_coins = 0;
    uint32_t height = 0;
  };

  class BlockStore
  {
  public:
    explicit BlockStore(Database &db);

    auto push_block(Transaction &txn,
                    uint32_t height,
                    const crypto::Hash &hash,
                    std::span<const uint8_t> serialized_block,
                    const BlockHeaderRecord &header) -> common::Result<void>;

    auto pop_block(Transaction &txn, uint32_t height, const crypto::Hash &hash)
        -> common::Result<void>;

    [[nodiscard]] auto get_block(Transaction &txn, uint32_t height)
        -> common::Result<std::vector<uint8_t>>;

    [[nodiscard]] auto get_header(Transaction &txn, uint32_t height)
        -> common::Result<BlockHeaderRecord>;

    [[nodiscard]] auto get_headers_range(Transaction &txn,
                                         uint32_t start_height,
                                         uint32_t count)
        -> std::vector<BlockHeaderRecord>;

    [[nodiscard]] auto get_hash_at_height(Transaction &txn, uint32_t height)
        -> common::Result<crypto::Hash>;

    [[nodiscard]] auto top_height(Transaction &txn) const -> uint32_t;

    [[nodiscard]] auto find_contiguous_top(Transaction &txn) const -> uint32_t;

  private:
    Database &db_;
  };

  // Key helpers (used internally and by tests)
  auto height_key(uint32_t height) -> std::array<uint8_t, 4>;
  auto string_key(const char *prefix, uint32_t height) -> std::string;

} // namespace storage