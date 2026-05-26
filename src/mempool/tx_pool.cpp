#include "tx_pool.h"
#include <serialization/kv_binary.h>
#include <serialization/binary_stream.h>
#include <serialization/transaction_serialize.h>
#include <serialization/transaction_extra.h>
#include <consensus/rules.h>
#include <crypto/hash.h>
#include <algorithm>
#include <chrono>

namespace mempool
{

  namespace
  {
    using namespace consensus;

    // Extract key images from a transaction
    auto extract_key_images(const cn::Transaction &tx) -> std::vector<crypto::KeyImage>
    {
      std::vector<crypto::KeyImage> result;
      for (const auto &input : tx.inputs)
      {
        if (std::holds_alternative<cn::KeyInput>(input))
        {
          result.push_back(std::get<cn::KeyInput>(input).key_image);
        }
      }
      return result;
    }

    // Get current height from a time-based estimate (for mempool use)
    // In production this comes from the blockchain
    auto estimate_current_height(uint64_t current_time) -> uint32_t
    {
      // Genesis was 2018-05-23, blocks every 120 seconds
      constexpr uint64_t kGenesisTime = 1527078920;
      if (current_time <= kGenesisTime)
        return 0;
      return static_cast<uint32_t>((current_time - kGenesisTime) / kDifficultyTarget);
    }
  }

  // Construction
  TxPool::TxPool(size_t max_size_bytes)
      : max_size_bytes_(max_size_bytes) {}

  // Adding transactions
  auto TxPool::add_tx(std::vector<uint8_t> serialized_tx, uint64_t current_time)
      -> common::Result<void>
  {

    // Deserialize
    cn::Transaction tx;
    try
    {
      auto data = std::span<const uint8_t>(serialized_tx);
      // Skip KVBinary header if present
      tx = serialization::from_binary<cn::Transaction>(data);
    }
    catch (const std::exception &e)
    {
      return common::Result<void>::err("Failed to deserialize transaction: " +
                                       std::string(e.what()));
    }

    size_t blob_size = serialized_tx.size();
    uint32_t current_height = estimate_current_height(current_time);

    // Validate
    auto result = validate_for_pool(tx, blob_size, current_time, current_height);
    if (!result)
      return result;

    // Compute hashes
    auto tx_hash = crypto::cn_fast_hash(serialized_tx);
    serialization::BinaryOutputStream stream;
    serialization::KvBinarySerializer ser(serialization::ISerializer::Type::OUTPUT, stream);
    cn::TransactionPrefix mutable_prefix = static_cast<const cn::TransactionPrefix &>(tx);
    cn::serialize(mutable_prefix, ser);
    auto prefix_blob = std::move(stream).take();
    auto prefix_hash = crypto::cn_fast_hash(prefix_blob);

    // Check for duplicate
    if (entries_.contains(tx_hash))
    {
      return common::Result<void>::err("Transaction already in pool");
    }

    // Check for double-spend within pool
    auto key_images = extract_key_images(tx);
    for (const auto &ki : key_images)
    {
      if (spent_key_images_.contains(ki))
      {
        return common::Result<void>::err("Key image already spent in pool: " +
                                         ki.to_hex());
      }
    }

    // Compute fee
    uint64_t fee = compute_fee(tx, current_height);
    uint64_t fee_per_byte = (blob_size > 0) ? (fee * 1000 / blob_size) : 0;

    // Make room if needed
    evict_if_needed(blob_size);

    // Build entry
    TxPoolEntry entry{
        .serialized_tx = std::move(serialized_tx),
        .tx = std::move(tx),
        .tx_hash = tx_hash,
        .tx_prefix_hash = prefix_hash,
        .fee = fee,
        .fee_per_byte = fee_per_byte,
        .size = blob_size,
        .receive_time = current_time,
        .spent_key_images = std::move(key_images),
    };

    // Store
    auto hash_copy = tx_hash;
    total_bytes_ += blob_size;
    entries_.emplace(hash_copy, std::move(entry));

    // Index by fee
    fee_index_.emplace(std::make_pair(fee_per_byte, hash_copy), hash_copy);

    // Index key images
    for (const auto &ki : entries_[hash_copy].spent_key_images)
    {
      spent_key_images_[ki] = hash_copy;
    }

    return common::Result<void>::ok();
  }

  // Removing
  void TxPool::remove_tx(const crypto::Hash &tx_hash)
  {
    auto it = entries_.find(tx_hash);
    if (it == entries_.end())
      return;

    // Remove from fee index
    fee_index_.erase({it->second.fee_per_byte, tx_hash});

    // Remove key images
    for (const auto &ki : it->second.spent_key_images)
    {
      spent_key_images_.erase(ki);
    }

    total_bytes_ -= it->second.size;
    entries_.erase(it);
  }

  void TxPool::remove_by_key_images(const std::vector<crypto::KeyImage> &key_images)
  {
    std::unordered_set<crypto::Hash, std::hash<crypto::Hash>> to_remove;

    for (const auto &ki : key_images)
    {
      auto it = spent_key_images_.find(ki);
      if (it != spent_key_images_.end())
      {
        to_remove.insert(it->second);
      }
    }

    for (const auto &hash : to_remove)
    {
      remove_tx(hash);
    }
  }

  // Querying
  auto TxPool::get_txs_by_fee() const -> std::vector<const TxPoolEntry *>
  {
    std::vector<const TxPoolEntry *> result;
    result.reserve(entries_.size());

    // Fee index is sorted by (fee_per_byte, hash) — ascending
    // We want descending (highest fee first)
    for (auto it = fee_index_.rbegin(); it != fee_index_.rend(); ++it)
    {
      auto entry_it = entries_.find(it->second);
      if (entry_it != entries_.end())
      {
        result.push_back(&entry_it->second);
      }
    }

    return result;
  }

  auto TxPool::get_tx(const crypto::Hash &tx_hash) const -> const TxPoolEntry *
  {
    auto it = entries_.find(tx_hash);
    return (it != entries_.end()) ? &it->second : nullptr;
  }

  auto TxPool::has_key_image(const crypto::KeyImage &ki) const -> bool
  {
    return spent_key_images_.contains(ki);
  }

  auto TxPool::get_all_key_images() const -> std::vector<crypto::KeyImage>
  {
    std::vector<crypto::KeyImage> result;
    result.reserve(spent_key_images_.size());
    for (const auto &[ki, _] : spent_key_images_)
    {
      result.push_back(ki);
    }
    return result;
  }

  auto TxPool::contains(const crypto::Hash &tx_hash) const -> bool
  {
    return entries_.contains(tx_hash);
  }

  // Maintenance
  auto TxPool::purge_expired(uint64_t current_time, uint64_t ttl_seconds) -> size_t
  {
    std::vector<crypto::Hash> expired;

    for (const auto &[hash, entry] : entries_)
    {
      if (entry.is_expired(current_time, ttl_seconds))
      {
        expired.push_back(hash);
      }
    }

    for (const auto &hash : expired)
    {
      remove_tx(hash);
    }

    return expired.size();
  }

  auto TxPool::purge_conflicts(const std::vector<crypto::KeyImage> &spent_in_blocks) -> size_t
  {
    size_t before = entries_.size();
    remove_by_key_images(spent_in_blocks);
    return before - entries_.size();
  }

  // Persistence
  auto TxPool::get_serialized_txs() const -> std::vector<std::vector<uint8_t>>
  {
    std::vector<std::vector<uint8_t>> result;
    result.reserve(entries_.size());

    // Return in fee order
    for (auto it = fee_index_.rbegin(); it != fee_index_.rend(); ++it)
    {
      auto entry_it = entries_.find(it->second);
      if (entry_it != entries_.end())
      {
        result.push_back(entry_it->second.serialized_tx);
      }
    }

    return result;
  }

  // Internal: eviction
  void TxPool::evict_if_needed(size_t incoming_size)
  {
    while (total_bytes_ + incoming_size > max_size_bytes_ && !entries_.empty())
    {
      // Evict lowest fee (first in fee_index_)
      auto it = fee_index_.begin();
      if (it != fee_index_.end())
      {
        remove_tx(it->second);
      }
    }
  }

  // Internal: fee computation
  auto TxPool::compute_fee(const cn::Transaction &tx, uint32_t current_height) -> uint64_t
  {
    uint64_t total_in = 0;
    uint64_t total_out = 0;

    for (const auto &input : tx.inputs)
    {
      if (std::holds_alternative<cn::KeyInput>(input))
      {
        total_in += std::get<cn::KeyInput>(input).amount;
      }
      else if (std::holds_alternative<cn::MultisignatureInput>(input))
      {
        total_in += std::get<cn::MultisignatureInput>(input).amount;
      }
    }

    for (const auto &output : tx.outputs)
    {
      total_out += output.amount;
    }

    // Coinbase has no fee
    if (tx.inputs.size() == 1 && std::holds_alternative<cn::BaseInput>(tx.inputs[0]))
    {
      return 0;
    }

    if (total_out > total_in)
    {
      // Interest-bearing transactions may have outputs > inputs
      // The fee is the minimum in that case
      return get_minimum_fee(current_height);
    }

    return total_in - total_out;
  }

  // Internal: pool validation
  auto TxPool::validate_for_pool(
      const cn::Transaction &tx,
      size_t blob_size,
      uint64_t /*current_time*/,
      uint32_t current_height) -> common::Result<void>
  {

    // Size check
    size_t max_tx_size = consensus::kMaxBlockSizeInitial +
                         static_cast<size_t>((current_height * consensus::kMaxBlockSizeGrowthNum) /
                                             consensus::kMaxBlockSizeGrowthDenom);
    max_tx_size = std::max(max_tx_size, consensus::kMaxBlockSizeInitial);
    max_tx_size -= consensus::kCoinbaseBlobReservedSize;

    if (blob_size > max_tx_size)
    {
      return common::Result<void>::err("Transaction too large: " +
                                       std::to_string(blob_size) + " > " +
                                       std::to_string(max_tx_size));
    }

    // Version check
    if (tx.version > consensus::kTxVersion3)
    {
      return common::Result<void>::err("Unsupported transaction version: " +
                                       std::to_string(tx.version));
    }

    // Must have at least one input
    if (tx.inputs.empty())
    {
      return common::Result<void>::err("Transaction has no inputs");
    }

    // Must have at least one output (or be a valid type)
    if (tx.outputs.empty())
    {
      return common::Result<void>::err("Transaction has no outputs");
    }

    // Coinbase not allowed in mempool
    if (tx.inputs.size() == 1 && std::holds_alternative<cn::BaseInput>(tx.inputs[0]))
    {
      return common::Result<void>::err("Coinbase transaction not allowed in mempool");
    }

    // Check for money overflow
    uint64_t total_out = 0;
    for (const auto &out : tx.outputs)
    {
      if (total_out > UINT64_MAX - out.amount)
      {
        return common::Result<void>::err("Output amount overflow");
      }
      total_out += out.amount;
    }

    // Check outputs are valid
    for (const auto &out : tx.outputs)
    {
      if (out.amount == 0)
      {
        return common::Result<void>::err("Zero amount output");
      }
    }

    // Check input types supported
    for (const auto &input : tx.inputs)
    {
      if (!std::holds_alternative<cn::KeyInput>(input) &&
          !std::holds_alternative<cn::MultisignatureInput>(input) &&
          !std::holds_alternative<cn::BaseInput>(input))
      {
        return common::Result<void>::err("Unsupported input type");
      }
    }

    // Signatures must match inputs
    if (tx.signatures.size() != tx.inputs.size())
    {
      return common::Result<void>::err("Signature count mismatch");
    }

    return common::Result<void>::ok();
  }

} // namespace mempool