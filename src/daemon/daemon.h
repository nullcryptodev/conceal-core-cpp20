#pragma once

#include "daemon_config.h"
#include <storage/database.h>
#include <consensus/block_validator.h>
#include <consensus/tx_validator.h>
#include <consensus/checkpoint.h>
#include <mempool/tx_pool.h>
#include <p2p/node.h>
#include <p2p/sync_client.h>
#include <memory>
#include <atomic>
#include <thread>

namespace conceald
{

  class Daemon
  {
  public:
    explicit Daemon(const DaemonConfig &config);
    ~Daemon();

    // Lifecycle
    auto start() -> bool;
    void stop();
    auto is_running() const -> bool { return running_; }

    // Status
    auto get_height() const -> uint32_t;
    auto get_top_block_hash() const -> std::string;
    auto get_connection_count() const -> size_t;
    auto get_difficulty() const -> uint64_t;

    // Components (for RPC handler)
    auto database() -> storage::Database & { return *db_; }
    auto mempool() -> mempool::TxPool & { return *tx_pool_; }
    auto block_validator() -> consensus::BlockValidator & { return *block_validator_; }
    auto tx_validator() -> consensus::TxValidator & { return *tx_validator_; }
    auto checkpoint_manager() -> consensus::CheckpointManager & { return *checkpoints_; }
    auto p2p_node() -> p2p::Node & { return *p2p_node_; }

  private:
    DaemonConfig config_;
    std::atomic<bool> running_{false};

    // Core components
    std::unique_ptr<storage::Database> db_;
    std::unique_ptr<consensus::BlockValidator> block_validator_;
    std::unique_ptr<consensus::TxValidator> tx_validator_;
    std::unique_ptr<consensus::CheckpointManager> checkpoints_;
    std::unique_ptr<mempool::TxPool> tx_pool_;

    // P2P
    std::unique_ptr<p2p::Node> p2p_node_;
    std::unique_ptr<p2p::SyncClient> sync_client_;

    // Background tasks
    std::thread maintenance_thread_;
    void maintenance_loop();
  };

} // namespace conceald