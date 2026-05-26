#include "daemon_client.h"
#include <nlohmann/json.hpp>
#include <sstream>
#include <stdexcept>

namespace wallet_rpc
{

  using json = nlohmann::json;

  DaemonClient::DaemonClient(const std::string &host, uint16_t port)
      : host_(host), port_(port) {}

  auto DaemonClient::call(const std::string &method, const std::string &params_json)
      -> std::string
  {

    if (callback_)
    {
      return callback_(method, params_json);
    }

    // Fallback direct HTTP call using cpp-httplib
    // This would use httplib::Client in production
    return "{}";
  }

  auto DaemonClient::get_height() -> uint32_t
  {
    auto resp = call("get_status", "{}");
    try
    {
      auto j = json::parse(resp);
      return j.value("result", json::object()).value("block_count", 0);
    }
    catch (...)
    {
      return 0;
    }
  }

  auto DaemonClient::get_block_hashes(uint32_t start_height, uint32_t count)
      -> std::vector<std::string>
  {

    json params;
    params["start_height"] = start_height;
    params["count"] = count;

    auto resp = call("get_block_hashes", params.dump());
    std::vector<std::string> result;

    try
    {
      auto j = json::parse(resp);
      for (const auto &h : j["result"]["hashes"])
      {
        result.push_back(h.get<std::string>());
      }
    }
    catch (...)
    {
    }

    return result;
  }

  auto DaemonClient::get_blocks(const std::vector<uint32_t> &heights)
      -> std::vector<std::string>
  {

    json params;
    params["heights"] = heights;

    auto resp = call("get_blocks", params.dump());
    std::vector<std::string> result;

    try
    {
      auto j = json::parse(resp);
      for (const auto &b : j["result"]["blocks"])
      {
        result.push_back(b.get<std::string>());
      }
    }
    catch (...)
    {
    }

    return result;
  }

  auto DaemonClient::get_transactions(const std::vector<std::string> &tx_hashes)
      -> std::vector<std::string>
  {

    json params;
    params["tx_hashes"] = tx_hashes;

    auto resp = call("get_transactions", params.dump());
    std::vector<std::string> result;

    try
    {
      auto j = json::parse(resp);
      for (const auto &tx : j["result"]["transactions"])
      {
        result.push_back(tx.get<std::string>());
      }
    }
    catch (...)
    {
    }

    return result;
  }

  auto DaemonClient::send_transaction(const std::string &tx_blob_hex) -> bool
  {
    json params;
    params["tx_blob"] = tx_blob_hex;

    auto resp = call("send_transaction", params.dump());

    try
    {
      auto j = json::parse(resp);
      return j["result"]["status"] == "OK";
    }
    catch (...)
    {
      return false;
    }
  }

  auto DaemonClient::get_random_outputs(
      const std::vector<uint64_t> &amounts,
      uint64_t mixin)
      -> std::vector<std::vector<std::pair<uint64_t, std::string>>>
  {

    json params;
    params["amounts"] = amounts;
    params["mixin"] = mixin;

    auto resp = call("get_random_outputs", params.dump());
    std::vector<std::vector<std::pair<uint64_t, std::string>>> result;

    try
    {
      auto j = json::parse(resp);
      for (const auto &group : j["result"]["outputs"])
      {
        std::vector<std::pair<uint64_t, std::string>> outputs;
        for (const auto &out : group)
        {
          outputs.emplace_back(
              out["global_index"].get<uint64_t>(),
              out["key"].get<std::string>());
        }
        result.push_back(std::move(outputs));
      }
    }
    catch (...)
    {
    }

    return result;
  }

} // namespace wallet_rpc