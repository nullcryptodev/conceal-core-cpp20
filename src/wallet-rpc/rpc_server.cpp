#include "rpc_server.h"
#include <httplib.h>
#include <thread>
#include <chrono>

namespace wallet_rpc
{

  RpcServer::RpcServer(uint16_t port, WalletManager &wallet, const std::string &bind_address)
      : port_(port), bind_address_(bind_address), mode_(Mode::Single), wallet_(&wallet)
  {
    register_single_methods();
  }

  RpcServer::RpcServer(uint16_t port, MultiWalletManager &multi_wallet, const std::string &bind_address)
      : port_(port), bind_address_(bind_address), mode_(Mode::Multi), multi_wallet_(&multi_wallet)
  {
    register_multi_methods();
  }

  RpcServer::~RpcServer() { stop(); }

  auto RpcServer::start() -> bool
  {
    if (running_.exchange(true))
      return true;

    std::thread([this]()
                {
        httplib::Server server;

        server.Post("/json_rpc", [this](const httplib::Request& req, httplib::Response& res) {
            res.set_header("Content-Type", "application/json");
            res.set_header("Access-Control-Allow-Origin", cors_domain_.empty() ? "*" : cors_domain_);
            res.set_header("Access-Control-Allow-Headers", "Content-Type");
            auto response = handle_request(req.body);
            res.body = response;
        });

        server.Options("/json_rpc", [this](const httplib::Request&, httplib::Response& res) {
            res.set_header("Access-Control-Allow-Origin", cors_domain_.empty() ? "*" : cors_domain_);
            res.set_header("Access-Control-Allow-Headers", "Content-Type");
            res.set_header("Access-Control-Allow-Methods", "POST, OPTIONS");
            res.status = 204;
        });

        server.Get("/health", [](const httplib::Request&, httplib::Response& res) {
            res.set_content(R"({"status":"ok"})", "application/json");
        });

        while (running_) {
            if (!server.listen(bind_address_.c_str(), port_)) {
                std::this_thread::sleep_for(std::chrono::seconds(1));
            }
        } })
        .detach();

    return true;
  }

  void RpcServer::stop() { running_ = false; }

  void RpcServer::register_single_methods()
  {
    methods_["getStatus"] = [this](auto &p)
    { return get_status(p); };
    methods_["getBalance"] = [this](auto &p)
    { return get_balance(p); };
    methods_["getAddress"] = [this](auto &p)
    { return get_address(p); };
    methods_["getOutputs"] = [this](auto &p)
    { return get_outputs(p); };
    methods_["getTransactions"] = [this](auto &p)
    { return get_transactions(p); };
    methods_["createWallet"] = [this](auto &p)
    { return create_wallet(p); };
    methods_["importWallet"] = [this](auto &p)
    { return import_wallet(p); };
    methods_["unlockWallet"] = [this](auto &p)
    { return unlock_wallet(p); };
    methods_["lockWallet"] = [this](auto &p)
    { return lock_wallet(p); };
    methods_["sendTransfer"] = [this](auto &p)
    { return send_transfer(p); };
    methods_["sendDeposit"] = [this](auto &p)
    { return send_deposit(p); };
    methods_["sendWithdrawal"] = [this](auto &p)
    { return send_withdrawal(p); };
    methods_["sendFusion"] = [this](auto &p)
    { return send_fusion(p); };
    methods_["exportKeys"] = [this](auto &p)
    { return export_keys(p); };
  }

  void RpcServer::register_multi_methods()
  {
    methods_["getStatus"] = [this](auto &p)
    { return multi_get_status(p); };
    methods_["getBalance"] = [this](auto &p)
    { return multi_get_balance(p); };
    methods_["getAddress"] = [this](auto &p)
    { return multi_get_address(p); };
    methods_["getOutputs"] = [this](auto &p)
    { return multi_get_outputs(p); };
    methods_["getTransactions"] = [this](auto &p)
    { return multi_get_transactions(p); };
    methods_["createWallet"] = [this](auto &p)
    { return multi_create_wallet(p); };
    methods_["importWallet"] = [this](auto &p)
    { return multi_import_wallet(p); };
    methods_["loadWallet"] = [this](auto &p)
    { return multi_load_wallet(p); };
    methods_["unloadWallet"] = [this](auto &p)
    { return multi_unload_wallet(p); };
    methods_["deleteWallet"] = [this](auto &p)
    { return multi_delete_wallet(p); };
    methods_["listWallets"] = [this](auto &p)
    { return multi_list_wallets(p); };
    methods_["sendTransfer"] = [this](auto &p)
    { return multi_send_transfer(p); };
    methods_["sendDeposit"] = [this](auto &p)
    { return multi_send_deposit(p); };
    methods_["sendWithdrawal"] = [this](auto &p)
    { return multi_send_withdrawal(p); };
    methods_["sendFusion"] = [this](auto &p)
    { return multi_send_fusion(p); };
    methods_["exportKeys"] = [this](auto &p)
    { return multi_export_keys(p); };
    methods_["changePassword"] = [this](auto &p)
    { return multi_change_password(p); };
  }

  auto RpcServer::handle_request(const std::string &body) -> std::string
  {
    json request;
    json response;
    response["jsonrpc"] = "2.0";

    try
    {
      request = json::parse(body);
    }
    catch (...)
    {
      response["error"]["code"] = -32700;
      response["error"]["message"] = "Parse error";
      response["id"] = nullptr;
      return response.dump();
    }

    response["id"] = request.value("id", nullptr);
    std::string method = request.value("method", "");
    json params = request.value("params", json::object());

    auto it = methods_.find(method);
    if (it == methods_.end())
    {
      response["error"]["code"] = -32601;
      response["error"]["message"] = "Method not found: " + method;
      return response.dump();
    }

    try
    {
      response["result"] = it->second(params);
    }
    catch (const std::exception &e)
    {
      response["error"]["code"] = -32603;
      response["error"]["message"] = std::string("Internal error: ") + e.what();
    }

    return response.dump();
  }

  // Single-wallet methods
  auto RpcServer::get_status(const json & /*params*/) -> json
  {
    auto status = wallet_->get_status();
    json result;
    result["locked"] = status.locked;
    result["blockHeight"] = status.block_height;
    result["balance"] = status.balance;
    result["unlockedBalance"] = status.unlocked_balance;
    result["outputCount"] = status.output_count;
    result["transactionCount"] = status.transaction_count;
    result["address"] = status.locked ? json(nullptr) : json(wallet_->get_address());
    return success_response(result);
  }

  auto RpcServer::get_balance(const json & /*params*/) -> json
  {
    auto [available, locked] = wallet_->get_balance();
    json result;
    result["available"] = available;
    result["locked"] = locked;
    result["total"] = available + locked;
    return success_response(result);
  }

  auto RpcServer::get_address(const json & /*params*/) -> json
  {
    if (wallet_->get_status().locked)
      return error_response("Wallet is locked");
    json result;
    result["address"] = wallet_->get_address();
    return success_response(result);
  }

  auto RpcServer::get_outputs(const json &params) -> json
  {
    if (wallet_->get_status().locked)
      return error_response("Wallet is locked");
    bool unspent_only = params.value("unspent_only", true);
    auto outputs = wallet_->get_outputs(unspent_only);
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
    result["outputs"] = arr;
    result["count"] = arr.size();
    return success_response(result);
  }

  auto RpcServer::get_transactions(const json &params) -> json
  {
    if (wallet_->get_status().locked)
      return error_response("Wallet is locked");
    uint32_t offset = params.value("offset", 0);
    uint32_t limit = params.value("limit", 50);
    auto txs = wallet_->get_history(offset, limit);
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
      entry["confirmations"] = tx.confirmed ? wallet_->get_status().block_height - tx.block_height + 1 : 0;
      entry["paymentId"] = tx.payment_id;
      arr.push_back(entry);
    }
    json result;
    result["transactions"] = arr;
    result["count"] = arr.size();
    return success_response(result);
  }

  auto RpcServer::create_wallet(const json &params) -> json
  {
    std::string password = params.value("password", "");
    if (password.size() < 8)
      return error_response("Password must be at least 8 characters");
    auto result = wallet_->create_wallet(password);
    if (!result)
      return error_response(result.error());
    json resp;
    resp["address"] = result.value();
    resp["message"] = "Wallet created successfully";
    return success_response(resp);
  }

  auto RpcServer::import_wallet(const json &params) -> json
  {
    std::string view_key = params.value("viewKey", "");
    std::string spend_key = params.value("spendKey", "");
    std::string password = params.value("password", "");
    if (view_key.empty() || spend_key.empty())
      return error_response("viewKey and spendKey are required");
    auto result = wallet_->import_wallet(view_key, spend_key, password);
    if (!result)
      return error_response(result.error());
    json resp;
    resp["address"] = result.value();
    resp["message"] = "Wallet imported successfully";
    return success_response(resp);
  }

  auto RpcServer::unlock_wallet(const json &params) -> json
  {
    std::string password = params.value("password", "");
    auto result = wallet_->unlock(password);
    if (!result)
      return error_response(result.error());
    json resp;
    resp["address"] = wallet_->get_address();
    resp["message"] = "Wallet unlocked";
    return success_response(resp);
  }

  auto RpcServer::lock_wallet(const json & /*params*/) -> json
  {
    wallet_->lock();
    return success_response({{"message", "Wallet locked"}});
  }

  auto RpcServer::send_transfer(const json &params) -> json
  {
    if (wallet_->get_status().locked)
      return error_response("Wallet is locked");
    TransferRequest req;
    req.address = params.value("address", "");
    req.amount = params.value("amount", 0ULL);
    req.payment_id = params.value("paymentId", "");
    req.mixin = params.value("mixin", 5ULL);
    req.fee = params.value("fee", 0ULL);
    if (req.address.empty() || req.amount == 0)
      return error_response("address and amount are required");
    auto result = wallet_->send_transfer(req);
    if (!result.success)
      return error_response(result.error);
    json resp;
    resp["txHash"] = result.tx_hash;
    resp["txBlob"] = result.tx_blob_hex;
    resp["fee"] = result.fee;
    return success_response(resp);
  }

  auto RpcServer::send_deposit(const json &params) -> json
  {
    if (wallet_->get_status().locked)
      return error_response("Wallet is locked");
    uint64_t amount = params.value("amount", 0ULL);
    uint32_t term = params.value("term", 0U);
    if (amount == 0 || term == 0)
      return error_response("amount and term are required");
    auto result = wallet_->send_deposit(amount, term);
    if (!result.success)
      return error_response(result.error);
    json resp;
    resp["txHash"] = result.tx_hash;
    resp["fee"] = result.fee;
    return success_response(resp);
  }

  auto RpcServer::send_withdrawal(const json &params) -> json
  {
    if (wallet_->get_status().locked)
      return error_response("Wallet is locked");
    uint32_t deposit_index = params.value("depositIndex", 0U);
    auto result = wallet_->send_withdrawal(deposit_index);
    if (!result.success)
      return error_response(result.error);
    json resp;
    resp["txHash"] = result.tx_hash;
    resp["fee"] = result.fee;
    return success_response(resp);
  }

  auto RpcServer::send_fusion(const json & /*params*/) -> json
  {
    if (wallet_->get_status().locked)
      return error_response("Wallet is locked");
    auto result = wallet_->send_fusion();
    if (!result.success)
      return error_response(result.error);
    json resp;
    resp["txHash"] = result.tx_hash;
    resp["fee"] = result.fee;
    return success_response(resp);
  }

  auto RpcServer::export_keys(const json & /*params*/) -> json
  {
    if (wallet_->get_status().locked)
      return error_response("Wallet is locked");
    json resp;
    resp["keys"] = wallet_->export_keys();
    resp["warning"] = "Keep these keys secure. Anyone with these keys can access your funds.";
    return success_response(resp);
  }

  // Multi-wallet methods
  auto RpcServer::multi_get_status(const json &params) -> json { return multi_wallet_->get_status(params.value("wallet_id", "")); }
  auto RpcServer::multi_get_balance(const json &params) -> json { return multi_wallet_->get_balance(params.value("wallet_id", "")); }
  auto RpcServer::multi_get_address(const json &params) -> json { return multi_wallet_->get_address(params.value("wallet_id", "")); }
  auto RpcServer::multi_get_outputs(const json &params) -> json { return multi_wallet_->get_outputs(params); }
  auto RpcServer::multi_get_transactions(const json &params) -> json { return multi_wallet_->get_transactions(params); }
  auto RpcServer::multi_create_wallet(const json &params) -> json { return multi_wallet_->create_wallet(params.value("wallet_id", ""), params.value("password", "")); }
  auto RpcServer::multi_import_wallet(const json &params) -> json { return multi_wallet_->import_wallet(params.value("wallet_id", ""), params.value("viewKey", ""), params.value("spendKey", ""), params.value("password", "")); }
  auto RpcServer::multi_load_wallet(const json &params) -> json { return multi_wallet_->load_wallet(params.value("wallet_id", ""), params.value("password", "")); }
  auto RpcServer::multi_unload_wallet(const json & /*params*/) -> json { return multi_wallet_->unload_wallet(); }
  auto RpcServer::multi_delete_wallet(const json &params) -> json { return multi_wallet_->delete_wallet(params.value("wallet_id", ""), params.value("password", "")); }
  auto RpcServer::multi_list_wallets(const json & /*params*/) -> json { return multi_wallet_->list_wallets(); }
  auto RpcServer::multi_send_transfer(const json &params) -> json { return multi_wallet_->send_transfer(params); }
  auto RpcServer::multi_send_deposit(const json &params) -> json { return multi_wallet_->send_deposit(params); }
  auto RpcServer::multi_send_withdrawal(const json &params) -> json { return multi_wallet_->send_withdrawal(params); }
  auto RpcServer::multi_send_fusion(const json &params) -> json { return multi_wallet_->send_fusion(params.value("wallet_id", "")); }
  auto RpcServer::multi_export_keys(const json &params) -> json { return multi_wallet_->export_keys(params.value("wallet_id", "")); }
  auto RpcServer::multi_change_password(const json &params) -> json { return multi_wallet_->change_password(params.value("old_password", ""), params.value("new_password", "")); }

  // Helpers
  auto RpcServer::error_response(const std::string &msg, int code) -> json
  {
    json response;
    response["error"]["code"] = code;
    response["error"]["message"] = msg;
    return response;
  }

  auto RpcServer::success_response(const json &result) -> json
  {
    json response;
    response["result"] = result;
    return response;
  }

} // namespace wallet_rpc