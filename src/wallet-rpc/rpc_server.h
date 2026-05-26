#pragma once

#include "multi_wallet_manager.h"
#include <string>
#include <functional>
#include <map>
#include <atomic>
#include <nlohmann/json.hpp>

namespace wallet_rpc
{

  using json = nlohmann::json;

  // JSON-RPC 2.0 Server
  //
  // Supports both single-wallet and multi-wallet modes.
  // In single-wallet mode, wallet_id parameters are ignored.
  // In multi-wallet mode, wallet_id identifies which wallet to operate on.

  class RpcServer
  {
  public:
    // Single-wallet constructor
    RpcServer(uint16_t port, WalletManager &wallet,
              const std::string &bind_address = "127.0.0.1");

    // Multi-wallet constructor
    RpcServer(uint16_t port, MultiWalletManager &multi_wallet,
              const std::string &bind_address = "127.0.0.1");

    ~RpcServer();

    auto start() -> bool;
    void stop();

    // Set CORS domain for browser-based wallets
    void set_cors(const std::string &domain) { cors_domain_ = domain; }

  private:
    uint16_t port_;
    std::string bind_address_;
    std::string cors_domain_;

    // Mode
    enum class Mode
    {
      Single,
      Multi
    };
    Mode mode_ = Mode::Single;

    // Single-wallet (owning)
    WalletManager *wallet_ = nullptr;

    // Multi-wallet (non-owning — owned by main)
    MultiWalletManager *multi_wallet_ = nullptr;

    std::atomic<bool> running_{false};

    using Handler = std::function<json(const json &)>;
    std::map<std::string, Handler> methods_;

    void register_methods();
    void register_single_methods();
    void register_multi_methods();
    auto handle_request(const std::string &body) -> std::string;

    // Single-wallet RPC methods
    auto get_status(const json &params) -> json;
    auto get_balance(const json &params) -> json;
    auto get_address(const json &params) -> json;
    auto get_outputs(const json &params) -> json;
    auto get_transactions(const json &params) -> json;
    auto create_wallet(const json &params) -> json;
    auto import_wallet(const json &params) -> json;
    auto unlock_wallet(const json &params) -> json;
    auto lock_wallet(const json &params) -> json;
    auto send_transfer(const json &params) -> json;
    auto send_deposit(const json &params) -> json;
    auto send_withdrawal(const json &params) -> json;
    auto send_fusion(const json &params) -> json;
    auto export_keys(const json &params) -> json;

    // Multi-wallet RPC methods
    auto multi_get_status(const json &params) -> json;
    auto multi_get_balance(const json &params) -> json;
    auto multi_get_address(const json &params) -> json;
    auto multi_get_outputs(const json &params) -> json;
    auto multi_get_transactions(const json &params) -> json;
    auto multi_create_wallet(const json &params) -> json;
    auto multi_import_wallet(const json &params) -> json;
    auto multi_load_wallet(const json &params) -> json;
    auto multi_unload_wallet(const json &params) -> json;
    auto multi_delete_wallet(const json &params) -> json;
    auto multi_list_wallets(const json &params) -> json;
    auto multi_send_transfer(const json &params) -> json;
    auto multi_send_deposit(const json &params) -> json;
    auto multi_send_withdrawal(const json &params) -> json;
    auto multi_send_fusion(const json &params) -> json;
    auto multi_export_keys(const json &params) -> json;
    auto multi_change_password(const json &params) -> json;

    static auto error_response(const std::string &msg, int code = -1) -> json;
    static auto success_response(const json &result) -> json;
  };

} // namespace wallet_rpc