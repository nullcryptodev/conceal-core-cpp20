#pragma once

#include "wallet_manager.h"
#include <string>
#include <vector>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <nlohmann/json.hpp>

namespace wallet_rpc
{

  using json = nlohmann::json;

  // Multi-Wallet Manager
  //
  // Manages multiple independent wallets through a single RPC server.
  // Each wallet has a unique wallet_id and its own state file.
  // Only one wallet's outputs are held in memory at a time to keep
  // memory usage flat regardless of wallet count.
  //
  // Directory structure:
  //   data_dir/
  //   ├── wallet_index.json    # Maps wallet_id → address, created_at, etc.
  //   ├── <wallet_id>.bin      # Wallet state file
  //   └── <wallet_id>.bin      # ...

  struct WalletEntry
  {
    std::string wallet_id;
    std::string address;
    uint64_t created_at = 0;
    uint64_t last_used = 0;
  };

  class MultiWalletManager
  {
  public:
    MultiWalletManager(const std::string &data_dir,
                       const std::string &daemon_host,
                       uint16_t daemon_port);
    ~MultiWalletManager();

    // Wallet lifecycle
    // Create a new wallet with the given ID and password
    auto create_wallet(const std::string &wallet_id,
                       const std::string &password) -> json;

    // Import a wallet from keys
    auto import_wallet(const std::string &wallet_id,
                       const std::string &view_key_hex,
                       const std::string &spend_key_hex,
                       const std::string &password) -> json;

    // Load (decrypt and activate) a wallet
    auto load_wallet(const std::string &wallet_id,
                     const std::string &password) -> json;

    // Unload the active wallet (encrypt and free memory)
    auto unload_wallet() -> json;

    // Delete a wallet permanently (must be unloaded first)
    auto delete_wallet(const std::string &wallet_id,
                       const std::string &password) -> json;

    // List all registered wallets (metadata only, no password needed)
    auto list_wallets() -> json;

    // Wallet operations (on active wallet)
    auto get_status(const std::string &wallet_id = "") -> json;
    auto get_balance(const std::string &wallet_id = "") -> json;
    auto get_address(const std::string &wallet_id = "") -> json;
    auto get_outputs(const json &params) -> json;
    auto get_transactions(const json &params) -> json;

    auto send_transfer(const json &params) -> json;
    auto send_deposit(const json &params) -> json;
    auto send_withdrawal(const json &params) -> json;
    auto send_fusion(const std::string &wallet_id = "") -> json;

    auto export_keys(const std::string &wallet_id = "") -> json;
    auto change_password(const std::string &old_password,
                         const std::string &new_password) -> json;

    // State
    auto has_active_wallet() const -> bool;
    auto active_wallet_id() const -> std::string;

  private:
    std::string data_dir_;
    std::string daemon_host_;
    uint16_t daemon_port_;

    // Active wallet (only one loaded at a time)
    std::string active_wallet_id_;
    std::unique_ptr<WalletManager> active_wallet_;
    mutable std::mutex mutex_;

    // Index management
    auto load_index() -> std::vector<WalletEntry>;
    auto save_index(const std::vector<WalletEntry> &entries) -> void;
    auto add_to_index(const WalletEntry &entry) -> void;
    auto remove_from_index(const std::string &wallet_id) -> void;
    auto find_in_index(const std::string &wallet_id) -> std::optional<WalletEntry>;

    // Internal helpers
    auto state_file_path(const std::string &wallet_id) const -> std::string;
    auto switch_to_wallet(const std::string &wallet_id,
                          std::unique_ptr<WalletManager> wallet) -> void;
    auto save_active_wallet() -> void;

    // Resolve wallet_id: use provided, or active wallet, or error
    auto resolve_wallet_id(const std::string &wallet_id) -> std::string;
  };

} // namespace wallet_rpc