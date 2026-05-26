#pragma once

#include "node.h"
#include "message.h"
#include <storage/database.h>
#include <consensus/block_validator.h>
#include <consensus/tx_validator.h>
#include <mempool/tx_pool.h>
#include <common/result.h>
#include <crypto/types.h>
#include <vector>
#include <unordered_map>
#include <atomic>
#include <chrono>
#include <mutex>
#include <optional>

namespace p2p
{

  enum class SyncState
  {
    Idle,
    RequestingChain,
    DownloadingBlocks,
    AwaitingPeerRequest,
    RespondingToPeer,
    Synchronized,
  };

  class SyncClient
  {
  public:
    SyncClient(Node &node,
               storage::Database &db,
               consensus::BlockValidator &block_validator,
               consensus::TxValidator &tx_validator,
               mempool::TxPool &tx_pool);

    auto start() -> common::Result<void>;
    void stop();

    [[nodiscard]] auto is_synchronized() const -> bool;
    [[nodiscard]] auto get_peer_count() const -> size_t;
    [[nodiscard]] auto get_height() const -> uint32_t { return our_height_.load(); }
    [[nodiscard]] auto get_top_block_hash() const -> std::optional<crypto::Hash>;

    [[nodiscard]] auto has_pending_chain_request() const -> bool;
    [[nodiscard]] auto last_chain_request_time() const -> std::chrono::steady_clock::time_point;
    void retry_chain_request();

    void send_keep_alive_to_peers();
    void check_sync_needed();
    void rotate_sync_peer();

    void on_connection(uint64_t conn_id, bool connected);
    void on_message(uint64_t conn_id, const Message &msg);

    void send_pending_chain_request();

    [[nodiscard]] auto get_block_hash(uint32_t height) const -> std::optional<crypto::Hash>;
    [[nodiscard]] auto get_height_from_hash(const crypto::Hash &hash) const -> std::optional<uint32_t>;
    [[nodiscard]] auto has_block(const crypto::Hash &hash) const -> bool;
    [[nodiscard]] auto get_block(const crypto::Hash &hash) const -> std::optional<std::vector<uint8_t>>;

    [[nodiscard]] auto find_contiguous_top_cached() const -> uint32_t;

    auto send_to_peer(uint64_t conn_id, const Message &msg) -> common::Result<void>;
    auto broadcast_to_all(const Message &msg) -> void;

  private:
    Node &node_;
    storage::Database &db_;
    consensus::BlockValidator &block_validator_;
    consensus::TxValidator &tx_validator_;
    mempool::TxPool &tx_pool_;

    std::atomic<bool> running_{false};
    std::atomic<bool> synchronized_{false};
    std::atomic<uint32_t> our_height_{0};
    std::atomic<uint32_t> cached_contiguous_top_{0};
    std::atomic<uint32_t> peer_height_{0};

    bool waiting_for_chain_response_ = false;
    bool downloading_blocks_ = false;
    bool responded_to_peer_request_ = false;
    SyncState sync_state_ = SyncState::Idle;
    std::chrono::steady_clock::time_point last_sync_activity_;
    std::chrono::steady_clock::time_point last_chain_request_;
    mutable std::mutex sync_peer_mutex_;

    std::unordered_map<uint64_t, bool> chain_requested_;
    std::unordered_map<crypto::Hash, uint32_t> known_blocks_;
    std::vector<crypto::Hash> pending_block_ids_;
    std::vector<crypto::Hash> pending_chain_ids_;
    size_t pending_chain_offset_ = 0;
    uint64_t active_sync_peer_ = 0;

    void init_genesis_block();

    void handle_handshake(uint64_t conn_id, const HandshakeRequest &req);
    void handle_handshake_response(uint64_t conn_id, const HandshakeResponse &resp);
    void send_keep_alive(uint64_t conn_id);
    void handle_timed_sync(uint64_t conn_id, const TimedSyncRequest &req);
    void handle_timed_sync_response(uint64_t conn_id, const TimedSyncResponse &resp);
    void handle_new_block(uint64_t conn_id, const NewBlockRequest &req);
    void handle_new_transaction(uint64_t conn_id, const NewTransactionRequest &req);
    void handle_get_objects(uint64_t conn_id, const GetObjectsRequest &req);
    void handle_objects_response(uint64_t conn_id, const ObjectsResponseData &resp);
    void handle_chain_request(uint64_t conn_id, const ChainRequestData &req);
    void handle_chain_response(uint64_t conn_id, const ChainResponseData &resp);
    void handle_new_lite_block(uint64_t conn_id, const NewLiteBlockRequest &req);
    void handle_missing_txs(uint64_t conn_id, const MissingTxsRequest &req);
    void handle_checkpoint_request(uint64_t conn_id, const CheckpointRequestData &req);
    void handle_checkpoint_response(uint64_t conn_id, const CheckpointResponseData &resp);

    [[nodiscard]] auto build_sparse_chain() const -> std::vector<crypto::Hash>;
    void request_chain(uint64_t conn_id);
    void request_next_batch(uint64_t conn_id);
    void process_new_block(const std::string &serialized_block, const crypto::Hash &expected_hash);
    void process_new_transaction(const std::string &serialized_tx);
    void update_contiguous_top(uint32_t new_height);
  };

} // namespace p2p