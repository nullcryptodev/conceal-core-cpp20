#pragma once

#include <string>
#include <vector>
#include <cstdint>
#include <functional>

namespace wallet_rpc
{

  // Daemon RPC client
  //
  // Lightweight HTTP client for communicating with the daemon.
  // Handles JSON-RPC 2.0 requests and parses responses.

  using RpcCallback = std::function<std::string(const std::string &method,
                                                const std::string &params_json)>;

  class DaemonClient
  {
  public:
    DaemonClient(const std::string &host, uint16_t port);

    // Set the RPC callback (for wallet → daemon communication)
    void set_callback(RpcCallback callback) { callback_ = std::move(callback); }

    // High-level daemon methods
    // Get current blockchain height
    auto get_height() -> uint32_t;

    // Get block hashes for a range of heights
    auto get_block_hashes(uint32_t start_height, uint32_t count)
        -> std::vector<std::string>;

    // Get raw blocks by height
    auto get_blocks(const std::vector<uint32_t> &heights)
        -> std::vector<std::string>;

    // Get raw transactions by hash
    auto get_transactions(const std::vector<std::string> &tx_hashes)
        -> std::vector<std::string>;

    // Submit a raw transaction
    auto send_transaction(const std::string &tx_blob_hex) -> bool;

    // Get random output indexes for ring signatures
    auto get_random_outputs(const std::vector<uint64_t> &amounts,
                            uint64_t mixin)
        -> std::vector<std::vector<std::pair<uint64_t, std::string>>>;

    // Raw JSON-RPC call
    auto call(const std::string &method, const std::string &params_json)
        -> std::string;

  private:
    std::string host_;
    uint16_t port_;
    RpcCallback callback_;
  };

} // namespace wallet_rpc