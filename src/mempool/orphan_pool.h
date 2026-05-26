#pragma once

#include <crypto/types.h>
#include <vector>
#include <unordered_map>
#include <cstdint>

namespace mempool
{

  struct OrphanEntry
  {
    std::vector<uint8_t> serialized_tx;
    crypto::Hash tx_hash;
    uint64_t receive_time = 0;
    size_t missing_outputs = 0;
  };

  class OrphanPool
  {
  public:
    OrphanPool() = default;

    auto add(const crypto::Hash &tx_hash,
             std::vector<uint8_t> serialized_tx,
             size_t missing_output_count,
             uint64_t receive_time) -> bool;

    void remove(const crypto::Hash &tx_hash);

    [[nodiscard]] auto get(const crypto::Hash &tx_hash) const -> const OrphanEntry *;
    [[nodiscard]] auto contains(const crypto::Hash &tx_hash) const -> bool;
    [[nodiscard]] auto get_all() const -> std::vector<const OrphanEntry *>;
    auto purge_expired(uint64_t current_time, uint64_t ttl_seconds) -> size_t;
    [[nodiscard]] auto size() const -> size_t { return orphans_.size(); }

  private:
    std::unordered_map<crypto::Hash, OrphanEntry, std::hash<crypto::Hash>> orphans_;
  };

} // namespace mempool