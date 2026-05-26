#include "multi_wallet_manager.h"
#include <fstream>
#include <chrono>

namespace wallet_rpc
{

  MultiWalletManager::MultiWalletManager(const std::string &data_dir,
                                         const std::string &daemon_host,
                                         uint16_t daemon_port)
      : data_dir_(data_dir), daemon_host_(daemon_host), daemon_port_(daemon_port) {}

  MultiWalletManager::~MultiWalletManager()
  {
    if (!active_wallet_id_.empty())
    {
      save_active_wallet();
      active_wallet_->lock();
    }
  }

  // Index management
  auto MultiWalletManager::load_index() -> std::vector<WalletEntry>
  {
    std::string path = data_dir_ + "/wallet_index.json";
    std::ifstream file(path);
    if (!file)
      return {};

    try
    {
      json j = json::parse(file);
      std::vector<WalletEntry> entries;
      for (const auto &entry_json : j)
      {
        WalletEntry entry;
        entry.wallet_id = entry_json.value("wallet_id", "");
        entry.address = entry_json.value("address", "");
        entry.created_at = entry_json.value("created_at", 0ULL);
        entry.last_used = entry_json.value("last_used", 0ULL);
        entries.push_back(entry);
      }
      return entries;
    }
    catch (...)
    {
      return {};
    }
  }

  auto MultiWalletManager::save_index(const std::vector<WalletEntry> &entries) -> void
  {
    std::string path = data_dir_ + "/wallet_index.json";
    std::string tmp = path + ".tmp";

    json j = json::array();
    for (const auto &entry : entries)
    {
      json entry_json;
      entry_json["wallet_id"] = entry.wallet_id;
      entry_json["address"] = entry.address;
      entry_json["created_at"] = entry.created_at;
      entry_json["last_used"] = entry.last_used;
      j.push_back(entry_json);
    }

    {
      std::ofstream file(tmp);
      file << j.dump(2);
    }

    std::rename(tmp.c_str(), path.c_str());
  }

  auto MultiWalletManager::add_to_index(const WalletEntry &entry) -> void
  {
    auto entries = load_index();
    entries.push_back(entry);
    save_index(entries);
  }

  auto MultiWalletManager::remove_from_index(const std::string &wallet_id) -> void
  {
    auto entries = load_index();
    entries.erase(
        std::remove_if(entries.begin(), entries.end(),
                       [&](const WalletEntry &e)
                       { return e.wallet_id == wallet_id; }),
        entries.end());
    save_index(entries);
  }

  auto MultiWalletManager::find_in_index(const std::string &wallet_id)
      -> std::optional<WalletEntry>
  {

    auto entries = load_index();
    for (const auto &entry : entries)
    {
      if (entry.wallet_id == wallet_id)
        return entry;
    }
    return std::nullopt;
  }

  // File paths
  auto MultiWalletManager::state_file_path(const std::string &wallet_id) const
      -> std::string
  {
    return data_dir_ + "/" + wallet_id + ".bin";
  }

  // Wallet switching
  auto MultiWalletManager::switch_to_wallet(
      const std::string &wallet_id,
      std::unique_ptr<WalletManager> wallet) -> void
  {

    if (!active_wallet_id_.empty() && active_wallet_)
    {
      save_active_wallet();
      active_wallet_->lock();
    }

    active_wallet_id_ = wallet_id;
    active_wallet_ = std::move(wallet);
  }

  auto MultiWalletManager::save_active_wallet() -> void
  {
    // Wallet state is saved by WalletManager::lock()
    // This is called before switching wallets
  }

  auto MultiWalletManager::resolve_wallet_id(const std::string &wallet_id)
      -> std::string
  {

    if (!wallet_id.empty())
      return wallet_id;
    if (!active_wallet_id_.empty())
      return active_wallet_id_;
    return "";
  }

  // Wallet lifecycle
  auto MultiWalletManager::create_wallet(const std::string &wallet_id,
                                         const std::string &password) -> json
  {

    std::lock_guard lock(mutex_);

    // Check if wallet ID already exists
    if (find_in_index(wallet_id))
    {
      json resp;
      resp["error"]["code"] = -1;
      resp["error"]["message"] = "Wallet ID already exists: " + wallet_id;
      return resp;
    }

    // Create the wallet using its own data directory
    auto wallet = std::make_unique<WalletManager>(
        state_file_path(wallet_id), daemon_host_, daemon_port_);

    auto result = wallet->create_wallet(password);
    if (!result)
    {
      json resp;
      resp["error"]["code"] = -1;
      resp["error"]["message"] = result.error();
      return resp;
    }

    // Add to index
    uint64_t now = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch())
            .count());

    WalletEntry entry{wallet_id, result.value(), now, now};
    add_to_index(entry);

    // Make this the active wallet
    switch_to_wallet(wallet_id, std::move(wallet));

    json resp;
    resp["wallet_id"] = wallet_id;
    resp["address"] = result.value();
    resp["message"] = "Wallet created successfully";
    return resp;
  }

  auto MultiWalletManager::import_wallet(const std::string &wallet_id,
                                         const std::string &view_key_hex,
                                         const std::string &spend_key_hex,
                                         const std::string &password) -> json
  {

    std::lock_guard lock(mutex_);

    if (find_in_index(wallet_id))
    {
      json resp;
      resp["error"]["code"] = -1;
      resp["error"]["message"] = "Wallet ID already exists: " + wallet_id;
      return resp;
    }

    auto wallet = std::make_unique<WalletManager>(
        state_file_path(wallet_id), daemon_host_, daemon_port_);

    auto result = wallet->import_wallet(view_key_hex, spend_key_hex, password);
    if (!result)
    {
      json resp;
      resp["error"]["code"] = -1;
      resp["error"]["message"] = result.error();
      return resp;
    }

    uint64_t now = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch())
            .count());

    WalletEntry entry{wallet_id, result.value(), now, now};
    add_to_index(entry);

    switch_to_wallet(wallet_id, std::move(wallet));

    json resp;
    resp["wallet_id"] = wallet_id;
    resp["address"] = result.value();
    resp["message"] = "Wallet imported successfully";
    return resp;
  }

  auto MultiWalletManager::load_wallet(const std::string &wallet_id,
                                       const std::string &password) -> json
  {

    std::lock_guard lock(mutex_);

    auto entry = find_in_index(wallet_id);
    if (!entry)
    {
      json resp;
      resp["error"]["code"] = -1;
      resp["error"]["message"] = "Wallet not found: " + wallet_id;
      return resp;
    }

    // Save and unload current wallet
    if (!active_wallet_id_.empty() && active_wallet_)
    {
      save_active_wallet();
      active_wallet_->lock();
      active_wallet_.reset();
      active_wallet_id_.clear();
    }

    auto wallet = std::make_unique<WalletManager>(
        state_file_path(wallet_id), daemon_host_, daemon_port_);

    auto result = wallet->unlock(password);
    if (!result)
    {
      json resp;
      resp["error"]["code"] = -1;
      resp["error"]["message"] = result.error();
      return resp;
    }

    // Update last_used timestamp
    auto entries = load_index();
    for (auto &e : entries)
    {
      if (e.wallet_id == wallet_id)
      {
        e.last_used = static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::seconds>(
                std::chrono::system_clock::now().time_since_epoch())
                .count());
      }
    }
    save_index(entries);

    switch_to_wallet(wallet_id, std::move(wallet));

    auto status = active_wallet_->get_status();

    json resp;
    resp["wallet_id"] = wallet_id;
    resp["address"] = active_wallet_->get_address();
    resp["balance"] = status.balance;
    resp["blockHeight"] = status.block_height;
    resp["message"] = "Wallet loaded successfully";
    return resp;
  }

  auto MultiWalletManager::unload_wallet() -> json
  {
    std::lock_guard lock(mutex_);

    if (active_wallet_id_.empty())
    {
      json resp;
      resp["error"]["code"] = -1;
      resp["error"]["message"] = "No wallet is currently loaded";
      return resp;
    }

    save_active_wallet();
    active_wallet_->lock();
    active_wallet_.reset();

    std::string unloaded = active_wallet_id_;
    active_wallet_id_.clear();

    json resp;
    resp["wallet_id"] = unloaded;
    resp["message"] = "Wallet unloaded";
    return resp;
  }

  auto MultiWalletManager::delete_wallet(const std::string &wallet_id,
                                         const std::string &password) -> json
  {

    std::lock_guard lock(mutex_);

    // Cannot delete the active wallet
    if (wallet_id == active_wallet_id_)
    {
      json resp;
      resp["error"]["code"] = -1;
      resp["error"]["message"] = "Cannot delete the active wallet. Unload it first.";
      return resp;
    }

    auto entry = find_in_index(wallet_id);
    if (!entry)
    {
      json resp;
      resp["error"]["code"] = -1;
      resp["error"]["message"] = "Wallet not found: " + wallet_id;
      return resp;
    }

    // Verify password by trying to unlock the wallet
    auto wallet = std::make_unique<WalletManager>(
        state_file_path(wallet_id), daemon_host_, daemon_port_);

    auto result = wallet->unlock(password);
    if (!result)
    {
      json resp;
      resp["error"]["code"] = -1;
      resp["error"]["message"] = "Invalid password";
      return resp;
    }

    wallet->lock();

    // Delete state file
    std::remove(state_file_path(wallet_id).c_str());

    // Remove from index
    remove_from_index(wallet_id);

    json resp;
    resp["deleted"] = wallet_id;
    resp["message"] = "Wallet deleted permanently";
    return resp;
  }

  auto MultiWalletManager::list_wallets() -> json
  {
    std::lock_guard lock(mutex_);

    auto entries = load_index();

    json arr = json::array();
    for (const auto &entry : entries)
    {
      json wallet_json;
      wallet_json["wallet_id"] = entry.wallet_id;
      wallet_json["address"] = entry.address;
      wallet_json["created_at"] = entry.created_at;
      wallet_json["last_used"] = entry.last_used;
      wallet_json["loaded"] = (entry.wallet_id == active_wallet_id_);

      // Include balance if this is the active wallet
      if (entry.wallet_id == active_wallet_id_ && active_wallet_)
      {
        auto status = active_wallet_->get_status();
        wallet_json["balance"] = status.balance;
      }
      else
      {
        wallet_json["balance"] = 0;
      }

      arr.push_back(wallet_json);
    }

    json resp;
    resp["wallets"] = arr;
    resp["count"] = arr.size();
    return resp;
  }

  // Wallet operations
  auto MultiWalletManager::get_status(const std::string &wallet_id) -> json
  {
    std::lock_guard lock(mutex_);

    auto id = resolve_wallet_id(wallet_id);
    if (id.empty() || id != active_wallet_id_ || !active_wallet_)
    {
      json resp;
      resp["error"]["code"] = -1;
      resp["error"]["message"] = "No wallet loaded. Use loadWallet first.";
      return resp;
    }

    auto status = active_wallet_->get_status();

    json result;
    result["wallet_id"] = active_wallet_id_;
    result["locked"] = status.locked;
    result["blockHeight"] = status.block_height;
    result["balance"] = status.balance;
    result["unlockedBalance"] = status.unlocked_balance;
    result["outputCount"] = status.output_count;
    result["transactionCount"] = status.transaction_count;
    result["address"] = active_wallet_->get_address();
    return result;
  }

  auto MultiWalletManager::get_balance(const std::string &wallet_id) -> json
  {
    std::lock_guard lock(mutex_);

    auto id = resolve_wallet_id(wallet_id);
    if (id.empty() || id != active_wallet_id_ || !active_wallet_)
    {
      json resp;
      resp["error"]["code"] = -1;
      resp["error"]["message"] = "No wallet loaded";
      return resp;
    }

    auto [available, locked] = active_wallet_->get_balance();

    json result;
    result["wallet_id"] = active_wallet_id_;
    result["available"] = available;
    result["locked"] = locked;
    result["total"] = available + locked;
    return result;
  }

  auto MultiWalletManager::get_address(const std::string &wallet_id) -> json
  {
    std::lock_guard lock(mutex_);

    auto id = resolve_wallet_id(wallet_id);
    if (id.empty() || id != active_wallet_id_ || !active_wallet_)
    {
      json resp;
      resp["error"]["code"] = -1;
      resp["error"]["message"] = "No wallet loaded";
      return resp;
    }

    json result;
    result["wallet_id"] = active_wallet_id_;
    result["address"] = active_wallet_->get_address();
    return result;
  }

  auto MultiWalletManager::get_outputs(const json &params) -> json
  {
    std::lock_guard lock(mutex_);

    std::string wallet_id = params.value("wallet_id", "");
    auto id = resolve_wallet_id(wallet_id);
    if (id.empty() || id != active_wallet_id_ || !active_wallet_)
    {
      json resp;
      resp["error"]["code"] = -1;
      resp["error"]["message"] = "No wallet loaded";
      return resp;
    }

    bool unspent_only = params.value("unspent_only", true);
    auto outputs = active_wallet_->get_outputs(unspent_only);

    json arr = json::array();
    for (const auto &out : outputs)
    {
      json entry;
      entry["blockHeight"] = out.block_height;
      entry["amount"] = out.amount;
      entry["outputIndex"] = out.global_index;
      entry["spent"] = out.spent;
      entry["isDeposit"] = out.is_deposit;
      entry["term"] = out.term;
      arr.push_back(entry);
    }

    json result;
    result["wallet_id"] = active_wallet_id_;
    result["outputs"] = arr;
    result["count"] = arr.size();
    return result;
  }

  auto MultiWalletManager::get_transactions(const json &params) -> json
  {
    std::lock_guard lock(mutex_);

    std::string wallet_id = params.value("wallet_id", "");
    auto id = resolve_wallet_id(wallet_id);
    if (id.empty() || id != active_wallet_id_ || !active_wallet_)
    {
      json resp;
      resp["error"]["code"] = -1;
      resp["error"]["message"] = "No wallet loaded";
      return resp;
    }

    uint32_t offset = params.value("offset", 0);
    uint32_t limit = params.value("limit", 50);

    auto txs = active_wallet_->get_history(offset, limit);

    json arr = json::array();
    for (const auto &tx : txs)
    {
      json entry;
      entry["txHash"] = tx.tx_hash;
      entry["blockHeight"] = tx.block_height;
      entry["amount"] = tx.amount;
      entry["fee"] = tx.fee;
      entry["timestamp"] = tx.timestamp;
      entry["isIncoming"] = tx.is_incoming;
      entry["isDeposit"] = tx.is_deposit;
      entry["isFusion"] = tx.is_fusion;
      entry["confirmed"] = tx.confirmed;
      entry["paymentId"] = tx.payment_id;
      arr.push_back(entry);
    }

    json result;
    result["wallet_id"] = active_wallet_id_;
    result["transactions"] = arr;
    result["count"] = arr.size();
    return result;
  }

  auto MultiWalletManager::send_transfer(const json &params) -> json
  {
    std::lock_guard lock(mutex_);

    std::string wallet_id = params.value("wallet_id", "");
    auto id = resolve_wallet_id(wallet_id);
    if (id.empty() || id != active_wallet_id_ || !active_wallet_)
    {
      json resp;
      resp["error"]["code"] = -1;
      resp["error"]["message"] = "No wallet loaded";
      return resp;
    }

    TransferRequest req;
    req.address = params.value("address", "");
    req.amount = params.value("amount", 0ULL);
    req.payment_id = params.value("paymentId", "");
    req.mixin = params.value("mixin", 5ULL);
    req.fee = params.value("fee", 0ULL);

    if (req.address.empty() || req.amount == 0)
    {
      json resp;
      resp["error"]["code"] = -1;
      resp["error"]["message"] = "address and amount are required";
      return resp;
    }

    auto result = active_wallet_->send_transfer(req);

    if (!result.success)
    {
      json resp;
      resp["error"]["code"] = -1;
      resp["error"]["message"] = result.error;
      return resp;
    }

    json resp;
    resp["wallet_id"] = active_wallet_id_;
    resp["txHash"] = result.tx_hash;
    resp["txBlob"] = result.tx_blob_hex;
    resp["fee"] = result.fee;
    return resp;
  }

  auto MultiWalletManager::send_deposit(const json &params) -> json
  {
    std::lock_guard lock(mutex_);

    std::string wallet_id = params.value("wallet_id", "");
    auto id = resolve_wallet_id(wallet_id);
    if (id.empty() || id != active_wallet_id_ || !active_wallet_)
    {
      json resp;
      resp["error"]["code"] = -1;
      resp["error"]["message"] = "No wallet loaded";
      return resp;
    }

    uint64_t amount = params.value("amount", 0ULL);
    uint32_t term = params.value("term", 0U);

    if (amount == 0 || term == 0)
    {
      json resp;
      resp["error"]["code"] = -1;
      resp["error"]["message"] = "amount and term are required";
      return resp;
    }

    auto result = active_wallet_->send_deposit(amount, term);

    if (!result.success)
    {
      json resp;
      resp["error"]["code"] = -1;
      resp["error"]["message"] = result.error;
      return resp;
    }

    json resp;
    resp["wallet_id"] = active_wallet_id_;
    resp["txHash"] = result.tx_hash;
    resp["fee"] = result.fee;
    return resp;
  }

  auto MultiWalletManager::send_withdrawal(const json &params) -> json
  {
    std::lock_guard lock(mutex_);

    std::string wallet_id = params.value("wallet_id", "");
    auto id = resolve_wallet_id(wallet_id);
    if (id.empty() || id != active_wallet_id_ || !active_wallet_)
    {
      json resp;
      resp["error"]["code"] = -1;
      resp["error"]["message"] = "No wallet loaded";
      return resp;
    }

    uint32_t deposit_index = params.value("depositIndex", 0U);

    auto result = active_wallet_->send_withdrawal(deposit_index);

    if (!result.success)
    {
      json resp;
      resp["error"]["code"] = -1;
      resp["error"]["message"] = result.error;
      return resp;
    }

    json resp;
    resp["wallet_id"] = active_wallet_id_;
    resp["txHash"] = result.tx_hash;
    resp["fee"] = result.fee;
    return resp;
  }

  auto MultiWalletManager::send_fusion(const std::string &wallet_id) -> json
  {
    std::lock_guard lock(mutex_);

    auto id = resolve_wallet_id(wallet_id);
    if (id.empty() || id != active_wallet_id_ || !active_wallet_)
    {
      json resp;
      resp["error"]["code"] = -1;
      resp["error"]["message"] = "No wallet loaded";
      return resp;
    }

    auto result = active_wallet_->send_fusion();

    if (!result.success)
    {
      json resp;
      resp["error"]["code"] = -1;
      resp["error"]["message"] = result.error;
      return resp;
    }

    json resp;
    resp["wallet_id"] = active_wallet_id_;
    resp["txHash"] = result.tx_hash;
    resp["fee"] = result.fee;
    return resp;
  }

  auto MultiWalletManager::export_keys(const std::string &wallet_id) -> json
  {
    std::lock_guard lock(mutex_);

    auto id = resolve_wallet_id(wallet_id);
    if (id.empty() || id != active_wallet_id_ || !active_wallet_)
    {
      json resp;
      resp["error"]["code"] = -1;
      resp["error"]["message"] = "No wallet loaded";
      return resp;
    }

    json resp;
    resp["wallet_id"] = active_wallet_id_;
    resp["keys"] = active_wallet_->export_keys();
    resp["warning"] = "Keep these keys secure. Anyone with these keys can access your funds.";
    return resp;
  }

  auto MultiWalletManager::change_password(const std::string &old_password,
                                           const std::string &new_password) -> json
  {
    std::lock_guard lock(mutex_);

    if (active_wallet_id_.empty() || !active_wallet_)
    {
      json resp;
      resp["error"]["code"] = -1;
      resp["error"]["message"] = "No wallet loaded";
      return resp;
    }

    // Verify old password by locking and unlocking
    active_wallet_->lock();
    auto result = active_wallet_->unlock(old_password);
    if (!result)
    {
      json resp;
      resp["error"]["code"] = -1;
      resp["error"]["message"] = "Invalid old password";
      return resp;
    }

    // Re-save state with new password (re-encrypt)
    active_wallet_->lock();
    active_wallet_->unlock(new_password);

    json resp;
    resp["wallet_id"] = active_wallet_id_;
    resp["message"] = "Password changed successfully";
    return resp;
  }

  // State queries
  auto MultiWalletManager::has_active_wallet() const -> bool
  {
    return !active_wallet_id_.empty() && active_wallet_ != nullptr;
  }

  auto MultiWalletManager::active_wallet_id() const -> std::string
  {
    return active_wallet_id_;
  }

} // namespace wallet_rpc