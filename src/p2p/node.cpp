#include "node.h"
#include <serialization/binary_stream.h>
#include <common/hex.h>
#include <algorithm>
#include <random>
#include <chrono>
#include <thread>
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <spdlog/spdlog.h>

namespace p2p
{

  namespace
  {

    auto set_nonblocking(int fd) -> bool
    {
      int flags = fcntl(fd, F_GETFL, 0);
      if (flags < 0)
        return false;
      return fcntl(fd, F_SETFL, flags | O_NONBLOCK) >= 0;
    }

    auto create_listen_socket(const std::string &ip, uint16_t port) -> int
    {
      int fd = socket(AF_INET, SOCK_STREAM, 0);
      if (fd < 0)
        return -1;

      int opt = 1;
      setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

      sockaddr_in addr{};
      addr.sin_family = AF_INET;
      addr.sin_port = htons(port);
      inet_pton(AF_INET, ip.c_str(), &addr.sin_addr);

      if (bind(fd, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) < 0)
      {
        close(fd);
        return -1;
      }

      if (listen(fd, 128) < 0)
      {
        close(fd);
        return -1;
      }

      set_nonblocking(fd);
      return fd;
    }

    auto connect_socket(const NetworkAddress &addr, uint32_t timeout_ms) -> int
    {
      int fd = socket(AF_INET, SOCK_STREAM, 0);
      if (fd < 0)
        return -1;

      set_nonblocking(fd);

      sockaddr_in sa{};
      sa.sin_family = AF_INET;
      sa.sin_port = htons(addr.port);
      sa.sin_addr.s_addr = htonl(addr.ip);

      int rc = connect(fd, reinterpret_cast<sockaddr *>(&sa), sizeof(sa));
      if (rc < 0 && errno != EINPROGRESS)
      {
        close(fd);
        return -1;
      }

      if (rc < 0)
      {
        fd_set wfds;
        FD_ZERO(&wfds);
        FD_SET(fd, &wfds);

        timeval tv{};
        tv.tv_sec = timeout_ms / 1000;
        tv.tv_usec = (timeout_ms % 1000) * 1000;

        rc = select(fd + 1, nullptr, &wfds, nullptr, &tv);
        if (rc <= 0)
        {
          close(fd);
          return -1;
        }

        int err = 0;
        socklen_t len = sizeof(err);
        getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &len);
        if (err != 0)
        {
          close(fd);
          return -1;
        }
      }

      int flags = fcntl(fd, F_GETFL, 0);
      fcntl(fd, F_SETFL, flags & ~O_NONBLOCK);

      return fd;
    }

    auto read_exact(int fd, uint8_t *buf, size_t size) -> bool
    {
      size_t offset = 0;
      while (offset < size)
      {
        ssize_t n = read(fd, buf + offset, size - offset);
        if (n <= 0)
          return false;
        offset += static_cast<size_t>(n);
      }
      return true;
    }

    auto write_exact(int fd, const uint8_t *buf, size_t size) -> bool
    {
      size_t offset = 0;
      while (offset < size)
      {
        ssize_t n = write(fd, buf + offset, size - offset);
        if (n <= 0)
          return false;
        offset += static_cast<size_t>(n);
      }
      return true;
    }

  } // namespace

  Node::Node(const NodeConfig &config, uint64_t peer_id)
      : config_(config), peer_id_(peer_id), peer_manager_(config.allow_local_ip) {}

  Node::~Node()
  {
    stop();
  }

  auto Node::start() -> common::Result<void>
  {
    if (running_)
      return common::Result<void>::ok();
    running_ = true;

    accept_thread_ = std::thread(&Node::accept_loop, this);
    connect_thread_ = std::thread(&Node::connect_loop, this);
    sync_thread_ = std::thread(&Node::sync_loop, this);

    return common::Result<void>::ok();
  }

  void Node::stop()
  {
    if (!running_)
      return;
    running_ = false;

    {
      std::lock_guard lock(connections_mutex_);
      for (auto &[id, conn] : connections_)
      {
        conn.state = ConnState::Shutdown;
      }
    }

    if (accept_thread_.joinable())
      accept_thread_.join();
    if (connect_thread_.joinable())
      connect_thread_.join();
    if (sync_thread_.joinable())
      sync_thread_.join();
  }

  void Node::set_message_handler(MessageCallback handler)
  {
    message_handler_ = std::move(handler);
  }

  void Node::set_connection_handler(ConnectionCallback handler)
  {
    connection_handler_ = std::move(handler);
  }

  auto Node::send(uint64_t conn_id, const Message &msg) -> common::Result<void>
  {
    std::lock_guard lock(connections_mutex_);
    auto it = connections_.find(conn_id);
    if (it == connections_.end() || !it->second.is_active())
    {
      return common::Result<void>::err("Connection not found or not active");
    }

    auto payload = msg.serialize();
    uint32_t command = static_cast<uint32_t>(get_message_type(msg.payload));

    bool is_response = false;
    bool expect_reply = false;

    if (command < 2000)
    {
      if (std::holds_alternative<HandshakeResponse>(msg.payload) ||
          std::holds_alternative<TimedSyncResponse>(msg.payload) ||
          std::holds_alternative<PongResponse>(msg.payload))
      {
        is_response = true;
        expect_reply = false;
      }
      else
      {
        is_response = false;
        expect_reply = true;
      }
    }
    else
    {
      bool expects_response = (command == 2006 ||
                               command == 2003 ||
                               command == 2008 ||
                               command == 2010 ||
                               command == 2011);

      is_response = false;
      expect_reply = expects_response;
    }

    auto frame = encode_frame(command, payload, is_response, expect_reply ? kLevinOk : 0);

    it->second.write_queue.insert(
        it->second.write_queue.end(), frame.begin(), frame.end());

    return common::Result<void>::ok();
  }

  void Node::broadcast(const Message &msg, uint64_t exclude_conn_id)
  {
    std::lock_guard lock(connections_mutex_);
    for (auto &[id, conn] : connections_)
    {
      if (id != exclude_conn_id && conn.is_active())
      {
        auto payload = msg.serialize();
        uint32_t command = static_cast<uint32_t>(get_message_type(msg.payload));

        bool is_response = false;
        bool expect_reply = false;

        if (command < 2000)
        {
          if (std::holds_alternative<HandshakeResponse>(msg.payload) ||
              std::holds_alternative<TimedSyncResponse>(msg.payload) ||
              std::holds_alternative<PongResponse>(msg.payload))
          {
            is_response = true;
            expect_reply = false;
          }
          else
          {
            is_response = false;
            expect_reply = true;
          }
        }
        else
        {
          bool expects_response = (command == 2006 ||
                                   command == 2003 ||
                                   command == 2008 ||
                                   command == 2010 ||
                                   command == 2011);

          is_response = false;
          expect_reply = expects_response;
        }

        auto frame = encode_frame(command, payload, is_response, expect_reply ? kLevinOk : 0);
        conn.write_queue.insert(conn.write_queue.end(), frame.begin(), frame.end());
      }
    }
  }

  void Node::relay(const Message &msg, const std::vector<uint64_t> &conn_ids)
  {
    for (auto id : conn_ids)
    {
      send(id, msg);
    }
  }

  auto Node::connection_count() const -> size_t
  {
    std::lock_guard lock(connections_mutex_);
    return connections_.size();
  }

  auto Node::outgoing_count() const -> size_t
  {
    std::lock_guard lock(connections_mutex_);
    size_t count = 0;
    for (const auto &[_, conn] : connections_)
    {
      if (!conn.is_incoming)
        ++count;
    }
    return count;
  }

  void Node::drop_connection(uint64_t conn_id)
  {
    std::lock_guard lock(connections_mutex_);
    auto it = connections_.find(conn_id);
    if (it != connections_.end())
    {
      it->second.state = ConnState::Shutdown;
    }
  }

  auto Node::get_peer_list() const -> std::vector<PeerEntry>
  {
    return peer_manager_.get_all_white();
  }

  void Node::merge_peer_list(const std::vector<PeerEntry> &peers, int64_t time_delta)
  {
    peer_manager_.merge_peerlist(peers, time_delta);
  }

  auto Node::get_node_data() const -> NodeData
  {
    uint32_t port = config_.hide_my_port ? 0 : (config_.external_port != 0 ? config_.external_port : config_.bind_port);
    return NodeData::make(peer_id_, port, config_.testnet);
  }

  auto Node::get_all_connection_ids() const -> std::vector<uint64_t>
  {
    std::lock_guard lock(connections_mutex_);
    std::vector<uint64_t> ids;
    ids.reserve(connections_.size());
    for (const auto &[id, conn] : connections_)
    {
      if (conn.is_active())
        ids.push_back(id);
    }
    return ids;
  }

  auto Node::get_connection_info(uint64_t conn_id) const -> std::optional<Connection>
  {
    std::lock_guard lock(connections_mutex_);
    auto it = connections_.find(conn_id);
    if (it == connections_.end())
      return std::nullopt;
    return it->second;
  }

  auto Node::get_connection_peer_height(uint64_t conn_id) const -> uint32_t
  {
    std::lock_guard lock(connections_mutex_);
    auto it = connections_.find(conn_id);
    if (it == connections_.end())
      return 0;
    return it->second.remote_height;
  }

  void Node::set_peer_height(uint64_t conn_id, uint32_t height)
  {
    std::lock_guard lock(connections_mutex_);
    auto it = connections_.find(conn_id);
    if (it != connections_.end())
      it->second.remote_height = height;
  }

  void Node::flush_write_queue(uint64_t conn_id)
  {
    std::lock_guard lock(connections_mutex_);
    auto it = connections_.find(conn_id);
    if (it == connections_.end() || it->second.write_queue.empty())
      return;
    auto &q = it->second.write_queue;
    if (!write_exact(it->second.socket_fd, q.data(), q.size()))
    {
      spdlog::debug("Write failed on conn {}", conn_id);
    }
    q.clear();
  }

  void Node::accept_loop()
  {
    int listen_fd = create_listen_socket(config_.bind_ip, config_.bind_port);
    if (listen_fd < 0)
    {
      spdlog::error("Failed to create listen socket on {}:{}", config_.bind_ip, config_.bind_port);
      return;
    }

    spdlog::info("P2P listening on {}:{}", config_.bind_ip, config_.bind_port);

    while (running_)
    {
      fd_set rfds;
      FD_ZERO(&rfds);
      FD_SET(listen_fd, &rfds);

      timeval tv{1, 0};
      int rc = select(listen_fd + 1, &rfds, nullptr, nullptr, &tv);
      if (rc <= 0)
        continue;

      sockaddr_in addr{};
      socklen_t addr_len = sizeof(addr);
      int client_fd = accept(listen_fd, reinterpret_cast<sockaddr *>(&addr), &addr_len);
      if (client_fd < 0)
        continue;

      {
        std::lock_guard lock(connections_mutex_);
        if (connections_.size() >= config_.max_total_connections)
        {
          close(client_fd);
          continue;
        }
      }

      uint64_t conn_id = next_conn_id_++;

      Connection conn;
      conn.id = conn_id;
      conn.socket_fd = client_fd;
      conn.remote_addr.ip = ntohl(addr.sin_addr.s_addr);
      conn.remote_addr.port = ntohs(addr.sin_port);
      conn.is_incoming = true;
      conn.state = ConnState::Handshaking;
      conn.start_time = static_cast<uint64_t>(time(nullptr));
      conn.last_activity = conn.start_time;

      {
        std::lock_guard lock(connections_mutex_);
        connections_[conn_id] = conn;
      }

      spdlog::debug("Incoming connection from {}:{}", conn.remote_addr.to_string(), conn.remote_addr.port);

      if (connection_handler_)
      {
        connection_handler_(conn_id, true);
      }

      std::thread(&Node::handle_connection, this, conn_id).detach();
    }

    close(listen_fd);
  }

  void Node::connect_loop()
  {
    std::mt19937 rng(std::random_device{}());

    while (running_)
    {
      size_t current_outgoing = outgoing_count();
      size_t current_total = connection_count();
      size_t target = config_.max_outgoing;

      if (current_outgoing < target && current_total < config_.max_total_connections)
      {
        if (peer_manager_.white_count() == 0 && !config_.seed_nodes.empty())
        {
          std::vector<NetworkAddress> seeds = config_.seed_nodes;
          std::shuffle(seeds.begin(), seeds.end(), rng);
          for (const auto &addr : seeds)
          {
            if (current_outgoing >= target || current_total >= config_.max_total_connections)
              break;
            auto result = try_connect(addr);
            if (result.is_ok())
            {
              current_outgoing++;
              current_total++;
            }
          }
        }

        for (const auto &addr : config_.priority_nodes)
        {
          if (current_outgoing >= target || current_total >= config_.max_total_connections)
            break;
          auto result = try_connect(addr);
          if (result.is_ok())
          {
            current_outgoing++;
            current_total++;
          }
        }

        size_t white_count = peer_manager_.white_count();
        if (white_count > 0 && current_outgoing < target && current_total < config_.max_total_connections)
        {
          size_t idx = rng() % white_count;
          auto peer = peer_manager_.get_white(idx);
          if (peer)
          {
            try_connect(peer->address);
          }
        }
      }

      std::this_thread::sleep_for(std::chrono::seconds(2));
    }
  }

  void Node::sync_loop()
  {
    while (running_)
    {
      std::this_thread::sleep_for(std::chrono::seconds(config_.sync_interval_sec));
      if (!running_)
        break;

      TimedSyncRequest req;
      req.sync_data.current_height = 0;
      req.sync_data.top_block_hash = {};

      broadcast(Message{MessageType::TimedSync, req});
    }
  }

  void Node::handle_connection(uint64_t conn_id)
  {
    int fd = -1;
    bool is_incoming = false;
    {
      std::lock_guard lock(connections_mutex_);
      auto it = connections_.find(conn_id);
      if (it == connections_.end())
        return;
      fd = it->second.socket_fd;
      is_incoming = it->second.is_incoming;
      it->second.state = ConnState::Normal;
    }

    if (fd < 0)
      return;

    uint8_t header_buf[sizeof(FrameHeader)];
    bool connected = true;

    while (running_ && connected)
    {
      {
        std::lock_guard lock(connections_mutex_);
        auto it = connections_.find(conn_id);
        if (it != connections_.end() && !it->second.write_queue.empty())
        {
          auto &q = it->second.write_queue;
          if (!write_exact(fd, q.data(), q.size()))
          {
            spdlog::debug("Write failed on conn {}", conn_id);
            connected = false;
            break;
          }
          q.clear();
        }
      }

      {
        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(fd, &rfds);
        struct timeval tv{0, 100000};
        int rc = select(fd + 1, &rfds, nullptr, nullptr, &tv);
        if (rc < 0)
        {
          if (errno == EINTR)
            continue;
          connected = false;
          break;
        }
        if (rc == 0)
          continue;
      }

      if (!read_exact(fd, header_buf, sizeof(FrameHeader)))
      {
        connected = false;
        break;
      }

      auto header_result = decode_frame_header(std::span<const uint8_t>(header_buf, sizeof(FrameHeader)));
      if (!header_result)
      {
        spdlog::debug("Bad frame header from conn {}", conn_id);
        connected = false;
        break;
      }

      auto &[header, header_size] = *header_result;

      std::vector<uint8_t> payload(header.payload_size);
      if (header.payload_size > 0)
      {
        if (!read_exact(fd, payload.data(), header.payload_size))
        {
          connected = false;
          break;
        }
      }

      bool is_request = (header.flags == kLevinRequest);

      if (!is_request && header.flags == 0)
      {
        uint32_t cmd = header.command;
        if (cmd == 2004 ||
            cmd == 2007 ||
            cmd == 2009 ||
            cmd == 2012)
        {
          is_request = false;
        }
      }

      MessageType msg_type = static_cast<MessageType>(header.command);
      auto msg = Message::deserialize(payload, msg_type, is_request);

      if (msg && message_handler_)
      {
        message_handler_(conn_id, *msg);
      }

      {
        std::lock_guard lock(connections_mutex_);
        auto it = connections_.find(conn_id);
        if (it != connections_.end())
        {
          it->second.last_activity = static_cast<uint64_t>(time(nullptr));
        }
      }
    }

    {
      std::lock_guard lock(connections_mutex_);
      auto it = connections_.find(conn_id);
      if (it != connections_.end())
      {
        close(it->second.socket_fd);
        it->second.socket_fd = -1;
        it->second.state = ConnState::Shutdown;
      }
    }

    if (connection_handler_)
    {
      connection_handler_(conn_id, false);
    }

    {
      std::lock_guard lock(connections_mutex_);
      connections_.erase(conn_id);
    }
  }

  auto Node::try_connect(const NetworkAddress &addr) -> common::Result<uint64_t>
  {
    int fd = connect_socket(addr, config_.connect_timeout_ms);
    if (fd < 0)
      return common::Result<uint64_t>::err("Connection failed");

    HandshakeRequest handshake;
    handshake.node_data = get_node_data();
    handshake.sync_data.current_height = current_height_;
    Message msg{MessageType::Handshake, handshake};
    auto payload = msg.serialize();
    auto frame = encode_frame(static_cast<uint32_t>(MessageType::Handshake), payload, false, kLevinOk);
    if (!write_exact(fd, frame.data(), frame.size()))
    {
      close(fd);
      return common::Result<uint64_t>::err("Failed to send handshake");
    }

    uint64_t conn_id = next_conn_id_++;
    Connection conn;
    conn.id = conn_id;
    conn.socket_fd = fd;
    conn.remote_addr = addr;
    conn.is_incoming = false;
    conn.state = ConnState::Normal;
    conn.start_time = static_cast<uint64_t>(time(nullptr));
    conn.last_activity = conn.start_time;

    {
      std::lock_guard lock(connections_mutex_);
      connections_[conn_id] = conn;
    }

    if (connection_handler_)
      connection_handler_(conn_id, true);

    std::thread(&Node::handle_connection, this, conn_id).detach();

    return common::Result<uint64_t>::ok(conn_id);
  }

} // namespace p2p