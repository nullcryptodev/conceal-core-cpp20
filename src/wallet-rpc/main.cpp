#include "rpc_server.h"
#include "wallet_manager.h"
#include "multi_wallet_manager.h"
#include <spdlog/spdlog.h>
#include <csignal>
#include <atomic>
#include <thread>
#include <chrono>
#include <string>

std::atomic<bool> g_running{true};

void signal_handler(int)
{
  g_running = false;
}

void print_usage(const char *name)
{
  spdlog::info("Conceal Wallet RPC Server v2.0.0");
  spdlog::info("");
  spdlog::info("Usage: {} [options]", name);
  spdlog::info("");
  spdlog::info("Options:");
  spdlog::info("  --port <port>           RPC server port (default: 16001)");
  spdlog::info("  --bind <address>        Bind address (default: 127.0.0.1)");
  spdlog::info("  --cors <domain>         CORS domain for web wallets (default: none)");
  spdlog::info("  --data-dir <path>       Wallet data directory (default: ./wallet_data)");
  spdlog::info("  --daemon-host <host>    Daemon host (default: 127.0.0.1)");
  spdlog::info("  --daemon-port <port>    Daemon RPC port (default: 16000)");
  spdlog::info("  --multi-wallet          Enable multi-wallet mode (for exchanges/hosting)");
  spdlog::info("  --generate-wallet       Create a new wallet on startup");
  spdlog::info("  --password <pwd>        Wallet password");
  spdlog::info("  --log-level <level>     Log level (default: info)");
  spdlog::info("  --help, -h              Show this help");
}

auto main(int argc, char *argv[]) -> int
{
  // Default configuration
  uint16_t port = 16001;
  std::string bind_address = "127.0.0.1";
  std::string cors_domain;
  std::string data_dir = "./wallet_data";
  std::string daemon_host = "127.0.0.1";
  uint16_t daemon_port = 16000;
  bool multi_wallet = false;
  bool generate_wallet = false;
  std::string password;
  std::string log_level = "info";

  // Parse arguments
  for (int i = 1; i < argc; ++i)
  {
    std::string_view arg = argv[i];

    if (arg == "--port" && i + 1 < argc)
    {
      port = static_cast<uint16_t>(std::stoi(argv[++i]));
    }
    else if (arg == "--bind" && i + 1 < argc)
    {
      bind_address = argv[++i];
    }
    else if (arg == "--cors" && i + 1 < argc)
    {
      cors_domain = argv[++i];
    }
    else if (arg == "--data-dir" && i + 1 < argc)
    {
      data_dir = argv[++i];
    }
    else if (arg == "--daemon-host" && i + 1 < argc)
    {
      daemon_host = argv[++i];
    }
    else if (arg == "--daemon-port" && i + 1 < argc)
    {
      daemon_port = static_cast<uint16_t>(std::stoi(argv[++i]));
    }
    else if (arg == "--multi-wallet")
    {
      multi_wallet = true;
    }
    else if (arg == "--generate-wallet")
    {
      generate_wallet = true;
    }
    else if (arg == "--password" && i + 1 < argc)
    {
      password = argv[++i];
    }
    else if (arg == "--log-level" && i + 1 < argc)
    {
      log_level = argv[++i];
    }
    else if (arg == "--help" || arg == "-h")
    {
      print_usage(argv[0]);
      return 0;
    }
  }

  // Setup logging
  spdlog::set_level(spdlog::level::from_str(log_level));
  spdlog::info("Conceal Wallet RPC Server v2.0.0 starting...");

  // Setup signal handling
  signal(SIGINT, signal_handler);
  signal(SIGTERM, signal_handler);

  if (multi_wallet)
  {
    // Multi-wallet mode
    spdlog::info("Running in multi-wallet mode");
    spdlog::info("Wallet data directory: {}", data_dir);

    wallet_rpc::MultiWalletManager multi_wallet(data_dir, daemon_host, daemon_port);
    wallet_rpc::RpcServer server(port, multi_wallet, bind_address);

    if (!cors_domain.empty())
    {
      server.set_cors(cors_domain);
    }

    if (!server.start())
    {
      spdlog::error("Failed to start RPC server");
      return 1;
    }

    spdlog::info("Multi-wallet RPC server listening on {}:{}", bind_address, port);
    spdlog::info("Manage wallets via createWallet, loadWallet, listWallets RPC methods.");

    // Wait for shutdown
    while (g_running)
    {
      std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }

    spdlog::info("Shutting down...");
    server.stop();
    spdlog::info("Multi-wallet RPC server stopped.");
  }
  else
  {
    // Single-wallet mode
    spdlog::info("Running in single-wallet mode");

    wallet_rpc::WalletManager wallet(data_dir, daemon_host, daemon_port);

    // Auto-generate wallet if requested
    if (generate_wallet)
    {
      if (wallet.has_wallet())
      {
        spdlog::warn("Wallet already exists at {}, skipping generation", data_dir);
      }
      else
      {
        if (password.empty())
        {
          spdlog::error("--password is required with --generate-wallet");
          return 1;
        }
        auto result = wallet.create_wallet(password);
        if (result)
        {
          spdlog::info("New wallet created: {}", result.value());
        }
        else
        {
          spdlog::error("Failed to create wallet: {}", result.error());
          return 1;
        }
      }
    }

    wallet_rpc::RpcServer server(port, wallet, bind_address);

    if (!cors_domain.empty())
    {
      server.set_cors(cors_domain);
    }

    if (!server.start())
    {
      spdlog::error("Failed to start RPC server");
      return 1;
    }

    spdlog::info("Wallet RPC server listening on {}:{}", bind_address, port);

    if (wallet.has_wallet() && !wallet.get_status().locked)
    {
      spdlog::info("Wallet loaded: {}", wallet.get_address());
    }
    else if (wallet.has_wallet())
    {
      spdlog::info("Wallet exists but is locked. Use 'unlockWallet' RPC to open.");
    }
    else
    {
      spdlog::info("No wallet found. Use 'createWallet' or 'importWallet' RPC.");
    }

    // Wait for shutdown
    while (g_running)
    {
      std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }

    spdlog::info("Shutting down...");
    server.stop();
    wallet.lock();
    spdlog::info("Wallet RPC server stopped.");
  }

  return 0;
}