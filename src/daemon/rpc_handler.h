#pragma once

#include "daemon.h"
#include <string>
#include <functional>
#include <map>
#include <nlohmann/json.hpp>

namespace conceald
{

  using json = nlohmann::json;

  // Daemon JSON-RPC Handler
  //
  // Handles all daemon RPC methods. Designed to be used with
  // cpp-httplib or any HTTP server.

  class RpcHandler
  {
  public:
    explicit RpcHandler(Daemon &daemon);

    // Process a JSON-RPC request, return the response
    auto handle(const std::string &request_body) -> std::string;

    // Get the method map for external HTTP server integration
    auto methods() const -> const std::map<std::string, std::function<json(const json &)>> &
    {
      return methods_;
    }

  private:
    Daemon &daemon_;
    std::map<std::string, std::function<json(const json &)>> methods_;

    void register_methods();

    // RPC methods
    // Node status
    auto get_status(const json &params) -> json;
    auto get_info(const json &params) -> json;
    auto get_height(const json &params) -> json;

    // Blocks
    auto get_block_count(const json &params) -> json;
    auto get_block_hash(const json &params) -> json;
    auto get_block_header_by_hash(const json &params) -> json;
    auto get_block_header_by_height(const json &params) -> json;
    auto get_block(const json &params) -> json;
    auto get_blocks(const json &params) -> json;

    // Transactions
    auto get_transaction(const json &params) -> json;
    auto get_transactions(const json &params) -> json;
    auto send_transaction(const json &params) -> json;

    // Mempool
    auto get_mempool(const json &params) -> json;
    auto get_mempool_info(const json &params) -> json;

    // Peers
    auto get_peer_list(const json &params) -> json;
    auto get_peer_count(const json &params) -> json;

    // Checkpoints
    auto get_checkpoints(const json &params) -> json;

    // Helpers
    static auto error_response(const std::string &msg, int code = -1) -> json;
    static auto success_response(const json &result) -> json;
    static auto validate_params(const json &params,
                                const std::vector<std::string> &required) -> std::string;
  };

} // namespace conceald