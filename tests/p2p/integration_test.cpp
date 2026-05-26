#include <catch2/catch_test_macros.hpp>
#include <p2p/message.h>
#include <p2p/framing.h>
#include <p2p/node.h>
#include <crypto/types.h>
#include <common/result.h>
#include <thread>
#include <chrono>
#include <atomic>
#include <mutex>
#include <condition_variable>
#include <vector>

using namespace p2p;
using namespace crypto;

// Helpers
static auto make_hash(uint8_t seed) -> Hash
{
  Hash h{};
  std::memset(h.data(), seed, sizeof(Hash));
  return h;
}

// Simulated peer: takes raw bytes, returns raw bytes
struct SimulatedPeer
{
  std::vector<uint8_t> received_frame;
  std::vector<uint8_t> response_frame;
  std::atomic<bool> received{false};
  std::mutex mtx;
  std::condition_variable cv;

  void feed(const std::vector<uint8_t> &frame)
  {
    std::lock_guard lock(mtx);
    received_frame = frame;
    received = true;
    cv.notify_one();
  }

  auto wait_for_message(std::chrono::seconds timeout) -> bool
  {
    std::unique_lock lock(mtx);
    return cv.wait_for(lock, timeout, [this]
                       { return received.load(); });
  }

  void set_response(const std::vector<uint8_t> &frame)
  {
    response_frame = frame;
  }
};

// Run a message through framing + message serialization
TEST_CASE("Integration: HandshakeRequest framed and parsed correctly", "[integration]")
{
  // Build a HandshakeRequest exactly as a real node would
  HandshakeRequest req{};
  req.node_data = NodeData::make(0x1234567890ABCDEF, 16000, false);
  req.sync_data.current_height = 50000;
  req.sync_data.top_block_hash = make_hash(0xAB);

  Message msg;
  msg.type = MessageType::Handshake;
  msg.payload = req;

  auto payload = msg.serialize();
  auto frame = encode_frame(1001, payload, false, kLevinOk);

  // Decode frame header
  auto decoded = decode_frame_header(frame);
  REQUIRE(decoded.has_value());
  auto [header, offset] = decoded.value();

  REQUIRE(header.command == 1001);
  REQUIRE(header.flags == kLevinRequest);
  REQUIRE(header.payload_size == payload.size());

  // Extract and deserialize as request
  auto frame_payload = std::span<const uint8_t>(frame).subspan(offset);
  auto deserialized = Message::deserialize(frame_payload, MessageType::Handshake, true);
  REQUIRE(deserialized.has_value());
  REQUIRE(std::holds_alternative<HandshakeRequest>(deserialized->payload));

  const auto &result = std::get<HandshakeRequest>(deserialized->payload);
  REQUIRE(result.node_data.peer_id == 0x1234567890ABCDEF);
  REQUIRE(result.node_data.port == 16000);
  REQUIRE(result.sync_data.current_height == 50000);
  REQUIRE(result.sync_data.top_block_hash == make_hash(0xAB));
}

TEST_CASE("Integration: HandshakeResponse framed and parsed with is_request=false", "[integration]")
{
  // Build HandshakeResponse with peer list
  HandshakeResponse resp{};
  resp.node_data = NodeData::make(0xAAAABBBBCCCCDDDD, 16001, false);
  resp.sync_data.current_height = 100000;
  resp.sync_data.top_block_hash = make_hash(0xCD);

  PeerEntry pe{};
  pe.address.ip = 0x0A000001;
  pe.address.port = 9000;
  pe.peer_id = 0xBEEF;
  pe.last_seen = 1700000000ULL;
  resp.peer_list.push_back(pe);

  Message msg;
  msg.type = MessageType::Handshake;
  msg.payload = resp;

  auto payload = msg.serialize();
  auto frame = encode_frame(1001, payload, true, kLevinOk); // is_response=true

  // Decode
  auto decoded = decode_frame_header(frame);
  REQUIRE(decoded.has_value());
  auto [header, offset] = decoded.value();

  REQUIRE(header.command == 1001);
  REQUIRE(header.flags == kLevinResponse); // Response flag

  // Deserialize with is_request=false
  auto frame_payload = std::span<const uint8_t>(frame).subspan(offset);
  auto deserialized = Message::deserialize(frame_payload, MessageType::Handshake, false);
  REQUIRE(deserialized.has_value());
  REQUIRE(std::holds_alternative<HandshakeResponse>(deserialized->payload));

  const auto &result = std::get<HandshakeResponse>(deserialized->payload);
  REQUIRE(result.node_data.peer_id == 0xAAAABBBBCCCCDDDD);
  REQUIRE(result.peer_list.size() == 1);
  REQUIRE(result.peer_list[0].peer_id == 0xBEEF);
}

TEST_CASE("Integration: Response parsed as request still reads prefix", "[integration]")
{
  // Regression test: if someone passes is_request=true on a response frame,
  // it should parse the common prefix without crashing.
  HandshakeResponse resp{};
  resp.node_data = NodeData::make(0xDEAD, 12345, false);
  resp.sync_data.current_height = 42;
  resp.sync_data.top_block_hash = make_hash(0x99);

  PeerEntry pe{};
  pe.address.ip = 0xC0A80001;
  pe.address.port = 8080;
  pe.peer_id = 0xF00D;
  pe.last_seen = 1700000000ULL;
  resp.peer_list.push_back(pe);

  Message msg;
  msg.type = MessageType::Handshake;
  msg.payload = resp;

  auto payload = msg.serialize();
  auto frame = encode_frame(1001, payload, true, kLevinOk);

  auto decoded = decode_frame_header(frame);
  REQUIRE(decoded.has_value());
  auto [header, offset] = decoded.value();

  // Deliberately parse as request
  auto frame_payload = std::span<const uint8_t>(frame).subspan(offset);
  auto deserialized = Message::deserialize(frame_payload, MessageType::Handshake, true);
  REQUIRE(deserialized.has_value());
  REQUIRE(std::holds_alternative<HandshakeRequest>(deserialized->payload));

  const auto &result = std::get<HandshakeRequest>(deserialized->payload);
  REQUIRE(result.node_data.peer_id == 0xDEAD);
  REQUIRE(result.sync_data.current_height == 42);
}

TEST_CASE("Integration: Full sync sequence with correct request/response flags", "[integration]")
{
  // Phase 1: Build handshake request (is_request=true)
  HandshakeRequest hs_req{};
  hs_req.node_data = NodeData::make(0x1111, 15000, false);
  hs_req.sync_data.current_height = 0;
  hs_req.sync_data.top_block_hash = make_hash(0x00);

  Message hs_msg;
  hs_msg.type = MessageType::Handshake;
  hs_msg.payload = hs_req;

  auto hs_payload = hs_msg.serialize();
  auto hs_frame = encode_frame(1001, hs_payload, false, kLevinOk);

  auto [hs_header, hs_off] = decode_frame_header(hs_frame).value();
  REQUIRE(hs_header.flags == kLevinRequest);
  auto hs_parsed = Message::deserialize(
      std::span<const uint8_t>(hs_frame).subspan(hs_off), MessageType::Handshake, true);
  REQUIRE(hs_parsed.has_value());

  // Phase 2: Build handshake response (is_request=false)
  HandshakeResponse hs_resp{};
  hs_resp.node_data = NodeData::make(0x2222, 15001, false);
  hs_resp.sync_data.current_height = 1000;
  hs_resp.sync_data.top_block_hash = make_hash(0xFF);

  Message hs_resp_msg;
  hs_resp_msg.type = MessageType::Handshake;
  hs_resp_msg.payload = hs_resp;

  auto hs_resp_payload = hs_resp_msg.serialize();
  auto hs_resp_frame = encode_frame(1001, hs_resp_payload, true, kLevinOk);

  auto [hs_resp_header, hs_resp_off] = decode_frame_header(hs_resp_frame).value();
  REQUIRE(hs_resp_header.flags == kLevinResponse);
  auto hs_resp_parsed = Message::deserialize(
      std::span<const uint8_t>(hs_resp_frame).subspan(hs_resp_off), MessageType::Handshake, false);
  REQUIRE(hs_resp_parsed.has_value());
  REQUIRE(std::holds_alternative<HandshakeResponse>(hs_resp_parsed->payload));

  // Phase 3: ChainRequest (is_request=true)
  ChainRequestData cr{};
  cr.block_ids.push_back(make_hash(0x00));
  cr.block_ids.push_back(make_hash(0x01));

  Message cr_msg;
  cr_msg.type = MessageType::ChainRequest;
  cr_msg.payload = cr;

  auto cr_payload = cr_msg.serialize();
  auto cr_frame = encode_frame(2006, cr_payload, false, kLevinOk);

  auto [cr_header, cr_off] = decode_frame_header(cr_frame).value();
  REQUIRE(cr_header.flags == kLevinRequest);
  auto cr_parsed = Message::deserialize(
      std::span<const uint8_t>(cr_frame).subspan(cr_off), MessageType::ChainRequest, true);
  REQUIRE(cr_parsed.has_value());

  // Phase 4: ChainResponse (is_request=false)
  ChainResponseData ch_resp{};
  ch_resp.start_height = 0;
  ch_resp.total_height = 1000;
  ch_resp.block_ids.push_back(make_hash(0x00));
  ch_resp.block_ids.push_back(make_hash(0x01));
  ch_resp.block_ids.push_back(make_hash(0x02));

  Message ch_msg;
  ch_msg.type = MessageType::ChainResponse;
  ch_msg.payload = ch_resp;

  auto ch_payload = ch_msg.serialize();
  auto ch_frame = encode_frame(2007, ch_payload, true, kLevinOk);

  auto [ch_header, ch_off] = decode_frame_header(ch_frame).value();
  REQUIRE(ch_header.flags == kLevinResponse);
  auto ch_parsed = Message::deserialize(
      std::span<const uint8_t>(ch_frame).subspan(ch_off), MessageType::ChainResponse, false);
  REQUIRE(ch_parsed.has_value());
  REQUIRE(std::holds_alternative<ChainResponseData>(ch_parsed->payload));

  // Phase 5: GetObjects (is_request=true)
  GetObjectsRequest go{};
  go.blocks.push_back(make_hash(0x01));
  go.blocks.push_back(make_hash(0x02));

  Message go_msg;
  go_msg.type = MessageType::GetObjects;
  go_msg.payload = go;

  auto go_payload = go_msg.serialize();
  auto go_frame = encode_frame(2003, go_payload, false, kLevinOk);

  auto [go_header, go_off] = decode_frame_header(go_frame).value();
  REQUIRE(go_header.flags == kLevinRequest);
  auto go_parsed = Message::deserialize(
      std::span<const uint8_t>(go_frame).subspan(go_off), MessageType::GetObjects, true);
  REQUIRE(go_parsed.has_value());

  // Phase 6: ObjectsResponse (is_request=false)
  ObjectsResponseData or_data{};
  BlockCompleteEntry b1{};
  b1.block = std::string(500, 'B');
  or_data.blocks.push_back(b1);
  or_data.current_height = 1000;

  Message or_msg;
  or_msg.type = MessageType::ObjectsResponse;
  or_msg.payload = or_data;

  auto or_payload = or_msg.serialize();
  auto or_frame = encode_frame(2004, or_payload, true, kLevinOk);

  auto [or_header, or_off] = decode_frame_header(or_frame).value();
  REQUIRE(or_header.flags == kLevinResponse);
  auto or_parsed = Message::deserialize(
      std::span<const uint8_t>(or_frame).subspan(or_off), MessageType::ObjectsResponse, false);
  REQUIRE(or_parsed.has_value());
  REQUIRE(std::holds_alternative<ObjectsResponseData>(or_parsed->payload));
  REQUIRE(std::get<ObjectsResponseData>(or_parsed->payload).blocks.size() == 1);
  REQUIRE(std::get<ObjectsResponseData>(or_parsed->payload).current_height == 1000);
}

TEST_CASE("Integration: TimedSync response parsed correctly with is_request=false", "[integration]")
{
  TimedSyncResponse original{};
  original.local_time = 1700100000ULL;
  original.sync_data.current_height = 75000;
  original.sync_data.top_block_hash = make_hash(0xEE);

  PeerEntry pe{};
  pe.address.ip = 0x0A000005;
  pe.address.port = 9999;
  pe.peer_id = 0xCAFE;
  pe.last_seen = 1700000000ULL;
  original.peer_list.push_back(pe);

  Message msg;
  msg.type = MessageType::TimedSync;
  msg.payload = original;

  auto payload = msg.serialize();
  auto frame = encode_frame(1002, payload, true, kLevinOk); // is_response=true

  auto decoded = decode_frame_header(frame);
  REQUIRE(decoded.has_value());
  auto [header, offset] = decoded.value();

  REQUIRE(header.flags == kLevinResponse);

  auto frame_payload = std::span<const uint8_t>(frame).subspan(offset);
  auto deserialized = Message::deserialize(frame_payload, MessageType::TimedSync, false);
  REQUIRE(deserialized.has_value());
  REQUIRE(std::holds_alternative<TimedSyncResponse>(deserialized->payload));

  const auto &result = std::get<TimedSyncResponse>(deserialized->payload);
  REQUIRE(result.local_time == 1700100000ULL);
  REQUIRE(result.sync_data.current_height == 75000);
  REQUIRE(result.peer_list.size() == 1);
  REQUIRE(result.peer_list[0].peer_id == 0xCAFE);
}

TEST_CASE("Integration: Mismatched flags on ambiguous commands", "[integration]")
{
  // Ping command: parse with is_request=true → PingRequest
  // Ping command: parse with is_request=false → PongResponse
  // Same command ID (1003), different payloads

  SECTION("PingRequest with is_request=true")
  {
    Message msg;
    msg.type = MessageType::Ping;
    msg.payload = PingRequest{};

    auto payload = msg.serialize();
    REQUIRE(payload.empty());

    auto deserialized = Message::deserialize(payload, MessageType::Ping, true);
    REQUIRE(deserialized.has_value());
    REQUIRE(std::holds_alternative<PingRequest>(deserialized->payload));
  }

  SECTION("PongResponse with is_request=false")
  {
    PongResponse pong{};
    pong.status = "OK";
    pong.peer_id = 0x1234;

    Message msg;
    msg.type = MessageType::Ping;
    msg.payload = pong;

    auto payload = msg.serialize();
    auto deserialized = Message::deserialize(payload, MessageType::Ping, false);
    REQUIRE(deserialized.has_value());
    REQUIRE(std::holds_alternative<PongResponse>(deserialized->payload));

    const auto &result = std::get<PongResponse>(deserialized->payload);
    REQUIRE(result.status == "OK");
    REQUIRE(result.peer_id == 0x1234);
  }
}