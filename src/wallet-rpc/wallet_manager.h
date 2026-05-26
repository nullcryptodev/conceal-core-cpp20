#pragma once

#include "state_manager.h"
#include "sync_manager.h"
#include "daemon_client.h"
#include <wallet/types.h>
#include <wallet/account.h>
#include <wallet/output_selector.h>
#include <wallet/tx_builder.h>
#include <common/result.h>
#include <string>
#include <vector>
#include <atomic>
#include <mutex>
#include <memory>

namespace wallet_rpc
{

  // Wallet status
  struct WalletStatus
  {
    bool locked = true;
    uint32_t block_height = 0;
    uint64_t balance = 0;
    uint64_t unlocked_balance = 0;
    size_t output_count = 0;
    size_t transaction_count = 0;
    SyncProgress sync;
    std::string address;
  };

  // Transfer request/result
  struct TransferRequest
  {
    std::string address;
    uint64_t amount = 0;
    std::string payment_id;
    uint64_t mixin = 5;
    uint64_t fee = 0; // 0 = auto
  };

  struct TransferResult
  {
    bool success = false;
    std::string tx_hash;
    std::string tx_blob_hex;
    uint64_t fee = 0;
    std::string error;
  };

  // Wallet Manager
  //
  // Single-wallet manager. Handles wallet lifecycle, key management,
  // balance tracking, and transaction building.

  class WalletManager
  {
  public:
    WalletManager(const std::string &data_dir,
                  const std::string &daemon_host,
                  uint16_t daemon_port);
    ~WalletManager();

    // Wallet lifecycle
    auto create_wallet(const std::string &password) -> common::Result<std::string>;
    auto import_wallet(const std::string &view_key_hex,
                       const std::string &spend_key_hex,
                       const std::string &password) -> common::Result<std::string>;
    auto unlock(const std::string &password) -> common::Result<void>;
    void lock();
    auto has_wallet() const -> bool;

    // Status
    auto get_status() const -> WalletStatus;
    auto get_balance() const -> std::pair<uint64_t, uint64_t>; // avail, locked
    auto get_address() const -> std::string;

    // Outputs
    auto get_outputs(bool unspent_only = true) const
        -> std::vector<wallet::OwnedOutput>;

    // Sent transaction tracking (fixes the bug)
    auto get_sent_transactions() const
        -> std::vector<wallet::SentTransaction>;

    auto record_sent_transaction(const wallet::SentTransaction &tx) -> void;

    // Transaction history
    struct TxHistoryEntry
    {
      std::string tx_hash;
      uint32_t block_height = 0;
      uint64_t amount = 0;
      uint64_t fee = 0;
      uint64_t timestamp = 0;
      bool is_incoming = true;
      bool is_deposit = false;
      bool is_fusion = false;
      bool confirmed = false;
      std::string payment_id;
    };

    auto get_history(uint32_t offset = 0, uint32_t limit = 50) const
        -> std::vector<TxHistoryEntry>;

    // Transactions
    auto send_transfer(const TransferRequest &req) -> TransferResult;
    auto send_deposit(uint64_t amount, uint32_t term) -> TransferResult;
    auto send_withdrawal(uint32_t deposit_index) -> TransferResult;
    auto send_fusion() -> TransferResult;

    // Sync
    void start_sync();
    void stop_sync();

    // Export
    auto export_keys() const -> std::string; // JSON with view/spend keys

  private:
    std::string data_dir_;
    std::string daemon_host_;
    uint16_t daemon_port_;
    std::atomic<bool> locked_{true};

    // Wallet state
    wallet::AccountKeys keys_;
    std::vector<wallet::OwnedOutput> outputs_;
    std::vector<wallet::SentTransaction> sent_txs_;
    uint32_t scan_height_ = 0;
    mutable std::mutex state_mutex_;

    // Managers
    std::unique_ptr<StateManager> state_manager_;
    std::unique_ptr<SyncManager> sync_manager_;
    std::unique_ptr<DaemonClient> daemon_;

    // Internal helpers
    auto save_state() -> void;
    auto load_state() -> bool;
    auto build_transfer_tx(const TransferRequest &req)
        -> common::Result<wallet::TxBuildResult>;
  };

} // namespace wallet_rpc