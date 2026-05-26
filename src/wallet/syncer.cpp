#include "syncer.h"
#include "output_scanner.h"
#include <storage/block_store.h>
#include <common/hex.h>
#include <fstream>
#include <thread>

namespace wallet
{

  Syncer::Syncer(const Account &account, const SyncConfig &config)
      : account_(account), config_(config) {}

  Syncer::~Syncer()
  {
    stop();
  }

  auto Syncer::start() -> common::Result<void>
  {
    if (running_)
      return common::Result<void>::ok();
    running_ = true;

    if (config_.mode == SyncMode::Local)
    {
      return scan_local();
    }
    else
    {
      return scan_remote();
    }
  }

  void Syncer::stop()
  {
    running_ = false;
    for (auto &t : scan_threads_)
    {
      if (t.joinable())
        t.join();
    }
    if (progress_thread_.joinable())
      progress_thread_.join();
  }

  auto Syncer::get_state() const -> SyncState
  {
    SyncState state;
    state.scanned_height = scanned_height_;
    state.new_outputs = get_new_outputs();
    return state;
  }

  auto Syncer::get_progress() const -> std::pair<uint32_t, uint32_t>
  {
    return {scanned_height_.load(), total_height_.load()};
  }

  auto Syncer::get_new_outputs() const -> std::vector<FoundOutput>
  {
    std::lock_guard lock(results_mutex_);
    return results_;
  }

  void Syncer::set_on_output(std::function<void(const FoundOutput &)> callback)
  {
    on_output_ = std::move(callback);
  }

  void Syncer::set_on_progress(std::function<void(uint32_t, uint32_t)> callback)
  {
    on_progress_ = std::move(callback);
  }

  // Local scan
  auto Syncer::scan_local() -> common::Result<void>
  {
    // Open the database
    storage::DatabaseConfig db_config;
    db_config.data_dir = config_.data_dir;
    db_config.read_only = true;

    storage::Database db(db_config);
    storage::BlockStore block_store(db);
    auto txn = db.begin_read_txn();

    uint32_t top_height = block_store.top_height(txn);
    if (top_height == 0)
    {
      return common::Result<void>::err("Empty blockchain");
    }

    // Check for resume
    uint32_t last_scanned = load_checkpoint();
    uint32_t start = std::max(config_.start_height, last_scanned + 1);
    uint32_t end = config_.end_height > 0
                       ? std::min(config_.end_height, top_height)
                       : top_height;

    total_height_ = end;
    scanned_height_ = start;

    if (start > end)
    {
      return common::Result<void>::ok();
    }

    // Determine thread count
    unsigned int num_threads = config_.num_threads;
    if (num_threads == 0)
    {
      num_threads = std::thread::hardware_concurrency();
      if (num_threads == 0)
        num_threads = 4;
    }

    uint32_t blocks_per_thread = (end - start + 1) / num_threads;

    for (unsigned int t = 0; t < num_threads; ++t)
    {
      uint32_t thread_start = start + (t * blocks_per_thread);
      uint32_t thread_end = (t == num_threads - 1)
                                ? end
                                : thread_start + blocks_per_thread - 1;

      scan_threads_.emplace_back([this, thread_start, thread_end, &db]()
                                 { scan_block_range(thread_start, thread_end, db); });
    }

    // Progress reporting thread
    if (on_progress_)
    {
      progress_thread_ = std::thread([this]()
                                     {
            while (running_) {
                std::this_thread::sleep_for(std::chrono::seconds(2));
                if (on_progress_) {
                    on_progress_(scanned_height_.load(), total_height_.load());
                }
            } });
    }

    return common::Result<void>::ok();
  }

  void Syncer::scan_block_range(uint32_t start, uint32_t end, storage::Database &db)
  {
    std::atomic<uint64_t> blocks_processed{0};
    std::mutex results_mutex;
    std::vector<FoundOutput> thread_results;

    ScanContext ctx{db, account_, thread_results, results_mutex, blocks_processed};

    for (uint32_t h = start; h <= end && running_; ++h)
    {
      scan_single_block(h, ctx);

      // Update progress
      uint32_t current = scanned_height_.load();
      if (h > current)
      {
        scanned_height_.store(h);
      }

      // Save checkpoint periodically
      if (h % 1000 == 0)
      {
        save_checkpoint(h);
      }

      // Merge thread results into main results
      {
        std::lock_guard lock(results_mutex_);
        results_.insert(results_.end(),
                        thread_results.begin(), thread_results.end());
        thread_results.clear();
      }
    }
  }

  // Remote scan TODO
  auto Syncer::scan_remote() -> common::Result<void>
  {
    // Remote scanning via RPC
    // This would:
    // 1. Connect to the RPC endpoint
    // 2. Get the current blockchain height
    // 3. Request blocks in batches
    // 4. Scan each block for our outputs
    // 5. Handle view tags from the daemon's filter records

    return common::Result<void>::err("Remote scan not yet implemented");
  }

  // Helpers
  void Syncer::process_output(const FoundOutput &output)
  {
    if (on_output_)
    {
      on_output_(output);
    }
  }

  void Syncer::save_checkpoint(uint32_t height)
  {
    std::string path = config_.data_dir + "/wallet_scan_progress.dat";
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (file)
    {
      file.write(reinterpret_cast<const char *>(&height), sizeof(height));
    }
  }

  auto Syncer::load_checkpoint() -> uint32_t
  {
    std::string path = config_.data_dir + "/wallet_scan_progress.dat";
    std::ifstream file(path, std::ios::binary);
    if (!file)
      return 0;

    uint32_t height = 0;
    file.read(reinterpret_cast<char *>(&height), sizeof(height));
    return file ? height : 0;
  }

} // namespace wallet