#pragma once

#include "types.h"
#include "account.h"
#include <storage/database.h>
#include <p2p/node.h>
#include <common/result.h>
#include <atomic>
#include <thread>
#include <vector>
#include <mutex>
#include <functional>

namespace wallet
{

  // Wallet syncer
  //
  // Scans the blockchain for outputs belonging to this wallet.
  // Supports two modes:
  //   - Local: direct MDBX scan (fast, multi-threaded)
  //   - Remote: via RPC (lightweight, no local chain needed)

  class Syncer
  {
  public:
    Syncer(const Account &account, const SyncConfig &config);
    ~Syncer();

    // Lifecycle
    auto start() -> common::Result<void>;
    void stop();
    [[nodiscard]] auto is_running() const -> bool { return running_; }

    // Status
    [[nodiscard]] auto get_state() const -> SyncState;
    [[nodiscard]] auto get_progress() const -> std::pair<uint32_t, uint32_t>; // current, total

    // Results
    [[nodiscard]] auto get_new_outputs() const -> std::vector<FoundOutput>;

    // Callbacks
    void set_on_output(std::function<void(const FoundOutput &)> callback);
    void set_on_progress(std::function<void(uint32_t, uint32_t)> callback);

  private:
    const Account &account_;
    SyncConfig config_;
    std::atomic<bool> running_{false};

    // Scan state
    std::atomic<uint32_t> scanned_height_{0};
    std::atomic<uint32_t> total_height_{0};
    mutable std::mutex results_mutex_;
    std::vector<FoundOutput> results_;

    // Callbacks
    std::function<void(const FoundOutput &)> on_output_;
    std::function<void(uint32_t, uint32_t)> on_progress_;

    // Threads
    std::vector<std::thread> scan_threads_;
    std::thread progress_thread_;

    // Local scan
    auto scan_local() -> common::Result<void>;
    void scan_block_range(uint32_t start, uint32_t end, storage::Database &db);

    // Remote scan
    auto scan_remote() -> common::Result<void>;

    // Helpers
    auto process_output(const FoundOutput &output) -> void;
    auto save_checkpoint(uint32_t height) -> void;
    auto load_checkpoint() -> uint32_t;
  };

} // namespace wallet