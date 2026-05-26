#include "daemon_config.h"
#include <fstream>
#include <nlohmann/json.hpp>

namespace conceald
{

  using json = nlohmann::json;

  auto DaemonConfig::load(const std::string &path) -> DaemonConfig
  {
    DaemonConfig config;

    std::ifstream file(path);
    if (!file)
      return config;

    try
    {
      json j = json::parse(file);

      if (j.contains("data_dir"))
        config.data_dir = j["data_dir"];
      if (j.contains("p2p_bind_ip"))
        config.p2p_bind_ip = j["p2p_bind_ip"];
      if (j.contains("p2p_bind_port"))
        config.p2p_bind_port = j["p2p_bind_port"];
      if (j.contains("p2p_external_port"))
        config.p2p_external_port = j["p2p_external_port"];
      if (j.contains("hide_my_port"))
        config.hide_my_port = j["hide_my_port"];
      if (j.contains("rpc_bind_ip"))
        config.rpc_bind_ip = j["rpc_bind_ip"];
      if (j.contains("rpc_bind_port"))
        config.rpc_bind_port = j["rpc_bind_port"];
      if (j.contains("rpc_cors_domain"))
        config.rpc_cors_domain = j["rpc_cors_domain"];
      if (j.contains("seed_nodes") && j["seed_nodes"].is_array())
      {
        for (const auto &n : j["seed_nodes"])
          config.seed_nodes.push_back(n);
      }
      if (j.contains("priority_nodes") && j["priority_nodes"].is_array())
      {
        for (const auto &n : j["priority_nodes"])
          config.priority_nodes.push_back(n);
      }
      if (j.contains("max_connections"))
        config.max_connections = j["max_connections"];
      if (j.contains("min_connections"))
        config.min_connections = j["min_connections"];
      if (j.contains("testnet"))
        config.testnet = j["testnet"];
      if (j.contains("log_level"))
        config.log_level = j["log_level"];
      if (j.contains("log_file"))
        config.log_file = j["log_file"];

      if (config.seed_nodes.empty())
      {
        config.seed_nodes = default_seed_nodes();
      }
    }
    catch (...)
    {
    }

    return config;
  }

  auto DaemonConfig::save(const std::string &path) const -> bool
  {
    json j;
    j["data_dir"] = data_dir;
    j["p2p_bind_ip"] = p2p_bind_ip;
    j["p2p_bind_port"] = p2p_bind_port;
    j["p2p_external_port"] = p2p_external_port;
    j["rpc_bind_ip"] = rpc_bind_ip;
    j["rpc_bind_port"] = rpc_bind_port;
    j["max_connections"] = max_connections;
    j["min_connections"] = min_connections;
    j["testnet"] = testnet;
    j["log_level"] = log_level;

    std::ofstream file(path);
    if (!file)
      return false;
    file << j.dump(4);
    return true;
  }

  auto DaemonConfig::default_seed_nodes() -> std::vector<std::string>
  {
    return {
        "seed1.conceal.network:15000",
        "seed2.conceal.network:15000",
        "seed3.conceal.network:15000",
        "seed4.conceal.network:15000",
        "seed5.conceal.network:15000",
        "seed6.conceal.network:15000",
    };
  }

  auto DaemonConfig::defaults() -> DaemonConfig
  {
    DaemonConfig config;
    config.seed_nodes = default_seed_nodes();
    return config;
  }
} // namespace conceald