#include "wallet_manager.h"
#include <serialization/kv_binary.h>
#include <serialization/transaction_serialize.h>
#include <serialization/binary_stream.h>
#include <common/hex.h>
#include <crypto/ed25519/key_pair.h>
#include <map>
#include <sstream>

namespace wallet_rpc
{

  WalletManager::WalletManager(const std::string &data_dir,
                               const std::string &daemon_host,
                               uint16_t daemon_port)
      : data_dir_(data_dir), daemon_host_(daemon_host), daemon_port_(daemon_port), state_manager_(std::make_unique<StateManager>(data_dir)), daemon_(std::make_unique<DaemonClient>(daemon_host, daemon_port)) {}

  WalletManager::~WalletManager()
  {
    stop_sync();
    if (!locked_)
      save_state();
  }

  // Wallet lifecycle
  auto WalletManager::create_wallet(const std::string & /*password*/) -> common::Result<std::string>
  {
    if (has_wallet())
      return common::Result<std::string>::err("Wallet already exists");
    auto account = wallet::Account::create();
    keys_ = account.keys();
    locked_ = false;
    save_state();
    sync_manager_ = std::make_unique<SyncManager>(data_dir_, account);
    start_sync();
    return common::Result<std::string>::ok(account.address_string());
  }

  auto WalletManager::import_wallet(const std::string &view_key_hex,
                                    const std::string &spend_key_hex,
                                    const std::string & /*password*/) -> common::Result<std::string>
  {
    if (has_wallet())
      return common::Result<std::string>::err("Wallet already exists");

    auto view_bytes = common::Hex::decode(view_key_hex);
    auto spend_bytes = common::Hex::decode(spend_key_hex);
    if (!view_bytes || view_bytes->size() != 32 || !spend_bytes || spend_bytes->size() != 32)
      return common::Result<std::string>::err("Invalid key format");

    wallet::AccountKeys keys;
    std::copy(view_bytes->begin(), view_bytes->end(), keys.view_secret_key.begin());
    std::copy(spend_bytes->begin(), spend_bytes->end(), keys.spend_secret_key.begin());

    auto spend_kp = crypto::ed25519::KeyPair::public_from_secret(keys.spend_secret_key);
    keys.spend_public_key = spend_kp;
    auto view_kp = crypto::ed25519::KeyPair::public_from_secret(keys.view_secret_key);
    keys.view_public_key = view_kp;

    keys_ = keys;
    locked_ = false;
    save_state();

    auto account = wallet::Account(keys_);
    sync_manager_ = std::make_unique<SyncManager>(data_dir_, account);
    start_sync();
    return common::Result<std::string>::ok(account.address_string());
  }

  auto WalletManager::unlock(const std::string & /*password*/) -> common::Result<void>
  {
    if (!state_manager_->exists())
      return common::Result<void>::err("No wallet found");
    if (!load_state())
      return common::Result<void>::err("Failed to load wallet state");
    locked_ = false;
    auto account = wallet::Account(keys_);
    sync_manager_ = std::make_unique<SyncManager>(data_dir_, account);
    start_sync();
    return common::Result<void>::ok();
  }

  void WalletManager::lock()
  {
    stop_sync();
    save_state();
    keys_ = wallet::AccountKeys{};
    outputs_.clear();
    sent_txs_.clear();
    locked_ = true;
  }

  auto WalletManager::has_wallet() const -> bool
  {
    return state_manager_->exists();
  }

  // Status
  auto WalletManager::get_status() const -> WalletStatus
  {
    WalletStatus status;
    status.locked = locked_;
    if (!locked_)
    {
      std::lock_guard lock(state_mutex_);
      status.block_height = scan_height_;
      uint64_t available = 0, locked_bal = 0;
      for (const auto &out : outputs_)
      {
        if (out.spent)
          continue;
        if (out.is_deposit)
          locked_bal += out.amount;
        else
          available += out.amount;
      }
      status.balance = available + locked_bal;
      status.unlocked_balance = available;
      status.output_count = outputs_.size();
      status.transaction_count = sent_txs_.size();
    }
    return status;
  }

  auto WalletManager::get_balance() const -> std::pair<uint64_t, uint64_t>
  {
    if (locked_)
      return {0, 0};
    uint64_t available = 0, locked_bal = 0;
    for (const auto &out : outputs_)
    {
      if (out.spent)
        continue;
      if (out.is_deposit)
        locked_bal += out.amount;
      else
        available += out.amount;
    }
    return {available, locked_bal};
  }

  auto WalletManager::get_address() const -> std::string
  {
    if (locked_)
      return "";
    return wallet::Account(keys_).address_string();
  }

  // Outputs
  auto WalletManager::get_outputs(bool unspent_only) const -> std::vector<wallet::OwnedOutput>
  {
    std::lock_guard lock(state_mutex_);
    if (!unspent_only)
      return outputs_;
    std::vector<wallet::OwnedOutput> result;
    for (const auto &out : outputs_)
      if (!out.spent)
        result.push_back(out);
    return result;
  }

  // Sent transactions
  auto WalletManager::get_sent_transactions() const -> std::vector<wallet::SentTransaction>
  {
    std::lock_guard lock(state_mutex_);
    return sent_txs_;
  }

  auto WalletManager::record_sent_transaction(const wallet::SentTransaction &tx) -> void
  {
    std::lock_guard lock(state_mutex_);
    for (const auto &existing : sent_txs_)
      if (existing.tx_hash == tx.tx_hash)
        return;
    sent_txs_.push_back(tx);
    for (const auto &ki : tx.spent_key_images)
      for (auto &out : outputs_)
        if (out.key_image == ki)
          out.spent = true;
    save_state();
  }

  // Transaction history
  auto WalletManager::get_history(uint32_t offset, uint32_t limit) const -> std::vector<TxHistoryEntry>
  {
    std::lock_guard lock(state_mutex_);
    std::vector<TxHistoryEntry> result;
    for (size_t i = offset; i < sent_txs_.size() && result.size() < limit; ++i)
    {
      const auto &tx = sent_txs_[i];
      TxHistoryEntry entry;
      entry.tx_hash = common::Hex::encode(std::span<const uint8_t>(tx.tx_hash.data(), tx.tx_hash.size()));
      entry.block_height = tx.block_height;
      entry.amount = tx.amount_sent;
      entry.fee = tx.fee;
      entry.timestamp = tx.timestamp;
      entry.is_incoming = false;
      entry.is_deposit = tx.is_deposit;
      entry.is_fusion = tx.is_fusion;
      entry.confirmed = tx.block_height > 0;
      entry.payment_id = tx.payment_id;
      result.push_back(entry);
    }
    return result;
  }

  // Transactions
  auto WalletManager::send_transfer(const TransferRequest &req) -> TransferResult
  {
    TransferResult result;
    if (locked_)
    {
      result.error = "Wallet is locked";
      return result;
    }

    auto build_result = build_transfer_tx(req);
    if (!build_result)
    {
      result.error = build_result.error();
      return result;
    }

    auto blob = serialization::to_binary(build_result.value().transaction);
    auto blob_hex = common::Hex::encode(blob);
    if (!daemon_->send_transaction(blob_hex))
    {
      result.error = "Failed to submit transaction";
      return result;
    }

    record_sent_transaction(build_result.value().sent_record);
    result.success = true;
    result.tx_hash = common::Hex::encode(std::span<const uint8_t>(build_result.value().tx_hash.data(), build_result.value().tx_hash.size()));
    result.tx_blob_hex = blob_hex;
    result.fee = build_result.value().fee;
    return result;
  }

  auto WalletManager::send_deposit(uint64_t amount, uint32_t term) -> TransferResult
  {
    TransferResult result;
    if (locked_)
    {
      result.error = "Wallet is locked";
      return result;
    }

    wallet::TxBuilder builder{wallet::Account(keys_)};
    auto build_result = builder.build_deposit(amount, term, outputs_);
    if (!build_result)
    {
      result.error = build_result.error();
      return result;
    }

    auto blob = serialization::to_binary(build_result.value().transaction);
    auto blob_hex = common::Hex::encode(blob);
    if (!daemon_->send_transaction(blob_hex))
    {
      result.error = "Failed to submit deposit";
      return result;
    }

    record_sent_transaction(build_result.value().sent_record);
    result.success = true;
    result.tx_hash = common::Hex::encode(std::span<const uint8_t>(build_result.value().tx_hash.data(), build_result.value().tx_hash.size()));
    result.fee = build_result.value().fee;
    return result;
  }

  auto WalletManager::send_withdrawal(uint32_t deposit_index) -> TransferResult
  {
    TransferResult result;
    if (locked_)
    {
      result.error = "Wallet is locked";
      return result;
    }

    std::lock_guard lock(state_mutex_);
    if (deposit_index >= outputs_.size() || !outputs_[deposit_index].is_deposit)
    {
      result.error = "Invalid deposit index";
      return result;
    }

    wallet::TxBuilder builder{wallet::Account(keys_)};
    auto build_result = builder.build_withdrawal(outputs_[deposit_index], keys_.address(), outputs_);
    if (!build_result)
    {
      result.error = build_result.error();
      return result;
    }

    auto blob = serialization::to_binary(build_result.value().transaction);
    auto blob_hex = common::Hex::encode(blob);
    if (!daemon_->send_transaction(blob_hex))
    {
      result.error = "Failed to submit withdrawal";
      return result;
    }

    record_sent_transaction(build_result.value().sent_record);
    result.success = true;
    result.tx_hash = common::Hex::encode(std::span<const uint8_t>(build_result.value().tx_hash.data(), build_result.value().tx_hash.size()));
    result.fee = build_result.value().fee;
    return result;
  }

  auto WalletManager::send_fusion() -> TransferResult
  {
    TransferResult result;
    if (locked_)
    {
      result.error = "Wallet is locked";
      return result;
    }

    std::map<uint64_t, std::vector<wallet::OwnedOutput>> by_amount;
    {
      std::lock_guard lock(state_mutex_);
      for (const auto &out : outputs_)
        if (!out.spent && !out.is_deposit)
          by_amount[out.amount].push_back(out);
    }

    for (auto &[amount, outs] : by_amount)
    {
      if (outs.size() >= 12)
      {
        outs.resize(12);
        wallet::TxBuilder builder{wallet::Account(keys_)};
        auto build_result = builder.build_fusion(outs);
        if (build_result)
        {
          auto blob = serialization::to_binary(build_result.value().transaction);
          auto blob_hex = common::Hex::encode(blob);
          if (daemon_->send_transaction(blob_hex))
          {
            record_sent_transaction(build_result.value().sent_record);
            result.success = true;
            result.tx_hash = common::Hex::encode(std::span<const uint8_t>(build_result.value().tx_hash.data(), build_result.value().tx_hash.size()));
            result.fee = build_result.value().fee;
            return result;
          }
        }
      }
    }
    result.error = "No suitable outputs for fusion (need 12+ of same denomination)";
    return result;
  }

  // Sync
  void WalletManager::start_sync()
  {
    if (!sync_manager_)
      return;
    sync_manager_->start(
        [](const SyncProgress &) {},
        [this](const std::vector<wallet::FoundOutput> &found)
        {
          std::lock_guard lock(state_mutex_);
          for (const auto &fo : found)
          {
            wallet::OwnedOutput owned;
            owned.block_height = fo.block_height;
            owned.amount = fo.amount;
            owned.output_key = fo.output_key;
            owned.key_image = fo.key_image;
            owned.is_deposit = fo.is_deposit;
            owned.term = fo.term;
            outputs_.push_back(owned);
          }
          save_state();
        });
  }

  void WalletManager::stop_sync()
  {
    if (sync_manager_)
      sync_manager_->stop();
  }

  // Export
  auto WalletManager::export_keys() const -> std::string
  {
    if (locked_)
      return "{}";
    std::ostringstream ss;
    ss << "{"
       << "\"view_secret_key\":\"" << common::Hex::encode(std::span<const uint8_t>(keys_.view_secret_key.data(), 32)) << "\","
       << "\"spend_secret_key\":\"" << common::Hex::encode(std::span<const uint8_t>(keys_.spend_secret_key.data(), 32)) << "\","
       << "\"spend_public_key\":\"" << common::Hex::encode(std::span<const uint8_t>(keys_.spend_public_key.data(), 32)) << "\""
       << "}";
    return ss.str();
  }

  // Internal
  void WalletManager::save_state()
  {
    state_manager_->save(keys_, outputs_, sent_txs_, scan_height_);
  }

  auto WalletManager::load_state() -> bool
  {
    return state_manager_->load(keys_, outputs_, sent_txs_, scan_height_);
  }

  auto WalletManager::build_transfer_tx(const TransferRequest &req) -> common::Result<wallet::TxBuildResult>
  {
    wallet::TxBuilder builder{wallet::Account(keys_)};
    if (!req.payment_id.empty())
    {
      auto pid = crypto::Hash::from_hex(req.payment_id);
      if (pid)
        builder.set_payment_id(*pid);
    }
    builder.set_ring_size(req.mixin);
    wallet::TxBuildOutput dest;
    dest.amount = req.amount;
    return builder.build_transfer({dest}, outputs_, {});
  }

} // namespace wallet_rpc