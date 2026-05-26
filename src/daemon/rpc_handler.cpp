#include "rpc_handler.h"
#include <storage/block_store.h>
#include <serialization/kv_binary.h>
#include <serialization/transaction_serialize.h>
#include <common/hex.h>

namespace conceald
{

  RpcHandler::RpcHandler(Daemon &daemon) : daemon_(daemon)
  {
    register_methods();
  }

  void RpcHandler::register_methods()
  {
    methods_["get_status"] = [this](auto &p)
    { return get_status(p); };
    methods_["get_info"] = [this](auto &p)
    { return get_info(p); };
    methods_["get_height"] = [this](auto &p)
    { return get_height(p); };
    methods_["get_block_count"] = [this](auto &p)
    { return get_block_count(p); };
    methods_["get_block_hash"] = [this](auto &p)
    { return get_block_hash(p); };
    methods_["get_block_header_by_hash"] = [this](auto &p)
    { return get_block_header_by_hash(p); };
    methods_["get_block_header_by_height"] = [this](auto &p)
    { return get_block_header_by_height(p); };
    methods_["get_block"] = [this](auto &p)
    { return get_block(p); };
    methods_["get_blocks"] = [this](auto &p)
    { return get_blocks(p); };
    methods_["get_transaction"] = [this](auto &p)
    { return get_transaction(p); };
    methods_["get_transactions"] = [this](auto &p)
    { return get_transactions(p); };
    methods_["send_transaction"] = [this](auto &p)
    { return send_transaction(p); };
    methods_["get_mempool"] = [this](auto &p)
    { return get_mempool(p); };
    methods_["get_mempool_info"] = [this](auto &p)
    { return get_mempool_info(p); };
    methods_["get_peer_list"] = [this](auto &p)
    { return get_peer_list(p); };
    methods_["get_peer_count"] = [this](auto &p)
    { return get_peer_count(p); };
    methods_["get_checkpoints"] = [this](auto &p)
    { return get_checkpoints(p); };
  }

  auto RpcHandler::handle(const std::string &request_body) -> std::string
  {
    json request;
    json response;
    response["jsonrpc"] = "2.0";

    try
    {
      request = json::parse(request_body);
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
      auto result = it->second(params);
      if (result.contains("error"))
      {
        response["error"] = result["error"];
      }
      else
      {
        response["result"] = result;
      }
    }
    catch (const std::exception &e)
    {
      response["error"]["code"] = -32603;
      response["error"]["message"] = std::string("Internal error: ") + e.what();
    }

    return response.dump();
  }

  // Status
  auto RpcHandler::get_status(const json & /*params*/) -> json
  {
    json result;
    result["height"] = daemon_.get_height();
    result["top_block_hash"] = daemon_.get_top_block_hash();
    result["connections"] = daemon_.get_connection_count();
    result["difficulty"] = daemon_.get_difficulty();
    result["synced"] = daemon_.p2p_node().connection_count() > 0;
    return success_response(result);
  }

  auto RpcHandler::get_info(const json & /*params*/) -> json
  {
    return get_status({});
  }

  auto RpcHandler::get_height(const json & /*params*/) -> json
  {
    json result;
    result["height"] = daemon_.get_height();
    return success_response(result);
  }

  // Blocks
  auto RpcHandler::get_block_count(const json & /*params*/) -> json
  {
    json result;
    result["count"] = daemon_.get_height() + 1;
    return success_response(result);
  }

  auto RpcHandler::get_block_hash(const json &params) -> json
  {
    if (!params.contains("height"))
      return error_response("height parameter is required");
    uint32_t height = params["height"];
    auto txn = daemon_.database().begin_read_txn();
    storage::BlockStore store(daemon_.database());
    auto hash = store.get_hash_at_height(txn, height);
    if (!hash)
      return error_response("Block not found at height " + std::to_string(height));
    json result;
    result["hash"] = hash.value().to_hex();
    return success_response(result);
  }

  auto RpcHandler::get_block_header_by_hash(const json & /*params*/) -> json
  {
    return error_response("Not yet implemented");
  }

  auto RpcHandler::get_block_header_by_height(const json & /*params*/) -> json
  {
    return error_response("Not yet implemented");
  }

  auto RpcHandler::get_block(const json &params) -> json
  {
    if (!params.contains("hash") && !params.contains("height"))
      return error_response("hash or height parameter is required");

    uint32_t height = 0;
    if (params.contains("height"))
    {
      height = params["height"];
    }
    else
    {
      return error_response("Lookup by hash not yet implemented");
    }

    auto txn = daemon_.database().begin_read_txn();
    storage::BlockStore store(daemon_.database());
    auto block_result = store.get_block(txn, height);
    if (!block_result.is_ok())
      return error_response("Block not found");

    json result;
    result["block"] = common::Hex::encode(block_result.value());
    result["height"] = height;
    return success_response(result);
  }

  auto RpcHandler::get_blocks(const json &params) -> json
  {
    if (!params.contains("heights") || !params["heights"].is_array())
      return error_response("heights array is required");

    json result;
    result["blocks"] = json::array();
    auto txn = daemon_.database().begin_read_txn();
    storage::BlockStore store(daemon_.database());

    for (const auto &h : params["heights"])
    {
      uint32_t height = h;
      auto block_result = store.get_block(txn, height);
      if (block_result.is_ok())
      {
        json entry;
        entry["height"] = height;
        entry["block"] = common::Hex::encode(block_result.value());
        result["blocks"].push_back(entry);
      }
    }

    result["status"] = "OK";
    return success_response(result);
  }

  // Transactions
  auto RpcHandler::get_transaction(const json &params) -> json
  {
    if (!params.contains("hash"))
      return error_response("hash parameter is required");
    std::string hash_hex = params["hash"];
    auto hash = crypto::Hash::from_hex(hash_hex);
    if (!hash)
      return error_response("Invalid hash");

    auto *pool_entry = daemon_.mempool().get_tx(*hash);
    if (pool_entry)
    {
      json result;
      result["tx_hash"] = hash_hex;
      result["tx"] = common::Hex::encode(pool_entry->serialized_tx);
      result["in_mempool"] = true;
      result["fee"] = pool_entry->fee;
      result["size"] = pool_entry->size;
      return success_response(result);
    }

    return error_response("Transaction not found");
  }

  auto RpcHandler::get_transactions(const json &params) -> json
  {
    if (!params.contains("hashes") || !params["hashes"].is_array())
      return error_response("hashes array is required");

    json result;
    result["transactions"] = json::array();
    for (const auto &hash_hex : params["hashes"])
    {
      auto hash = crypto::Hash::from_hex(hash_hex.get<std::string>());
      if (!hash)
        continue;
      auto *pool_entry = daemon_.mempool().get_tx(*hash);
      if (pool_entry)
      {
        json entry;
        entry["tx_hash"] = hash_hex;
        entry["tx"] = common::Hex::encode(pool_entry->serialized_tx);
        entry["in_mempool"] = true;
        entry["fee"] = pool_entry->fee;
        result["transactions"].push_back(entry);
      }
    }

    return success_response(result);
  }

  auto RpcHandler::send_transaction(const json &params) -> json
  {
    if (!params.contains("tx_blob"))
      return error_response("tx_blob parameter is required");
    std::string tx_blob_hex = params["tx_blob"];
    auto tx_bytes = common::Hex::decode(tx_blob_hex);
    if (!tx_bytes)
      return error_response("Invalid hex encoding");

    uint64_t now = static_cast<uint64_t>(time(nullptr));
    auto result = daemon_.mempool().add_tx(*tx_bytes, now);
    if (!result)
      return error_response(result.error());

    p2p::NewTransactionRequest relay;
    relay.transactions.push_back(tx_blob_hex);
    daemon_.p2p_node().broadcast(p2p::Message{p2p::MessageType::NewTransaction, relay});

    json resp;
    resp["status"] = "OK";
    resp["message"] = "Transaction submitted to mempool";
    return success_response(resp);
  }

  // Mempool
  auto RpcHandler::get_mempool(const json & /*params*/) -> json
  {
    auto txs = daemon_.mempool().get_txs_by_fee();
    json result;
    result["transactions"] = json::array();
    for (const auto *tx : txs)
    {
      json entry;
      entry["tx_hash"] = common::Hex::encode(tx->serialized_tx);
      entry["fee"] = tx->fee;
      entry["size"] = tx->size;
      entry["received"] = tx->receive_time;
      result["transactions"].push_back(entry);
    }
    result["count"] = txs.size();
    return success_response(result);
  }

  auto RpcHandler::get_mempool_info(const json & /*params*/) -> json
  {
    json result;
    result["size"] = daemon_.mempool().size();
    result["bytes"] = daemon_.mempool().total_bytes();
    result["key_images"] = daemon_.mempool().get_all_key_images().size();
    return success_response(result);
  }

  // Peers
  auto RpcHandler::get_peer_list(const json & /*params*/) -> json
  {
    auto peers = daemon_.p2p_node().get_peer_list();
    json result;
    result["peers"] = json::array();
    for (const auto &peer : peers)
    {
      json entry;
      entry["address"] = peer.address.to_string();
      entry["peer_id"] = peer.peer_id;
      entry["last_seen"] = peer.last_seen;
      result["peers"].push_back(entry);
    }
    result["count"] = peers.size();
    return success_response(result);
  }

  auto RpcHandler::get_peer_count(const json & /*params*/) -> json
  {
    json result;
    result["connected"] = daemon_.get_connection_count();
    return success_response(result);
  }

  // Checkpoints
  auto RpcHandler::get_checkpoints(const json &params) -> json
  {
    uint32_t start = params.value("start_height", 0);
    uint32_t end = params.value("end_height", 0);

    auto heights = daemon_.checkpoint_manager().get_heights();
    auto &checkpoints = daemon_.checkpoint_manager().get_checkpoints();

    json result;
    result["checkpoints"] = json::array();
    for (auto height : heights)
    {
      if (height >= start && (end == 0 || height <= end))
      {
        auto it = checkpoints.find(height);
        if (it != checkpoints.end())
        {
          json entry;
          entry["height"] = height;
          entry["hash"] = it->second.to_hex();
          result["checkpoints"].push_back(entry);
        }
      }
    }

    return success_response(result);
  }

  // Helpers
  auto RpcHandler::error_response(const std::string &msg, int code) -> json
  {
    json response;
    response["error"]["code"] = code;
    response["error"]["message"] = msg;
    return response;
  }

  auto RpcHandler::success_response(const json &result) -> json
  {
    json response;
    response["result"] = result;
    return response;
  }

  auto RpcHandler::validate_params(const json &params, const std::vector<std::string> &required) -> std::string
  {
    for (const auto &key : required)
    {
      if (!params.contains(key))
        return "Missing required parameter: " + key;
    }
    return "";
  }

} // namespace conceald