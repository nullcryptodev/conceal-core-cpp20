#pragma once

#include <wallet/types.h>
#include <wallet/account.h>
#include <wallet/output_scanner.h>
#include <crypto/types.h>
#include <string>
#include <vector>
#include <atomic>
#include <thread>
#include <mutex>
#include <functional>

namespace wallet_rpc
{

  // Sync Manager
  //
  // Handles wallet synchronization: scans the blockchain for outputs
  // belonging to the wallet. Supports two modes:
  //   - Local: direct MDBX scan (bundled daemon)
  //   - Remote: via RPC (lightweight)

  struct SyncProgress
  {
    enum Phase
    {
      IDLE,
      SCANNING,
      COMPLETE,
      ERROR
    };

    Phase phase = IDLE;
    uint32_t total_blocks = 0;
    uint32_t scanned_blocks = 0;
    uint32_t found_outputs = 0;
    std::string error;
  };

  class SyncManager
  {
  public:
    using ProgressFn = std::function<void(const SyncProgress &)>;
    using OutputFn = std::function<void(const std::vector<wallet::FoundOutput> &)>;

    SyncManager(const std::string &data_dir,
                const wallet::Account &account);

    // Lifecycle
    void start(ProgressFn on_progress, OutputFn on_outputs);
    void stop();
    auto is_running() const -> bool { return running_; }

    // State
    auto last_scanned_height() const -> uint32_t { return scan_height_; }

  private:
    std::string data_dir_;
    const wallet::Account &account_;
    std::atomic<bool> running_{false};
    std::atomic<uint32_t> scan_height_{0};
    std::thread thread_;
    ProgressFn on_progress_;
    OutputFn on_outputs_;

    void run_loop();
    auto load_checkpoint() -> uint32_t;
    void save_checkpoint(uint32_t height);
  };

} // namespace wallet_rpc