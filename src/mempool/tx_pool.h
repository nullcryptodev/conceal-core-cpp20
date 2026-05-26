#pragma once

#include <serialization/transaction_types.h>
#include <crypto/types.h>
#include <common/result.h>
#include <vector>
#include <unordered_set>
#include <unordered_map>
#include <map>
#include <chrono>
#include <memory>
#include <optional>

namespace mempool
{

    struct TxPoolEntry
    {
        std::vector<uint8_t> serialized_tx;
        cn::Transaction tx;
        crypto::Hash tx_hash;
        crypto::Hash tx_prefix_hash;
        uint64_t fee = 0;
        uint64_t fee_per_byte = 0;
        size_t size = 0;
        uint64_t receive_time = 0;
        uint64_t max_used_block_height = 0;
        crypto::Hash max_used_block_id;
        std::vector<crypto::KeyImage> spent_key_images;

        [[nodiscard]] auto is_expired(uint64_t current_time, uint64_t ttl) const -> bool
        {
            return (current_time - receive_time) > ttl;
        }
    };

    class TxPool
    {
    public:
        explicit TxPool(size_t max_size_bytes = 128 * 1024 * 1024);

        [[nodiscard]] auto add_tx(std::vector<uint8_t> serialized_tx,
                                  uint64_t current_time) -> common::Result<void>;
        void remove_tx(const crypto::Hash &tx_hash);
        void remove_by_key_images(const std::vector<crypto::KeyImage> &key_images);

        [[nodiscard]] auto get_txs_by_fee() const -> std::vector<const TxPoolEntry *>;
        [[nodiscard]] auto get_tx(const crypto::Hash &tx_hash) const -> const TxPoolEntry *;
        [[nodiscard]] auto has_key_image(const crypto::KeyImage &ki) const -> bool;
        [[nodiscard]] auto get_all_key_images() const -> std::vector<crypto::KeyImage>;

        auto purge_expired(uint64_t current_time, uint64_t ttl_seconds) -> size_t;
        auto purge_conflicts(const std::vector<crypto::KeyImage> &spent_in_blocks) -> size_t;

        [[nodiscard]] auto size() const -> size_t { return entries_.size(); }
        [[nodiscard]] auto total_bytes() const -> size_t { return total_bytes_; }
        [[nodiscard]] auto contains(const crypto::Hash &tx_hash) const -> bool;
        [[nodiscard]] auto get_serialized_txs() const -> std::vector<std::vector<uint8_t>>;

    private:
        std::unordered_map<crypto::Hash, TxPoolEntry, std::hash<crypto::Hash>> entries_;
        std::unordered_map<crypto::KeyImage, crypto::Hash, std::hash<crypto::KeyImage>> spent_key_images_;
        std::map<std::pair<uint64_t, crypto::Hash>, crypto::Hash> fee_index_;

        size_t max_size_bytes_;
        size_t total_bytes_ = 0;

        void evict_if_needed(size_t incoming_size);
        [[nodiscard]] static auto compute_fee(const cn::Transaction &tx, uint32_t current_height) -> uint64_t;
        [[nodiscard]] auto validate_for_pool(const cn::Transaction &tx, size_t blob_size,
                                             uint64_t current_time, uint32_t current_height) -> common::Result<void>;
    };

} // namespace mempool