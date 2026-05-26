#include <catch2/catch_test_macros.hpp>
#include <p2p/message.h>
#include <p2p/framing.h>
#include <crypto/types.h>
#include <cstring>
#include <string>
#include <iomanip>
#include <random>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <iostream>

using namespace p2p;

static auto resolve_host(const std::string &host, uint16_t port) -> std::optional<NetworkAddress>
{
  struct addrinfo hints{};
  hints.ai_family = AF_INET;
  hints.ai_socktype = SOCK_STREAM;
  struct addrinfo *result = nullptr;
  if (getaddrinfo(host.c_str(), nullptr, &hints, &result) != 0 || !result)
    return std::nullopt;
  NetworkAddress addr{};
  auto *sa = reinterpret_cast<struct sockaddr_in *>(result->ai_addr);
  addr.ip = ntohl(sa->sin_addr.s_addr);
  addr.port = port;
  freeaddrinfo(result);
  return addr;
}

static auto connect_to_peer(const NetworkAddress &addr, int timeout_sec) -> int
{
  int fd = socket(AF_INET, SOCK_STREAM, 0);
  if (fd < 0)
    return -1;
  int flags = fcntl(fd, F_GETFL, 0);
  fcntl(fd, F_SETFL, flags | O_NONBLOCK);
  struct sockaddr_in sa{};
  sa.sin_family = AF_INET;
  sa.sin_port = htons(static_cast<uint16_t>(addr.port));
  sa.sin_addr.s_addr = htonl(addr.ip);
  int rc = connect(fd, reinterpret_cast<struct sockaddr *>(&sa), sizeof(sa));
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
    struct timeval tv{timeout_sec, 0};
    if (select(fd + 1, nullptr, &wfds, nullptr, &tv) <= 0)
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
  fcntl(fd, F_SETFL, flags & ~O_NONBLOCK);
  return fd;
}

static auto read_exact(int fd, uint8_t *buf, size_t size) -> bool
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

static auto write_exact(int fd, const uint8_t *buf, size_t size) -> bool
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

static auto build_handshake_frame() -> std::vector<uint8_t>
{
  static std::mt19937_64 rng(std::random_device{}());
  HandshakeRequest req{};
  req.node_data = NodeData::make(rng(), 15000, false);
  req.node_data.protocol_version = 1;
  req.sync_data.current_height = 0;
  std::memset(req.sync_data.top_block_hash.data(), 0, 32);
  Message msg{MessageType::Handshake, req};
  auto payload = msg.serialize();
  return encode_frame(static_cast<uint32_t>(MessageType::Handshake), payload, false, kLevinOk);
}

TEST_CASE("Live handshake with seed node", "[live][network]")
{
  auto addr = resolve_host("seed1.conceal.network", 15000);
  if (!addr)
    addr = resolve_host("seed2.conceal.network", 15000);
  if (!addr)
    addr = resolve_host("seed3.conceal.network", 15000);
  REQUIRE(addr.has_value());
  std::cout << "Connecting to " << addr->to_string() << std::endl;

  int fd = connect_to_peer(*addr, 10);
  REQUIRE(fd >= 0);

  auto frame = build_handshake_frame();
  REQUIRE(write_exact(fd, frame.data(), frame.size()));
  std::cout << "Sent handshake (" << frame.size() << " bytes)" << std::endl;

  {
    fd_set rfds;
    FD_ZERO(&rfds);
    FD_SET(fd, &rfds);
    struct timeval tv{15, 0};
    REQUIRE(select(fd + 1, &rfds, nullptr, nullptr, &tv) > 0);
  }

  uint8_t header_buf[sizeof(FrameHeader)];
  REQUIRE(read_exact(fd, header_buf, sizeof(FrameHeader)));
  auto header_result = decode_frame_header(std::span<const uint8_t>(header_buf, sizeof(FrameHeader)));
  REQUIRE(header_result.has_value());
  auto &[header, header_size] = *header_result;

  REQUIRE(header.command == 1001);
  REQUIRE(header.flags == kLevinResponse);

  std::vector<uint8_t> payload(header.payload_size);
  if (header.payload_size > 0)
    REQUIRE(read_exact(fd, payload.data(), header.payload_size));

  auto msg = Message::deserialize(payload, MessageType::Handshake, false);
  REQUIRE(msg.has_value());
  REQUIRE(std::holds_alternative<HandshakeResponse>(msg->payload));

  const auto &resp = std::get<HandshakeResponse>(msg->payload);
  std::cout << "Peer height: " << resp.sync_data.current_height << std::endl;
  std::cout << "Peer list: " << resp.peer_list.size() << " entries" << std::endl;

  REQUIRE(resp.node_data.protocol_version > 0);
  REQUIRE(resp.sync_data.current_height > 0);
  REQUIRE(resp.peer_list.size() > 0);

  // Check follow-up message
  {
    fd_set rfds;
    FD_ZERO(&rfds);
    FD_SET(fd, &rfds);
    struct timeval tv{30, 0};
    if (select(fd + 1, &rfds, nullptr, nullptr, &tv) > 0)
    {
      uint8_t next_header[sizeof(FrameHeader)];
      if (read_exact(fd, next_header, sizeof(FrameHeader)))
      {
        auto next = decode_frame_header(std::span<const uint8_t>(next_header, sizeof(FrameHeader)));
        if (next)
        {
          auto &[nh, no] = *next;
          std::vector<uint8_t> np(nh.payload_size);
          if (nh.payload_size > 0 && read_exact(fd, np.data(), nh.payload_size))
          {
            auto next_msg = Message::deserialize(np, static_cast<MessageType>(nh.command), (nh.flags == kLevinRequest));
            if (next_msg)
            {
              std::visit([](const auto &p)
                         {
                using T = std::decay_t<decltype(p)>;
                if constexpr (std::is_same_v<T, ChainRequestData>)
                  std::cout << "Peer requested chain (" << p.block_ids.size() << " block IDs)" << std::endl;
                else if constexpr (std::is_same_v<T, TimedSyncRequest>)
                  std::cout << "Peer sent TimedSync (height=" << p.sync_data.current_height << ")" << std::endl; }, next_msg->payload);
            }
          }
        }
      }
    }
  }

  close(fd);
  std::cout << "Test passed!" << std::endl;
}