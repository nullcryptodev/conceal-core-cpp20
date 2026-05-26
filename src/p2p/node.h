#pragma once

#include "message.h"
#include "framing.h"
#include "connection.h"
#include "peer_manager.h"
#include <common/result.h>
#include <crypto/types.h>
#include <vector>
#include <unordered_map>
#include <queue>
#include <functional>
#include <thread>
#include <atomic>
#include <mutex>

namespace p2p
{

  struct NodeConfig
  {
    std::string bind_ip = "0.0.0.0";
    uint16_t bind_port = 15000;
    uint16_t external_port = 0;
    bool allow_local_ip = false;
    bool hide_my_port = false;
    bool testnet = false;

    std::vector<NetworkAddress> seed_nodes;
    std::vector<NetworkAddress> priority_nodes;
    std::vector<NetworkAddress> exclusive_nodes;

    uint32_t connect_timeout_ms = 5000;
    uint32_t handshake_timeout_ms = 5000;
    uint32_t sync_interval_sec = 60;

    size_t min_outgoing = 4;
    size_t max_outgoing = 8;
    size_t max_total_connections = 16;
    size_t anchor_connections = 2;
  };

  class Node
  {
  public:
    using MessageCallback = std::function<void(uint64_t conn_id, Message msg)>;
    using ConnectionCallback = std::function<void(uint64_t conn_id, bool connected)>;

    Node(const NodeConfig &config, uint64_t peer_id);
    ~Node();

    auto start() -> common::Result<void>;
    void stop();
    [[nodiscard]] auto is_running() const -> bool { return running_; }

    void set_message_handler(MessageCallback handler);
    void set_connection_handler(ConnectionCallback handler);

    auto send(uint64_t conn_id, const Message &msg) -> common::Result<void>;
    void broadcast(const Message &msg, uint64_t exclude_conn_id = 0);
    void relay(const Message &msg, const std::vector<uint64_t> &conn_ids);

    [[nodiscard]] auto connection_count() const -> size_t;
    [[nodiscard]] auto outgoing_count() const -> size_t;
    void drop_connection(uint64_t conn_id);

    [[nodiscard]] auto get_peer_list() const -> std::vector<PeerEntry>;
    void merge_peer_list(const std::vector<PeerEntry> &peers, int64_t time_delta = 0);

    [[nodiscard]] auto get_peer_id() const -> uint64_t { return peer_id_; }
    [[nodiscard]] auto get_node_data() const -> NodeData;
    [[nodiscard]] auto get_peer_manager() -> PeerManager & { return peer_manager_; }

    void set_current_height(uint32_t height) { current_height_ = height; }

    [[nodiscard]] auto get_all_connection_ids() const -> std::vector<uint64_t>;
    [[nodiscard]] auto get_connection_info(uint64_t conn_id) const -> std::optional<Connection>;
    [[nodiscard]] auto get_connection_peer_height(uint64_t conn_id) const -> uint32_t;

    void set_peer_height(uint64_t conn_id, uint32_t height);
    void flush_write_queue(uint64_t conn_id);

  private:
    NodeConfig config_;
    uint64_t peer_id_;
    std::atomic<bool> running_{false};
    uint32_t current_height_ = 0;

    PeerManager peer_manager_;

    mutable std::mutex connections_mutex_;
    std::unordered_map<uint64_t, Connection> connections_;
    uint64_t next_conn_id_ = 1;

    std::queue<std::pair<uint64_t, Message>> incoming_queue_;
    mutable std::mutex queue_mutex_;

    MessageCallback message_handler_;
    ConnectionCallback connection_handler_;

    std::thread accept_thread_;
    std::thread connect_thread_;
    std::thread sync_thread_;

    void accept_loop();
    void connect_loop();
    void sync_loop();
    void handle_connection(uint64_t conn_id);
    auto try_connect(const NetworkAddress &addr) -> common::Result<uint64_t>;
    void process_incoming_message(uint64_t conn_id, const Message &msg);
  };

} // namespace p2p