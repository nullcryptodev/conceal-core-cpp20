#include "daemon.h"
#include "daemon_config.h"
#include "rpc_handler.h"
#include <httplib.h>
#include <spdlog/spdlog.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <csignal>
#include <atomic>
#include <thread>
#include <chrono>

std::atomic<bool> g_running{true};

void signal_handler(int) { g_running = false; }

void print_banner()
{
  spdlog::info("Conceal Network Daemon v2.0.0");
  spdlog::info("Clean-room C++20 rewrite");
}

void print_usage(const char *name)
{
  spdlog::info("Usage: {} [options]", name);
  spdlog::info("");
  spdlog::info("Options:");
  spdlog::info("  --config <path>         Configuration file path (JSON)");
  spdlog::info("  --data-dir <path>       Data directory (default: ./data)");
  spdlog::info("  --p2p-port <port>       P2P port (default: 15000)");
  spdlog::info("  --rpc-port <port>       RPC port (default: 16000)");
  spdlog::info("  --rpc-bind <ip>         RPC bind address (default: 127.0.0.1)");
  spdlog::info("  --add-peer <addr>       Add a peer (host:port or ip:port)");
  spdlog::info("  --seed-node <addr>      Add a seed node");
  spdlog::info("  --testnet               Run on testnet");
  spdlog::info("  --log-level <level>     Log level: trace, debug, info, warn, error");
  spdlog::info("  --log-file <path>       Log file path");
  spdlog::info("  --help, -h              Show this help");
}

auto main(int argc, char *argv[]) -> int
{
  print_banner();

  signal(SIGINT, signal_handler);
  signal(SIGTERM, signal_handler);

  conceald::DaemonConfig config = conceald::DaemonConfig::defaults();

  for (int i = 1; i < argc; ++i)
  {
    std::string_view arg = argv[i];
    if (arg == "--config" && i + 1 < argc)
    {
      config = conceald::DaemonConfig::load(argv[++i]);
    }
    else if (arg == "--data-dir" && i + 1 < argc)
    {
      config.data_dir = argv[++i];
    }
    else if (arg == "--p2p-port" && i + 1 < argc)
    {
      config.p2p_bind_port = static_cast<uint16_t>(std::stoi(argv[++i]));
    }
    else if (arg == "--rpc-port" && i + 1 < argc)
    {
      config.rpc_bind_port = static_cast<uint16_t>(std::stoi(argv[++i]));
    }
    else if (arg == "--rpc-bind" && i + 1 < argc)
    {
      config.rpc_bind_ip = argv[++i];
    }
    else if (arg == "--add-peer" && i + 1 < argc)
    {
      config.add_peers.push_back(argv[++i]);
    }
    else if (arg == "--seed-node" && i + 1 < argc)
    {
      config.seed_nodes.push_back(argv[++i]);
    }
    else if (arg == "--testnet")
    {
      config.testnet = true;
    }
    else if (arg == "--log-level" && i + 1 < argc)
    {
      config.log_level = argv[++i];
    }
    else if (arg == "--log-file" && i + 1 < argc)
    {
      config.log_file = argv[++i];
    }
    else if (arg == "--help" || arg == "-h")
    {
      print_usage(argv[0]);
      return 0;
    }
  }

  if (config.seed_nodes.empty())
  {
    config.seed_nodes = conceald::DaemonConfig::default_seed_nodes();
  }

  auto console_sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
  console_sink->set_level(spdlog::level::from_str(config.log_level));

  std::vector<spdlog::sink_ptr> sinks{console_sink};
  if (!config.log_file.empty())
  {
    auto file_sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(config.log_file, true);
    file_sink->set_level(spdlog::level::trace);
    sinks.push_back(file_sink);
  }

  auto logger = std::make_shared<spdlog::logger>("conceald", sinks.begin(), sinks.end());
  logger->set_level(spdlog::level::from_str(config.log_level));
  spdlog::set_default_logger(logger);

  spdlog::info("Starting daemon...");
  spdlog::info("Data directory: {}", config.data_dir);
  spdlog::info("P2P: {}:{}", config.p2p_bind_ip, config.p2p_bind_port);
  spdlog::info("RPC: {}:{}", config.rpc_bind_ip, config.rpc_bind_port);
  if (config.testnet)
    spdlog::info("Network: TESTNET");

  conceald::Daemon daemon(config);

  if (!daemon.start())
  {
    spdlog::error("Failed to start daemon");
    return 1;
  }

  spdlog::info("Daemon started successfully");

  conceald::RpcHandler rpc_handler(daemon);

  httplib::Server rpc_server;

  rpc_server.Post("/json_rpc", [&rpc_handler](const httplib::Request &req, httplib::Response &res)
                  {
        res.set_header("Content-Type", "application/json");
        res.set_header("Access-Control-Allow-Origin", "*");
        res.set_header("Access-Control-Allow-Headers", "Content-Type");
        res.body = rpc_handler.handle(req.body); });

  rpc_server.Options("/json_rpc", [](const httplib::Request &, httplib::Response &res)
                     {
        res.set_header("Access-Control-Allow-Origin", "*");
        res.set_header("Access-Control-Allow-Headers", "Content-Type");
        res.set_header("Access-Control-Allow-Methods", "POST, OPTIONS");
        res.status = 204; });

  rpc_server.Get("/health", [&daemon](const httplib::Request &, httplib::Response &res)
                 {
        conceald::json status;
        status["status"] = daemon.is_running() ? "ok" : "stopped";
        status["height"] = daemon.get_height();
        status["connections"] = daemon.get_connection_count();
        res.set_content(status.dump(), "application/json"); });

  std::thread rpc_thread([&rpc_server, &config]()
                         { rpc_server.listen(config.rpc_bind_ip.c_str(), config.rpc_bind_port); });

  spdlog::info("RPC server listening on {}:{}", config.rpc_bind_ip, config.rpc_bind_port);
  spdlog::info("Daemon is ready. Press Ctrl+C to stop.");

  while (g_running)
  {
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
  }

  spdlog::info("Shutting down...");

  rpc_server.stop();
  if (rpc_thread.joinable())
    rpc_thread.join();

  daemon.stop();

  spdlog::info("Daemon stopped. Goodbye.");
  return 0;
}