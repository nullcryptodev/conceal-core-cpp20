#pragma once

#include <string>
#include <vector>
#include <cstdint>
#include "result.h"

namespace common
{

  struct P2pConfig
  {
    uint16_t port = 17767;
    std::vector<std::string> seed_nodes;
    uint32_t max_connections = 64;
    uint32_t outbound_connections = 8;
  };

  struct RpcConfig
  {
    uint16_t port = 17768;
    std::string bind_address = "127.0.0.1";
    bool enable_cors = false;
    std::string auth_token;
  };

  struct DaemonConfig
  {
    std::string data_dir = "./data";
    P2pConfig p2p;
    RpcConfig rpc;
    std::string log_level = "info";
    bool checkpoints_enabled = true;

    [[nodiscard]] static auto load_from_file(const std::string &path) -> Result<DaemonConfig>;
    [[nodiscard]] static auto load_from_args(int argc, char *argv[]) -> Result<DaemonConfig>;
    [[nodiscard]] auto save_to_file(const std::string &path) const -> bool;
  };

} // namespace common