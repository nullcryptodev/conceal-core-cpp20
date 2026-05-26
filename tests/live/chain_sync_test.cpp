#include <catch2/catch_test_macros.hpp>
#include <p2p/message.h>
#include <p2p/framing.h>
#include <serialization/raw_binary.h>
#include <serialization/transaction_serialize.h>
#include <crypto/hash.h>
#include <storage/database.h>
#include <storage/block_store.h>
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

static const uint8_t genesis_hash[32] = {
    0xb9,
    0xdc,
    0x43,
    0x2e,
    0x56,
    0xe3,
    0x7b,
    0x52,
    0x77,
    0x19,
    0x70,
    0xce,
    0x01,
    0x4d,
    0xd2,
    0x3f,
    0xda,
    0x51,
    0x7c,
    0xfd,
    0x4f,
    0xc5,
    0xa9,
    0xb2,
    0x96,
    0xf1,
    0x95,
    0x4b,
    0x7d,
    0x45,
    0x05,
    0xde,
};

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

static auto read_frame(int fd, int timeout_sec) -> std::optional<std::pair<FrameHeader, std::vector<uint8_t>>>
{
  fd_set rfds;
  FD_ZERO(&rfds);
  FD_SET(fd, &rfds);
  struct timeval tv{timeout_sec, 0};
  if (select(fd + 1, &rfds, nullptr, nullptr, &tv) <= 0)
    return std::nullopt;

  uint8_t header_buf[sizeof(FrameHeader)];
  if (!read_exact(fd, header_buf, sizeof(FrameHeader)))
    return std::nullopt;

  auto result = decode_frame_header(std::span<const uint8_t>(header_buf, sizeof(FrameHeader)));
  if (!result)
    return std::nullopt;

  auto &[header, off] = *result;
  std::vector<uint8_t> payload(header.payload_size);
  if (header.payload_size > 0 && !read_exact(fd, payload.data(), header.payload_size))
    return std::nullopt;

  return std::make_pair(header, std::move(payload));
}

static void send_message(int fd, const Message &msg, bool is_response = false)
{
  auto payload = msg.serialize();
  uint32_t cmd = static_cast<uint32_t>(get_message_type(msg.payload));
  auto frame = encode_frame(cmd, payload, is_response);
  write_exact(fd, frame.data(), frame.size());
}

TEST_CASE("Live chain sync with seed node", "[live][sync]")
{
  storage::DatabaseConfig db_config;
  db_config.data_dir = "/tmp/conceal_sync_test";
  db_config.read_only = false;
  storage::Database db(db_config);
  storage::BlockStore block_store(db);

  auto addr = resolve_host("seed1.conceal.network", 15000);
  if (!addr)
    addr = resolve_host("seed2.conceal.network", 15000);
  if (!addr)
    addr = resolve_host("seed3.conceal.network", 15000);
  REQUIRE(addr.has_value());

  int fd = connect_to_peer(*addr, 10);
  REQUIRE(fd >= 0);

  // Handshake
  auto hs_frame = build_handshake_frame();
  REQUIRE(write_exact(fd, hs_frame.data(), hs_frame.size()));

  auto resp_frame = read_frame(fd, 15);
  REQUIRE(resp_frame.has_value());
  auto &[resp_header, resp_payload] = *resp_frame;
  REQUIRE(resp_header.command == 1001);
  REQUIRE(resp_header.flags == kLevinResponse);

  auto hs_resp = Message::deserialize(resp_payload, MessageType::Handshake, false);
  REQUIRE(hs_resp.has_value());
  REQUIRE(std::holds_alternative<HandshakeResponse>(hs_resp->payload));
  const auto &peer_data = std::get<HandshakeResponse>(hs_resp->payload);
  std::cout << "Peer height: " << peer_data.sync_data.current_height << std::endl;

  // Respond to peer's ChainRequest
  auto peer_req = read_frame(fd, 30);
  REQUIRE(peer_req.has_value());
  auto &[preq_header, preq_payload] = *peer_req;

  if (preq_header.command == 2006)
  {
    auto preq_msg = Message::deserialize(preq_payload, MessageType::ChainRequest, true);
    if (preq_msg && std::holds_alternative<ChainRequestData>(preq_msg->payload))
    {
      ChainResponseData chain_resp;
      chain_resp.start_height = 0;
      chain_resp.total_height = 1;
      crypto::Hash gen_hash{};
      std::memcpy(gen_hash.data(), genesis_hash, 32);
      chain_resp.block_ids.push_back(gen_hash);
      Message resp_msg{MessageType::ChainResponse, chain_resp};
      send_message(fd, resp_msg, false);
    }
  }

  // Send our ChainRequest
  {
    ChainRequestData cr;
    crypto::Hash gen_hash{};
    std::memcpy(gen_hash.data(), genesis_hash, 32);
    cr.block_ids.push_back(gen_hash);
    Message cr_msg{MessageType::ChainRequest, cr};
    send_message(fd, cr_msg, false);
  }

  // Read messages until ChainResponse
  bool got_chain_response = false;
  ChainResponseData chain_data;

  for (int attempt = 0; attempt < 10 && !got_chain_response; ++attempt)
  {
    auto frame = read_frame(fd, 30);
    if (!frame)
      break;

    auto &[hdr, payload] = *frame;
    if (hdr.command == 2007)
    {
      auto msg = Message::deserialize(payload, MessageType::ChainResponse, false);
      if (msg && std::holds_alternative<ChainResponseData>(msg->payload))
      {
        chain_data = std::get<ChainResponseData>(msg->payload);
        got_chain_response = true;
      }
    }
    else if (hdr.command == 1002)
    {
      auto msg = Message::deserialize(payload, MessageType::TimedSync, true);
      if (msg && std::holds_alternative<TimedSyncRequest>(msg->payload))
      {
        TimedSyncResponse ts_resp;
        ts_resp.local_time = static_cast<uint64_t>(time(nullptr));
        ts_resp.sync_data.current_height = 0;
        send_message(fd, Message{MessageType::TimedSync, ts_resp}, false);
      }
    }
  }

  REQUIRE(got_chain_response);
  REQUIRE(chain_data.block_ids.size() > 0);

  // Request blocks
  {
    GetObjectsRequest go;
    size_t to_request = std::min(chain_data.block_ids.size(), size_t(5));
    for (size_t i = 0; i < to_request; ++i)
      go.blocks.push_back(chain_data.block_ids[i]);
    send_message(fd, Message{MessageType::GetObjects, go}, false);
    std::cout << "Requested " << to_request << " blocks" << std::endl;
  }

  // Read messages until ObjectsResponse
  bool got_objects = false;
  ObjectsResponseData obj_data;
  int stored = 0;

  for (int attempt = 0; attempt < 30 && !got_objects; ++attempt)
  {
    auto frame = read_frame(fd, 60);
    if (!frame)
      break;

    auto &[hdr, payload] = *frame;
    if (hdr.command == 2004)
    {
      auto msg = Message::deserialize(payload, MessageType::ObjectsResponse, true);
      if (msg && std::holds_alternative<ObjectsResponseData>(msg->payload))
      {
        obj_data = std::get<ObjectsResponseData>(msg->payload);
        got_objects = true;
      }
    }
    else if (hdr.command == 2006)
    {
      ChainResponseData cr;
      cr.start_height = 0;
      cr.total_height = stored > 0 ? static_cast<uint32_t>(stored) : 1;
      if (stored > 0)
      {
        auto txn = db.begin_read_txn();
        for (uint32_t h = 0; h < static_cast<uint32_t>(stored) && cr.block_ids.size() < 500; ++h)
        {
          auto hash = block_store.get_hash_at_height(txn, h);
          if (hash)
            cr.block_ids.push_back(hash.value());
        }
      }
      else
      {
        crypto::Hash gen_hash{};
        std::memcpy(gen_hash.data(), genesis_hash, 32);
        cr.block_ids.push_back(gen_hash);
      }
      send_message(fd, Message{MessageType::ChainResponse, cr}, false);
    }
    else if (hdr.command == 2008)
    {
      ObjectsResponseData resp;
      resp.current_height = stored > 0 ? static_cast<uint32_t>(stored - 1) : 0;
      send_message(fd, Message{MessageType::ObjectsResponse, resp}, false);
    }
    else if (hdr.command == 1002)
    {
      auto msg = Message::deserialize(payload, MessageType::TimedSync, true);
      if (msg && std::holds_alternative<TimedSyncRequest>(msg->payload))
      {
        TimedSyncResponse ts;
        ts.local_time = static_cast<uint64_t>(time(nullptr));
        ts.sync_data.current_height = stored > 0 ? static_cast<uint32_t>(stored - 1) : 0;
        send_message(fd, Message{MessageType::TimedSync, ts}, false);
      }
    }
  }

  REQUIRE(got_objects);
  REQUIRE(obj_data.blocks.size() > 0);

  // Store blocks
  for (const auto &entry : obj_data.blocks)
  {
    auto block_bytes = std::span<const uint8_t>(
        reinterpret_cast<const uint8_t *>(entry.block.data()),
        entry.block.size());

    try
    {
      cn::Block block = serialization::from_raw_binary<cn::Block>(block_bytes);
      auto hash = crypto::cn_fast_hash(block_bytes);

      uint32_t height = 0;
      if (!block.base_transaction.inputs.empty() &&
          std::holds_alternative<cn::BaseInput>(block.base_transaction.inputs[0]))
        height = std::get<cn::BaseInput>(block.base_transaction.inputs[0]).block_index;

      std::cout << "  Block " << height << " hash=" << hash.to_hex().substr(0, 16) << "..." << std::endl;

      storage::BlockHeaderRecord header;
      header.major_version = block.major_version;
      header.minor_version = block.minor_version;
      header.timestamp = block.timestamp;
      header.previous_block_hash = block.previous_block_hash;
      header.nonce = block.nonce;
      header.height = height;

      auto txn = db.begin_write_txn();
      if (block_store.push_block(txn, height, hash, block_bytes, header).is_ok())
      {
        txn.commit();
        stored++;
      }
    }
    catch (const std::exception &e)
    {
      std::cerr << "  Block failed: " << e.what() << std::endl;
    }
  }

  std::cout << "Stored " << stored << " blocks" << std::endl;
  REQUIRE(stored > 0);

  {
    auto txn = db.begin_read_txn();
    auto top = block_store.top_height(txn);
    std::cout << "Database height: " << top << std::endl;
    REQUIRE(top >= static_cast<uint32_t>(stored - 1));
  }

  close(fd);
}