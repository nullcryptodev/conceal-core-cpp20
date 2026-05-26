#include "config.h"
#include <fstream>
#include <nlohmann/json.hpp>

namespace common
{

  auto DaemonConfig::load_from_file(const std::string &path) -> Result<DaemonConfig>
  {
    std::ifstream file(path);
    if (!file.is_open())
    {
      return Result<DaemonConfig>::err("Failed to open config file: " + path);
    }

    try
    {
      nlohmann::json j;
      file >> j;

      DaemonConfig config;

      if (j.contains("data_dir"))
      {
        config.data_dir = j["data_dir"].get<std::string>();
      }
      if (j.contains("log_level"))
      {
        config.log_level = j["log_level"].get<std::string>();
      }
      if (j.contains("checkpoints_enabled"))
      {
        config.checkpoints_enabled = j["checkpoints_enabled"].get<bool>();
      }
      if (j.contains("p2p"))
      {
        auto &p2p = j["p2p"];
        if (p2p.contains("port"))
        {
          config.p2p.port = p2p["port"].get<uint16_t>();
        }
        if (p2p.contains("seed_nodes"))
        {
          config.p2p.seed_nodes = p2p["seed_nodes"].get<std::vector<std::string>>();
        }
        if (p2p.contains("max_connections"))
        {
          config.p2p.max_connections = p2p["max_connections"].get<uint32_t>();
        }
        if (p2p.contains("outbound_connections"))
        {
          config.p2p.outbound_connections = p2p["outbound_connections"].get<uint32_t>();
        }
      }
      if (j.contains("rpc"))
      {
        auto &rpc = j["rpc"];
        if (rpc.contains("port"))
        {
          config.rpc.port = rpc["port"].get<uint16_t>();
        }
        if (rpc.contains("bind_address"))
        {
          config.rpc.bind_address = rpc["bind_address"].get<std::string>();
        }
        if (rpc.contains("enable_cors"))
        {
          config.rpc.enable_cors = rpc["enable_cors"].get<bool>();
        }
        if (rpc.contains("auth_token"))
        {
          config.rpc.auth_token = rpc["auth_token"].get<std::string>();
        }
      }

      return Result<DaemonConfig>::ok(config);
    }
    catch (const std::exception &e)
    {
      return Result<DaemonConfig>::err("Failed to parse config: " + std::string(e.what()));
    }
  }

  auto DaemonConfig::load_from_args(int argc, char *argv[]) -> Result<DaemonConfig>
  {
    DaemonConfig config;

    for (int i = 1; i < argc; ++i)
    {
      std::string_view arg = argv[i];

      if (arg == "--data-dir" && i + 1 < argc)
      {
        config.data_dir = argv[++i];
      }
      else if (arg == "--p2p-port" && i + 1 < argc)
      {
        config.p2p.port = static_cast<uint16_t>(std::stoi(argv[++i]));
      }
      else if (arg == "--rpc-port" && i + 1 < argc)
      {
        config.rpc.port = static_cast<uint16_t>(std::stoi(argv[++i]));
      }
      else if (arg == "--log-level" && i + 1 < argc)
      {
        config.log_level = argv[++i];
      }
      else if (arg == "--no-checkpoints")
      {
        config.checkpoints_enabled = false;
      }
    }

    return Result<DaemonConfig>::ok(config);
  }

  auto DaemonConfig::save_to_file(const std::string &path) const -> bool
  {
    nlohmann::json j;
    j["data_dir"] = data_dir;
    j["log_level"] = log_level;
    j["checkpoints_enabled"] = checkpoints_enabled;
    j["p2p"]["port"] = p2p.port;
    j["p2p"]["max_connections"] = p2p.max_connections;
    j["p2p"]["outbound_connections"] = p2p.outbound_connections;
    j["p2p"]["seed_nodes"] = p2p.seed_nodes;
    j["rpc"]["port"] = rpc.port;
    j["rpc"]["bind_address"] = rpc.bind_address;
    j["rpc"]["enable_cors"] = rpc.enable_cors;
    j["rpc"]["auth_token"] = rpc.auth_token;

    std::ofstream file(path);
    if (!file.is_open())
      return false;

    file << j.dump(4);
    return true;
  }

} // namespace common