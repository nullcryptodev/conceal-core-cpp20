#include "pool_store.h"
#include <cstring>
#include <cstdio>

namespace storage
{

  PoolStore::PoolStore(Database &db) : db_(db) {}

  auto PoolStore::make_key(const char *prefix, uint32_t index)
      -> std::array<uint8_t, 16>
  {
    std::array<uint8_t, 16> key{};
    std::memcpy(key.data(), prefix, 8);
    // Big-endian index
    key[8] = static_cast<uint8_t>(index >> 24);
    key[9] = static_cast<uint8_t>(index >> 16);
    key[10] = static_cast<uint8_t>(index >> 8);
    key[11] = static_cast<uint8_t>(index);
    return key;
  }

  auto PoolStore::save(Transaction &txn,
                       std::span<const std::vector<uint8_t>> serialized_txs,
                       std::span<const crypto::KeyImage> spent_key_images)
      -> common::Result<void>
  {

    // Clear existing pool data by iterating and deleting
    {
      auto cursor = txn.cursor(Column::PoolState);
      auto prefix_key = make_key("pool_tx_", 0);
      if (cursor.seek(std::span<const uint8_t>(prefix_key.data(), 8)))
      {
        do
        {
          auto k = cursor.key();
          // Stop if prefix changes
          if (k.size < 8 || std::memcmp(k.data, "pool_tx_", 8) != 0)
            break;
          txn.remove(Column::PoolState,
                     std::span<const uint8_t>(
                         static_cast<const uint8_t *>(k.data), k.size));
        } while (cursor.next());
      }
    }
    {
      auto cursor = txn.cursor(Column::PoolState);
      auto prefix_key = make_key("pool_ki_", 0);
      if (cursor.seek(std::span<const uint8_t>(prefix_key.data(), 8)))
      {
        do
        {
          auto k = cursor.key();
          if (k.size < 8 || std::memcmp(k.data, "pool_ki_", 8) != 0)
            break;
          txn.remove(Column::PoolState,
                     std::span<const uint8_t>(
                         static_cast<const uint8_t *>(k.data), k.size));
        } while (cursor.next());
      }
    }

    // Write transaction count
    uint32_t tx_count = static_cast<uint32_t>(serialized_txs.size());
    auto count_key = make_key(kTxCountKey, 0);
    auto result = txn.put(Column::PoolState,
                          std::span<const uint8_t>(count_key.data(), 12),
                          std::span<const uint8_t>(
                              reinterpret_cast<const uint8_t *>(&tx_count), sizeof(tx_count)));
    if (!result)
      return result;

    // Write each transaction
    for (size_t i = 0; i < serialized_txs.size(); ++i)
    {
      auto key = make_key(kTxPrefix, static_cast<uint32_t>(i));
      auto &tx = serialized_txs[i];
      result = txn.put(Column::PoolState,
                       std::span<const uint8_t>(key.data(), key.size()),
                       std::span<const uint8_t>(tx.data(), tx.size()));
      if (!result)
        return result;
    }

    // Write key image count
    uint32_t ki_count = static_cast<uint32_t>(spent_key_images.size());
    auto ki_count_key = make_key(kKiCountKey, 0);
    result = txn.put(Column::PoolState,
                     std::span<const uint8_t>(ki_count_key.data(), 12),
                     std::span<const uint8_t>(
                         reinterpret_cast<const uint8_t *>(&ki_count), sizeof(ki_count)));
    if (!result)
      return result;

    // Write each key image
    for (size_t i = 0; i < spent_key_images.size(); ++i)
    {
      auto key = make_key(kKiPrefix, static_cast<uint32_t>(i));
      result = txn.put(Column::PoolState,
                       std::span<const uint8_t>(key.data(), key.size()),
                       std::span<const uint8_t>(
                           spent_key_images[i].data(), spent_key_images[i].size()));
      if (!result)
        return result;
    }

    return common::Result<void>::ok();
  }

  auto PoolStore::load_transactions(Transaction &txn)
      -> std::vector<std::vector<uint8_t>>
  {

    std::vector<std::vector<uint8_t>> result;

    auto count_key = make_key(kTxCountKey, 0);
    auto count_result = txn.get(Column::PoolState,
                                std::span<const uint8_t>(count_key.data(), 12));
    if (!count_result)
      return result;

    auto &count_val = count_result.value();
    if (count_val.size < sizeof(uint32_t))
      return result;

    uint32_t tx_count = *static_cast<const uint32_t *>(count_val.data);
    result.reserve(tx_count);

    for (uint32_t i = 0; i < tx_count; ++i)
    {
      auto key = make_key(kTxPrefix, i);
      auto tx_result = txn.get(Column::PoolState,
                               std::span<const uint8_t>(key.data(), key.size()));
      if (tx_result)
      {
        auto &val = tx_result.value();
        result.emplace_back(
            static_cast<const uint8_t *>(val.data),
            static_cast<const uint8_t *>(val.data) + val.size);
      }
    }

    return result;
  }

  auto PoolStore::load_spent_key_images(Transaction &txn)
      -> std::vector<crypto::KeyImage>
  {

    std::vector<crypto::KeyImage> result;

    auto count_key = make_key(kKiCountKey, 0);
    auto count_result = txn.get(Column::PoolState,
                                std::span<const uint8_t>(count_key.data(), 12));
    if (!count_result)
      return result;

    auto &count_val = count_result.value();
    if (count_val.size < sizeof(uint32_t))
      return result;

    uint32_t ki_count = *static_cast<const uint32_t *>(count_val.data);
    result.reserve(ki_count);

    for (uint32_t i = 0; i < ki_count; ++i)
    {
      auto key = make_key(kKiPrefix, i);
      auto ki_result = txn.get(Column::PoolState,
                               std::span<const uint8_t>(key.data(), key.size()));
      if (ki_result)
      {
        auto &val = ki_result.value();
        if (val.size == 32)
        {
          crypto::KeyImage ki;
          std::memcpy(ki.data(), val.data, 32);
          result.push_back(ki);
        }
      }
    }

    return result;
  }

} // namespace storage