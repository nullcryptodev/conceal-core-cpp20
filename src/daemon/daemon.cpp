#include "daemon.h"
#include <storage/block_store.h>
#include <crypto/random.h>
#include <spdlog/spdlog.h>
#include <chrono>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <arpa/inet.h>

namespace conceald
{

  Daemon::Daemon(const DaemonConfig &config)
      : config_(config)
  {

    storage::DatabaseConfig db_config;
    db_config.data_dir = config_.data_dir + "/mdbx_blocks";
    db_ = std::make_unique<storage::Database>(db_config);

    block_validator_ = std::make_unique<consensus::BlockValidator>(*db_);
    tx_validator_ = std::make_unique<consensus::TxValidator>();
    checkpoints_ = std::make_unique<consensus::CheckpointManager>();
    tx_pool_ = std::make_unique<mempool::TxPool>();

    uint64_t peer_id = crypto::rand<uint64_t>();

    p2p::NodeConfig p2p_config;
    p2p_config.bind_ip = config_.p2p_bind_ip;
    p2p_config.bind_port = config_.p2p_bind_port;
    p2p_config.external_port = config_.p2p_external_port;
    p2p_config.hide_my_port = config_.hide_my_port;
    p2p_config.allow_local_ip = config_.allow_local_ip;
    p2p_config.testnet = config_.testnet;
    p2p_config.min_outgoing = config_.min_connections;
    p2p_config.max_outgoing = config_.max_connections;

    auto resolve_address = [](const std::string &addr_str) -> p2p::NetworkAddress
    {
      p2p::NetworkAddress addr = p2p::NetworkAddress::from_string(addr_str);
      if (addr.ip != 0)
        return addr;
      auto colon = addr_str.find_last_of(':');
      if (colon == std::string::npos)
        return addr;
      std::string hostname = addr_str.substr(0, colon);
      uint16_t port = addr.port;
      struct addrinfo hints{}, *res;
      hints.ai_family = AF_INET;
      hints.ai_socktype = SOCK_STREAM;
      int ret = getaddrinfo(hostname.c_str(), nullptr, &hints, &res);
      if (ret != 0 || !res)
        return addr;
      struct sockaddr_in *ipv4 = reinterpret_cast<struct sockaddr_in *>(res->ai_addr);
      addr.ip = ntohl(ipv4->sin_addr.s_addr);
      addr.port = port;
      freeaddrinfo(res);
      return addr;
    };

    for (const auto &seed : config_.seed_nodes)
    {
      auto addr = resolve_address(seed);
      if (addr.ip != 0 && addr.port != 0)
        p2p_config.seed_nodes.push_back(addr);
    }
    for (const auto &node : config_.priority_nodes)
    {
      auto addr = resolve_address(node);
      if (addr.ip != 0 && addr.port != 0)
        p2p_config.priority_nodes.push_back(addr);
    }
    for (const auto &peer : config_.add_peers)
    {
      auto addr = resolve_address(peer);
      if (addr.ip != 0 && addr.port != 0)
        p2p_config.priority_nodes.push_back(addr);
    }

    p2p_node_ = std::make_unique<p2p::Node>(p2p_config, peer_id);

    sync_client_ = std::make_unique<p2p::SyncClient>(
        *p2p_node_, *db_, *block_validator_, *tx_validator_, *tx_pool_);

    checkpoints_->load_builtins(config_.testnet);
  }

  Daemon::~Daemon() { stop(); }

  auto Daemon::start() -> bool
  {
    if (running_.exchange(true))
      return true;

    // Start SyncClient first so its message handlers are registered
    // before the P2P node starts accepting connections.
    auto result = sync_client_->start();
    if (!result)
      return false;

    result = p2p_node_->start();
    if (!result)
    {
      sync_client_->stop();
      return false;
    }

    spdlog::info("Blockchain height: {}", get_height());
    spdlog::info("Daemon started successfully");

    maintenance_thread_ = std::thread(&Daemon::maintenance_loop, this);
    return true;
  }

  void Daemon::stop()
  {
    if (!running_.exchange(false))
      return;
    std::this_thread::sleep_for(std::chrono::seconds(1));
    if (sync_client_)
      sync_client_->stop();
    if (p2p_node_)
      p2p_node_->stop();
    if (maintenance_thread_.joinable())
      maintenance_thread_.join();
  }

  auto Daemon::get_height() const -> uint32_t
  {
    try
    {
      auto txn = db_->begin_read_txn();
      storage::BlockStore store(*db_);
      return store.find_contiguous_top(txn);
    }
    catch (...)
    {
      return 0;
    }
  }

  auto Daemon::get_top_block_hash() const -> std::string
  {
    try
    {
      auto txn = db_->begin_read_txn();
      storage::BlockStore store(*db_);
      auto height = store.find_contiguous_top(txn);
      auto hash = store.get_hash_at_height(txn, height);
      if (hash)
        return hash.value().to_hex();
    }
    catch (...)
    {
    }
    return "0000000000000000000000000000000000000000000000000000000000000000";
  }

  auto Daemon::get_connection_count() const -> size_t
  {
    return p2p_node_->connection_count();
  }

  auto Daemon::get_difficulty() const -> uint64_t
  {
    return 1;
  }

  void Daemon::maintenance_loop()
  {
    uint32_t last_height = get_height();
    spdlog::info("Starting sync from height {}", last_height);

    auto last_keep_alive = std::chrono::steady_clock::now();
    auto last_sync_check = std::chrono::steady_clock::now();
    auto last_purge = std::chrono::steady_clock::now();

    while (running_)
    {
      std::this_thread::sleep_for(std::chrono::milliseconds(500));

      if (!running_)
        break;

      auto now = std::chrono::steady_clock::now();

      // Send keep-alive EVERY SECOND to prevent disconnections
      if (std::chrono::duration_cast<std::chrono::seconds>(now - last_keep_alive).count() >= 1)
      {
        last_keep_alive = now;
        if (sync_client_)
        {
          sync_client_->send_keep_alive_to_peers();
        }
      }

      // Check sync every 2 seconds
      if (std::chrono::duration_cast<std::chrono::seconds>(now - last_sync_check).count() >= 2)
      {
        last_sync_check = now;
        if (sync_client_)
        {
          sync_client_->check_sync_needed();

          if (sync_client_->has_pending_chain_request())
          {
            auto elapsed = now - sync_client_->last_chain_request_time();
            if (elapsed > std::chrono::seconds(60))
            {
              spdlog::warn("Chain request timed out after 60 seconds, retrying...");
              sync_client_->retry_chain_request();
            }
          }
        }
      }

      // Purge mempool every 10 seconds
      if (std::chrono::duration_cast<std::chrono::seconds>(now - last_purge).count() >= 10)
      {
        last_purge = now;
        if (tx_pool_)
        {
          tx_pool_->purge_expired(static_cast<uint64_t>(time(nullptr)), consensus::kMempoolTxLiveTime);
        }
      }

      try
      {
        uint32_t current_height = get_height();
        size_t connections = get_connection_count();

        if (current_height != last_height)
        {
          spdlog::info("Height: {} (+{}), Connections: {}",
                       current_height,
                       current_height - last_height,
                       connections);
          last_height = current_height;
        }
        else
        {
          spdlog::debug("Height: {}, Connections: {}", current_height, connections);
        }
      }
      catch (const std::exception &e)
      {
        spdlog::debug("Maintenance loop error: {}", e.what());
      }
    }
  }

} // namespace conceald