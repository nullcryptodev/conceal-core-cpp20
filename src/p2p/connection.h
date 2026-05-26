#pragma once

#include "message.h"
#include <cstdint>
#include <string>
#include <vector>
#include <chrono>
#include <functional>

namespace p2p
{

  class Node;

  enum class ConnState
  {
    Connecting,
    Handshaking,
    Synchronizing,
    Idle,
    Normal,
    Shutdown,
  };

  struct Connection
  {
    uint64_t id = 0;
    int socket_fd = -1;
    uint64_t peer_id = 0;
    NetworkAddress remote_addr;
    bool is_incoming = false;
    ConnState state = ConnState::Connecting;
    uint8_t protocol_version = 0;
    uint32_t remote_height = 0;
    uint64_t start_time = 0;
    uint64_t last_activity = 0;
    std::vector<uint8_t> write_queue;

    std::vector<crypto::Hash> requested_objects;
    uint32_t last_response_height = 0;

    [[nodiscard]] auto to_string() const -> std::string;
    [[nodiscard]] auto is_active() const -> bool
    {
      return state != ConnState::Shutdown;
    }
  };

  using MessageHandler = std::function<void(uint64_t conn_id, Message msg)>;
  using ConnectionCallback = std::function<void(uint64_t conn_id, bool connected)>;

} // namespace p2p