#include "orphan_pool.h"
#include <algorithm>

namespace mempool
{

  auto OrphanPool::add(const crypto::Hash &tx_hash,
                       std::vector<uint8_t> serialized_tx,
                       size_t missing_output_count,
                       uint64_t receive_time) -> bool
  {
    if (orphans_.contains(tx_hash))
      return false;
    orphans_.emplace(tx_hash, OrphanEntry{
                                  .serialized_tx = std::move(serialized_tx),
                                  .tx_hash = tx_hash,
                                  .receive_time = receive_time,
                                  .missing_outputs = missing_output_count,
                              });
    return true;
  }

  void OrphanPool::remove(const crypto::Hash &tx_hash)
  {
    orphans_.erase(tx_hash);
  }

  auto OrphanPool::get(const crypto::Hash &tx_hash) const -> const OrphanEntry *
  {
    auto it = orphans_.find(tx_hash);
    return (it != orphans_.end()) ? &it->second : nullptr;
  }

  auto OrphanPool::contains(const crypto::Hash &tx_hash) const -> bool
  {
    return orphans_.contains(tx_hash);
  }

  auto OrphanPool::get_all() const -> std::vector<const OrphanEntry *>
  {
    std::vector<const OrphanEntry *> result;
    result.reserve(orphans_.size());
    for (const auto &[_, entry] : orphans_)
      result.push_back(&entry);
    return result;
  }

  auto OrphanPool::purge_expired(uint64_t current_time, uint64_t ttl_seconds) -> size_t
  {
    std::vector<crypto::Hash> expired;
    for (const auto &[hash, entry] : orphans_)
    {
      if (current_time - entry.receive_time > ttl_seconds)
        expired.push_back(hash);
    }
    for (const auto &hash : expired)
      orphans_.erase(hash);
    return expired.size();
  }

} // namespace mempool