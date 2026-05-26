#include "sync_manager.h"
#include <fstream>
#include <chrono>

namespace wallet_rpc
{

  SyncManager::SyncManager(const std::string &data_dir,
                           const wallet::Account &account)
      : data_dir_(data_dir), account_(account) {}

  void SyncManager::start(ProgressFn on_progress, OutputFn on_outputs)
  {
    if (running_)
      return;
    running_ = true;
    on_progress_ = std::move(on_progress);
    on_outputs_ = std::move(on_outputs);

    scan_height_ = load_checkpoint();
    thread_ = std::thread(&SyncManager::run_loop, this);
  }

  void SyncManager::stop()
  {
    running_ = false;
    if (thread_.joinable())
      thread_.join();
  }

  void SyncManager::run_loop()
  {
    SyncProgress progress;
    progress.phase = SyncProgress::SCANNING;

    // In a full implementation, this would:
    // 1. Connect to daemon (or open local MDBX)
    // 2. Get current chain height
    // 3. Scan blocks from scan_height_ to chain tip
    // 4. Call wallet::output_scanner for each block
    // 5. Report progress and found outputs

    while (running_)
    {
      // Placeholder: periodic scan
      std::this_thread::sleep_for(std::chrono::seconds(30));

      if (on_progress_)
      {
        on_progress_(progress);
      }
    }
  }

  auto SyncManager::load_checkpoint() -> uint32_t
  {
    std::ifstream f(data_dir_ + "/sync_progress.bin", std::ios::binary);
    if (!f)
      return 0;
    uint32_t h = 0;
    f.read(reinterpret_cast<char *>(&h), sizeof(h));
    return f ? h : 0;
  }

  void SyncManager::save_checkpoint(uint32_t height)
  {
    std::ofstream f(data_dir_ + "/sync_progress.bin",
                    std::ios::binary | std::ios::trunc);
    if (f)
      f.write(reinterpret_cast<const char *>(&height), sizeof(height));
  }

} // namespace wallet_rpc