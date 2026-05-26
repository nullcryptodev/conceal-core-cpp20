#include <catch2/catch_test_macros.hpp>
#include <p2p/message.h>
#include <p2p/framing.h>
#include <cstring>

using namespace p2p;
using namespace crypto;

// Helpers
static auto make_hash(uint8_t seed) -> Hash
{
  Hash h{};
  std::memset(h.data(), seed, sizeof(Hash));
  return h;
}

static auto make_node_data(uint64_t peer_id, uint16_t port) -> NodeData
{
  return NodeData::make(peer_id, port, false);
}

static auto make_peer_entry(uint32_t ip_last_octet, uint16_t port, uint64_t peer_id) -> PeerEntry
{
  PeerEntry pe{};
  pe.address.ip = 0xC0A80000 | ip_last_octet;
  pe.address.port = port;
  pe.peer_id = peer_id;
  pe.last_seen = 1700000000ULL;
  return pe;
}

// Full handshake exchange
TEST_CASE("Full handshake exchange initiator to responder", "[p2p][handshake]")
{
  // Initiator builds HandshakeRequest
  HandshakeRequest init_req{};
  init_req.node_data = make_node_data(0xAAAABBBBCCCCDDDD, 16000);
  init_req.sync_data.current_height = 100000;
  init_req.sync_data.top_block_hash = make_hash(0xE0);

  Message init_msg;
  init_msg.type = MessageType::Handshake;
  init_msg.payload = init_req;

  auto init_payload = init_msg.serialize();
  auto init_frame = encode_frame(
      static_cast<uint32_t>(MessageType::Handshake),
      init_payload,
      false,
      kLevinOk);

  // Responder decodes
  auto [init_header, init_offset] = decode_frame_header(init_frame).value();
  REQUIRE(init_header.command == 1001);
  REQUIRE(init_header.flags == kLevinRequest);

  auto init_span = std::span<const uint8_t>(init_frame).subspan(init_offset);
  auto init_deserialized = Message::deserialize(init_span, MessageType::Handshake, true);
  REQUIRE(init_deserialized.has_value());
  REQUIRE(std::holds_alternative<HandshakeRequest>(init_deserialized->payload));

  const auto &received_req = std::get<HandshakeRequest>(init_deserialized->payload);
  REQUIRE(received_req.node_data.peer_id == 0xAAAABBBBCCCCDDDD);
  REQUIRE(received_req.sync_data.current_height == 100000);

  // Responder builds HandshakeResponse
  HandshakeResponse resp{};
  resp.node_data = make_node_data(0x1111222233334444, 16001);
  resp.sync_data.current_height = 105000;
  resp.sync_data.top_block_hash = make_hash(0xF0);
  resp.peer_list.push_back(make_peer_entry(1, 8000, 0xA001));
  resp.peer_list.push_back(make_peer_entry(2, 8001, 0xA002));
  resp.peer_list.push_back(make_peer_entry(3, 8002, 0xA003));

  Message resp_msg;
  resp_msg.type = MessageType::Handshake;
  resp_msg.payload = resp;

  auto resp_payload = resp_msg.serialize();
  auto resp_frame = encode_frame(
      static_cast<uint32_t>(MessageType::Handshake),
      resp_payload,
      true,
      kLevinOk);

  // Initiator receives response
  auto [resp_header, resp_offset] = decode_frame_header(resp_frame).value();
  REQUIRE(resp_header.command == 1001);
  REQUIRE(resp_header.flags == kLevinResponse);

  auto resp_span = std::span<const uint8_t>(resp_frame).subspan(resp_offset);
  auto resp_deserialized = Message::deserialize(resp_span, MessageType::Handshake, false);
  REQUIRE(resp_deserialized.has_value());
  REQUIRE(std::holds_alternative<HandshakeResponse>(resp_deserialized->payload));

  const auto &received_resp = std::get<HandshakeResponse>(resp_deserialized->payload);
  REQUIRE(received_resp.node_data.peer_id == 0x1111222233334444);
  REQUIRE(received_resp.sync_data.current_height == 105000);
  REQUIRE(received_resp.peer_list.size() == 3);
  REQUIRE(received_resp.peer_list[0].peer_id == 0xA001);
  REQUIRE(received_resp.peer_list[1].peer_id == 0xA002);
  REQUIRE(received_resp.peer_list[2].peer_id == 0xA003);
}

// Empty peer list
TEST_CASE("Handshake with empty peer list", "[p2p][handshake]")
{
  HandshakeResponse resp{};
  resp.node_data = make_node_data(0x1, 10000);
  resp.sync_data.current_height = 5000;
  resp.sync_data.top_block_hash = make_hash(0xAA);

  Message msg;
  msg.type = MessageType::Handshake;
  msg.payload = resp;

  auto payload = msg.serialize();
  auto frame = encode_frame(1001, payload, true, kLevinOk);

  auto [header, offset] = decode_frame_header(frame).value();
  auto deserialized = Message::deserialize(
      std::span<const uint8_t>(frame).subspan(offset),
      MessageType::Handshake, false);

  REQUIRE(deserialized.has_value());
  const auto &result = std::get<HandshakeResponse>(deserialized->payload);
  REQUIRE(result.peer_list.empty());
}

// Large peer list
TEST_CASE("Handshake with large peer list", "[p2p][handshake]")
{
  HandshakeResponse resp{};
  resp.node_data = make_node_data(0x1, 10000);
  resp.sync_data.current_height = 100;
  resp.sync_data.top_block_hash = make_hash(0xBB);

  for (uint32_t i = 0; i < 250; ++i)
  {
    resp.peer_list.push_back(make_peer_entry(
        static_cast<uint8_t>(i & 0xFF),
        static_cast<uint16_t>(8000 + i),
        0xB000000000000000ULL + i));
  }

  Message msg;
  msg.type = MessageType::Handshake;
  msg.payload = resp;

  auto payload = msg.serialize();
  auto frame = encode_frame(1001, payload, true, kLevinOk);

  auto [header, offset] = decode_frame_header(frame).value();
  auto deserialized = Message::deserialize(
      std::span<const uint8_t>(frame).subspan(offset),
      MessageType::Handshake, false);

  REQUIRE(deserialized.has_value());
  const auto &result = std::get<HandshakeResponse>(deserialized->payload);
  REQUIRE(result.peer_list.size() == 250);
  REQUIRE(result.peer_list[0].address.port == 8000);
  REQUIRE(result.peer_list[249].peer_id == 0xB0000000000000F9ULL);
}

// Frame + message integration
TEST_CASE("Frame and message integration", "[p2p][handshake]")
{
  HandshakeRequest req{};
  req.node_data = make_node_data(0xCAFE, 12345);
  req.sync_data.current_height = 77777;
  req.sync_data.top_block_hash = make_hash(0x99);

  Message msg;
  msg.type = MessageType::Handshake;
  msg.payload = req;

  auto payload = msg.serialize();
  auto frame = encode_frame(1001, payload, false, kLevinOk);

  auto decoded = decode_frame_header(frame);
  REQUIRE(decoded.has_value());
  auto [header, offset] = decoded.value();

  auto extracted_payload = std::span<const uint8_t>(frame).subspan(offset);
  auto deserialized = Message::deserialize(extracted_payload, MessageType::Handshake, true);

  REQUIRE(deserialized.has_value());
  REQUIRE(std::holds_alternative<HandshakeRequest>(deserialized->payload));

  const auto &result = std::get<HandshakeRequest>(deserialized->payload);
  REQUIRE(result.node_data.peer_id == 0xCAFE);
  REQUIRE(result.node_data.port == 12345);
  REQUIRE(result.sync_data.current_height == 77777);
  REQUIRE(result.sync_data.top_block_hash == make_hash(0x99));
}

// Response parsed as request
TEST_CASE("HandshakeResponse parsed as request still reads prefix", "[p2p][handshake]")
{
  HandshakeResponse resp{};
  resp.node_data = make_node_data(0xABCD, 16000);
  resp.sync_data.current_height = 42;
  resp.sync_data.top_block_hash = make_hash(0xCC);
  resp.peer_list.push_back(make_peer_entry(10, 9000, 0xDEAD));

  Message msg;
  msg.type = MessageType::Handshake;
  msg.payload = resp;

  auto payload = msg.serialize();

  // Parse as request — will get HandshakeRequest (prefix of response)
  auto deserialized = Message::deserialize(payload, MessageType::Handshake, true);
  REQUIRE(deserialized.has_value());
  REQUIRE(std::holds_alternative<HandshakeRequest>(deserialized->payload));

  const auto &req = std::get<HandshakeRequest>(deserialized->payload);
  REQUIRE(req.node_data.peer_id == 0xABCD);
  REQUIRE(req.sync_data.current_height == 42);
}