#pragma once

#include <string>
#include <vector>
#include <cstdint>

namespace conceald
{

  struct DaemonConfig
  {
    // Data
    std::string data_dir = "./data";

    // P2P
    std::string p2p_bind_ip = "0.0.0.0";
    uint16_t p2p_bind_port = 15000;
    uint16_t p2p_external_port = 0;
    bool hide_my_port = false;

    // RPC
    std::string rpc_bind_ip = "127.0.0.1";
    uint16_t rpc_bind_port = 16000;
    std::string rpc_cors_domain;

    // Peers
    std::vector<std::string> seed_nodes;
    std::vector<std::string> priority_nodes;
    std::vector<std::string> exclusive_nodes;
    std::vector<std::string> add_peers;

    // Limits
    size_t max_connections = 16;
    size_t min_connections = 8;
    size_t anchor_connections = 2;

    // Network
    bool testnet = false;
    bool allow_local_ip = false;

    // Logging
    std::string log_level = "info";
    std::string log_file;

    // Load from file
    static auto load(const std::string &path) -> DaemonConfig;
    auto save(const std::string &path) const -> bool;
    static auto defaults() -> DaemonConfig;
    static auto default_seed_nodes() -> std::vector<std::string>;
  };

} // namespace conceald