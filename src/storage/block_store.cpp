#include "block_store.h"
#include <cstring>
#include <iomanip>
#include <sstream>
#include <serialization/kv_binary.h>
#include <serialization/transaction_serialize.h>

namespace storage
{

  auto height_key(uint32_t height) -> std::array<uint8_t, 4>
  {
    std::array<uint8_t, 4> key{};
    key[0] = static_cast<uint8_t>(height);
    key[1] = static_cast<uint8_t>(height >> 8);
    key[2] = static_cast<uint8_t>(height >> 16);
    key[3] = static_cast<uint8_t>(height >> 24);
    return key;
  }

  auto string_key(const char *prefix, uint32_t height) -> std::string
  {
    std::ostringstream oss;
    oss << prefix << std::setw(8) << std::setfill('0') << height;
    return oss.str();
  }

  BlockStore::BlockStore(Database &db) : db_(db) {}

  auto BlockStore::push_block(Transaction &txn,
                              uint32_t height,
                              const crypto::Hash &hash,
                              std::span<const uint8_t> serialized_block,
                              const BlockHeaderRecord &header) -> common::Result<void>
  {
    auto hkey = height_key(height);
    auto result = txn.put(Column::Heights,
                          std::span<const uint8_t>(hkey.data(), hkey.size()),
                          std::span<const uint8_t>(hash.data(), hash.size()));
    if (!result)
      return result;

    auto be_key = string_key("be_", height);
    result = txn.put(Column::BlockEntries,
                     std::span<const uint8_t>(reinterpret_cast<const uint8_t *>(be_key.data()), be_key.size()),
                     serialized_block);
    if (!result)
      return result;

    auto hdr_key = string_key("hdr_", height);
    result = txn.put(Column::BlockHeaders,
                     std::span<const uint8_t>(reinterpret_cast<const uint8_t *>(hdr_key.data()), hdr_key.size()),
                     std::span<const uint8_t>(reinterpret_cast<const uint8_t *>(&header), sizeof(header)));
    return result;
  }

  auto BlockStore::pop_block(Transaction &txn,
                             uint32_t height,
                             const crypto::Hash &hash) -> common::Result<void>
  {
    auto hkey = height_key(height);
    txn.remove(Column::Heights, std::span<const uint8_t>(hkey.data(), hkey.size()));

    auto be_key = string_key("be_", height);
    txn.remove(Column::BlockEntries, std::span<const uint8_t>(reinterpret_cast<const uint8_t *>(be_key.data()), be_key.size()));

    auto hdr_key = string_key("hdr_", height);
    txn.remove(Column::BlockHeaders, std::span<const uint8_t>(reinterpret_cast<const uint8_t *>(hdr_key.data()), hdr_key.size()));

    auto fr_key = string_key("fr_", height);
    txn.remove(Column::FilterRecords, std::span<const uint8_t>(reinterpret_cast<const uint8_t *>(fr_key.data()), fr_key.size()));

    (void)hash;
    return common::Result<void>::ok();
  }

  auto BlockStore::get_block(Transaction &txn, uint32_t height)
      -> common::Result<std::vector<uint8_t>>
  {
    auto key = string_key("be_", height);
    auto result = txn.get(Column::BlockEntries,
                          std::span<const uint8_t>(reinterpret_cast<const uint8_t *>(key.data()), key.size()));
    if (!result)
      return common::Result<std::vector<uint8_t>>::err(result.error());

    auto &val = result.value();
    return common::Result<std::vector<uint8_t>>::ok(
        std::vector<uint8_t>(
            static_cast<const uint8_t *>(val.data),
            static_cast<const uint8_t *>(val.data) + val.size));
  }

  auto BlockStore::get_header(Transaction &txn, uint32_t height)
      -> common::Result<BlockHeaderRecord>
  {
    auto key = string_key("hdr_", height);
    auto result = txn.get(Column::BlockHeaders,
                          std::span<const uint8_t>(reinterpret_cast<const uint8_t *>(key.data()), key.size()));
    if (!result)
      return common::Result<BlockHeaderRecord>::err(result.error());

    auto &val = result.value();
    if (val.size != sizeof(BlockHeaderRecord))
      return common::Result<BlockHeaderRecord>::err("corrupt header record");

    BlockHeaderRecord header;
    std::memcpy(&header, val.data, sizeof(header));
    return common::Result<BlockHeaderRecord>::ok(header);
  }

  auto BlockStore::get_headers_range(Transaction &txn,
                                     uint32_t start_height,
                                     uint32_t count)
      -> std::vector<BlockHeaderRecord>
  {
    std::vector<BlockHeaderRecord> result;
    result.reserve(count);

    auto cursor = txn.cursor(Column::BlockHeaders);
    auto start_key = string_key("hdr_", start_height);

    if (cursor.seek(std::span<const uint8_t>(reinterpret_cast<const uint8_t *>(start_key.data()), start_key.size())))
    {
      do
      {
        auto val = cursor.value();
        if (val.size == sizeof(BlockHeaderRecord))
        {
          BlockHeaderRecord hdr;
          std::memcpy(&hdr, val.data, sizeof(hdr));
          result.push_back(hdr);
        }
      } while (result.size() < count && cursor.next());
    }

    return result;
  }

  auto BlockStore::get_hash_at_height(Transaction &txn, uint32_t height)
      -> common::Result<crypto::Hash>
  {
    auto key = height_key(height);
    auto result = txn.get(Column::Heights,
                          std::span<const uint8_t>(key.data(), key.size()));
    if (!result)
      return common::Result<crypto::Hash>::err(result.error());

    auto &val = result.value();
    if (val.size != 32)
      return common::Result<crypto::Hash>::err("corrupt hash record");

    crypto::Hash hash;
    std::memcpy(hash.data(), val.data, 32);
    return common::Result<crypto::Hash>::ok(hash);
  }

  auto BlockStore::top_height(Transaction &txn) const -> uint32_t
  {
    auto count = db_.entry_count(Column::Heights);
    return count > 0 ? static_cast<uint32_t>(count - 1) : 0;
  }

  auto BlockStore::find_contiguous_top(Transaction &txn) const -> uint32_t
  {
    uint32_t top = 0;

    for (uint32_t h = 0;; ++h)
    {
      auto key = height_key(h);
      auto result = txn.get(Column::Heights,
                            std::span<const uint8_t>(key.data(), key.size()));
      if (!result)
        break;
      top = h;
    }

    return top;
  }

} // namespace storage