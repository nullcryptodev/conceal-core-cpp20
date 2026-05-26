#include <catch2/catch_test_macros.hpp>
#include <p2p/message.h>
#include <crypto/types.h>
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

static auto make_node_data() -> NodeData
{
  NodeData nd{};
  for (int i = 0; i < 16; ++i)
    nd.network_id[i] = static_cast<uint8_t>(0xA0 + i);
  nd.protocol_version = 2;
  nd.peer_id = 0xDEADBEEFCAFE1234ULL;
  nd.local_time = 1700000000ULL;
  nd.port = 16000;
  return nd;
}

static auto make_sync_data() -> SyncData
{
  SyncData sd{};
  sd.current_height = 123456;
  sd.top_block_hash = make_hash(0xAB);
  return sd;
}

static auto make_peer_entry(uint8_t seed) -> PeerEntry
{
  PeerEntry pe{};
  pe.address.ip = 0x7F000001 + (static_cast<uint32_t>(seed) << 24);
  pe.address.port = static_cast<uint32_t>(10000 + seed);
  pe.peer_id = 0x1000000000000000ULL + seed;
  pe.last_seen = 1700000000ULL + seed;
  return pe;
}

static auto make_block_entry(uint8_t seed) -> BlockCompleteEntry
{
  BlockCompleteEntry entry{};
  entry.block = std::string(100, static_cast<char>('B' + seed));
  entry.transactions.push_back(std::string(50, static_cast<char>('T' + seed)));
  entry.transactions.push_back(std::string(75, static_cast<char>('U' + seed)));
  return entry;
}

// HandshakeRequest
TEST_CASE("HandshakeRequest round-trip", "[p2p][serialize]")
{
  HandshakeRequest original{};
  original.node_data = make_node_data();
  original.sync_data = make_sync_data();

  Message msg;
  msg.type = MessageType::Handshake;
  msg.payload = original;

  auto bytes = msg.serialize();

  auto deserialized = Message::deserialize(bytes, MessageType::Handshake, true);
  REQUIRE(deserialized.has_value());
  REQUIRE(deserialized->type == MessageType::Handshake);
  REQUIRE(std::holds_alternative<HandshakeRequest>(deserialized->payload));

  const auto &result = std::get<HandshakeRequest>(deserialized->payload);
  REQUIRE(result.node_data.protocol_version == original.node_data.protocol_version);
  REQUIRE(result.node_data.peer_id == original.node_data.peer_id);
  REQUIRE(result.node_data.local_time == original.node_data.local_time);
  REQUIRE(result.node_data.port == original.node_data.port);

  for (int i = 0; i < 16; ++i)
    REQUIRE(result.node_data.network_id[i] == original.node_data.network_id[i]);

  REQUIRE(result.sync_data.current_height == original.sync_data.current_height);
  REQUIRE(result.sync_data.top_block_hash == original.sync_data.top_block_hash);
}

// HandshakeResponse
TEST_CASE("HandshakeResponse round-trip", "[p2p][serialize]")
{
  SECTION("With peer list")
  {
    HandshakeResponse original{};
    original.node_data = make_node_data();
    original.sync_data = make_sync_data();
    original.peer_list.push_back(make_peer_entry(0));
    original.peer_list.push_back(make_peer_entry(1));
    original.peer_list.push_back(make_peer_entry(2));

    Message msg;
    msg.type = MessageType::Handshake;
    msg.payload = original;

    auto bytes = msg.serialize();

    auto deserialized = Message::deserialize(bytes, MessageType::Handshake, false);
    REQUIRE(deserialized.has_value());
    REQUIRE(std::holds_alternative<HandshakeResponse>(deserialized->payload));

    const auto &result = std::get<HandshakeResponse>(deserialized->payload);
    REQUIRE(result.peer_list.size() == 3);
    REQUIRE(result.peer_list[0].address.ip == original.peer_list[0].address.ip);
    REQUIRE(result.peer_list[0].address.port == original.peer_list[0].address.port);
    REQUIRE(result.peer_list[0].peer_id == original.peer_list[0].peer_id);
    REQUIRE(result.peer_list[2].peer_id == original.peer_list[2].peer_id);
  }

  SECTION("Empty peer list")
  {
    HandshakeResponse original{};
    original.node_data = make_node_data();
    original.sync_data = make_sync_data();

    Message msg;
    msg.type = MessageType::Handshake;
    msg.payload = original;

    auto bytes = msg.serialize();

    auto deserialized = Message::deserialize(bytes, MessageType::Handshake, false);
    REQUIRE(deserialized.has_value());
    REQUIRE(std::holds_alternative<HandshakeResponse>(deserialized->payload));
    REQUIRE(std::get<HandshakeResponse>(deserialized->payload).peer_list.empty());
  }

  SECTION("Parse response as request still succeeds (prefix)")
  {
    HandshakeResponse original{};
    original.node_data = make_node_data();
    original.sync_data = make_sync_data();
    original.peer_list.push_back(make_peer_entry(0));

    Message msg;
    msg.type = MessageType::Handshake;
    msg.payload = original;

    auto bytes = msg.serialize();

    // Parsing as request — reads node_data + sync_data, ignores trailing peer bytes
    auto deserialized = Message::deserialize(bytes, MessageType::Handshake, true);
    REQUIRE(deserialized.has_value());
    REQUIRE(std::holds_alternative<HandshakeRequest>(deserialized->payload));

    const auto &req = std::get<HandshakeRequest>(deserialized->payload);
    REQUIRE(req.node_data.peer_id == original.node_data.peer_id);
    REQUIRE(req.sync_data.current_height == original.sync_data.current_height);
  }
}

// TimedSync
TEST_CASE("TimedSync round-trip", "[p2p][serialize]")
{
  SECTION("Request")
  {
    TimedSyncRequest original{};
    original.sync_data = make_sync_data();

    Message msg;
    msg.type = MessageType::TimedSync;
    msg.payload = original;

    auto bytes = msg.serialize();

    auto deserialized = Message::deserialize(bytes, MessageType::TimedSync, true);
    REQUIRE(deserialized.has_value());
    REQUIRE(std::holds_alternative<TimedSyncRequest>(deserialized->payload));

    const auto &result = std::get<TimedSyncRequest>(deserialized->payload);
    REQUIRE(result.sync_data.current_height == original.sync_data.current_height);
    REQUIRE(result.sync_data.top_block_hash == original.sync_data.top_block_hash);
  }

  SECTION("Response")
  {
    TimedSyncResponse original{};
    original.local_time = 1700001234ULL;
    original.sync_data = make_sync_data();
    original.peer_list.push_back(make_peer_entry(5));

    Message msg;
    msg.type = MessageType::TimedSync;
    msg.payload = original;

    auto bytes = msg.serialize();

    auto deserialized = Message::deserialize(bytes, MessageType::TimedSync, false);
    REQUIRE(deserialized.has_value());
    REQUIRE(std::holds_alternative<TimedSyncResponse>(deserialized->payload));

    const auto &result = std::get<TimedSyncResponse>(deserialized->payload);
    REQUIRE(result.local_time == original.local_time);
    REQUIRE(result.sync_data.current_height == original.sync_data.current_height);
    REQUIRE(result.peer_list.size() == 1);
  }
}

// Ping / Pong
TEST_CASE("Ping/Pong round-trip", "[p2p][serialize]")
{
  SECTION("Ping request is empty")
  {
    Message msg;
    msg.type = MessageType::Ping;
    msg.payload = PingRequest{};

    auto bytes = msg.serialize();
    REQUIRE(bytes.empty());

    auto deserialized = Message::deserialize(bytes, MessageType::Ping, true);
    REQUIRE(deserialized.has_value());
    REQUIRE(std::holds_alternative<PingRequest>(deserialized->payload));
  }

  SECTION("Pong response")
  {
    PongResponse original{};
    original.status = "OK";
    original.peer_id = 0x1234567890ABCDEFULL;

    Message msg;
    msg.type = MessageType::Ping;
    msg.payload = original;

    auto bytes = msg.serialize();

    auto deserialized = Message::deserialize(bytes, MessageType::Ping, false);
    REQUIRE(deserialized.has_value());
    REQUIRE(std::holds_alternative<PongResponse>(deserialized->payload));

    const auto &result = std::get<PongResponse>(deserialized->payload);
    REQUIRE(result.status == "OK");
    REQUIRE(result.peer_id == 0x1234567890ABCDEFULL);
  }
}

// NewBlock
TEST_CASE("NewBlock round-trip", "[p2p][serialize]")
{
  NewBlockRequest original{};
  original.block = make_block_entry(0);
  original.current_height = 50000;
  original.hop = 3;

  Message msg;
  msg.type = MessageType::NewBlock;
  msg.payload = original;

  auto bytes = msg.serialize();

  auto deserialized = Message::deserialize(bytes, MessageType::NewBlock);
  REQUIRE(deserialized.has_value());
  REQUIRE(std::holds_alternative<NewBlockRequest>(deserialized->payload));

  const auto &result = std::get<NewBlockRequest>(deserialized->payload);
  REQUIRE(result.block.block == original.block.block);
  REQUIRE(result.block.transactions.size() == 2);
  REQUIRE(result.block.transactions[0] == original.block.transactions[0]);
  REQUIRE(result.block.transactions[1] == original.block.transactions[1]);
  REQUIRE(result.current_height == 50000);
  REQUIRE(result.hop == 3);
}

// NewTransaction
TEST_CASE("NewTransaction round-trip", "[p2p][serialize]")
{
  SECTION("Multiple transactions")
  {
    NewTransactionRequest original{};
    original.transactions.push_back(std::string(200, 'X'));
    original.transactions.push_back(std::string(150, 'Y'));
    original.transactions.push_back(std::string(100, 'Z'));

    Message msg;
    msg.type = MessageType::NewTransaction;
    msg.payload = original;

    auto bytes = msg.serialize();

    auto deserialized = Message::deserialize(bytes, MessageType::NewTransaction);
    REQUIRE(deserialized.has_value());
    REQUIRE(std::holds_alternative<NewTransactionRequest>(deserialized->payload));

    const auto &result = std::get<NewTransactionRequest>(deserialized->payload);
    REQUIRE(result.transactions.size() == 3);
    REQUIRE(result.transactions[0] == original.transactions[0]);
    REQUIRE(result.transactions[1] == original.transactions[1]);
    REQUIRE(result.transactions[2] == original.transactions[2]);
  }

  SECTION("Empty transaction list")
  {
    NewTransactionRequest original{};

    Message msg;
    msg.type = MessageType::NewTransaction;
    msg.payload = original;

    auto bytes = msg.serialize();

    auto deserialized = Message::deserialize(bytes, MessageType::NewTransaction);
    REQUIRE(deserialized.has_value());
    REQUIRE(std::get<NewTransactionRequest>(deserialized->payload).transactions.empty());
  }
}

// GetObjects
TEST_CASE("GetObjects round-trip", "[p2p][serialize]")
{
  SECTION("With blocks and transactions")
  {
    GetObjectsRequest original{};
    original.transactions.push_back(make_hash(0x10));
    original.transactions.push_back(make_hash(0x20));
    original.blocks.push_back(make_hash(0x30));
    original.blocks.push_back(make_hash(0x40));
    original.blocks.push_back(make_hash(0x50));

    Message msg;
    msg.type = MessageType::GetObjects;
    msg.payload = original;

    auto bytes = msg.serialize();

    auto deserialized = Message::deserialize(bytes, MessageType::GetObjects);
    REQUIRE(deserialized.has_value());
    REQUIRE(std::holds_alternative<GetObjectsRequest>(deserialized->payload));

    const auto &result = std::get<GetObjectsRequest>(deserialized->payload);
    REQUIRE(result.transactions.size() == 2);
    REQUIRE(result.blocks.size() == 3);
    REQUIRE(result.transactions[0] == make_hash(0x10));
    REQUIRE(result.blocks[2] == make_hash(0x50));
  }

  SECTION("Empty")
  {
    GetObjectsRequest original{};

    Message msg;
    msg.type = MessageType::GetObjects;
    msg.payload = original;

    auto bytes = msg.serialize();

    auto deserialized = Message::deserialize(bytes, MessageType::GetObjects);
    REQUIRE(deserialized.has_value());

    const auto &result = std::get<GetObjectsRequest>(deserialized->payload);
    REQUIRE(result.transactions.empty());
    REQUIRE(result.blocks.empty());
  }
}

// ObjectsResponse
TEST_CASE("ObjectsResponse round-trip", "[p2p][serialize]")
{
  SECTION("With all fields populated")
  {
    ObjectsResponseData original{};
    original.transactions.push_back(std::string(80, 'A'));
    original.transactions.push_back(std::string(90, 'B'));
    original.blocks.push_back(make_block_entry(0));
    original.blocks.push_back(make_block_entry(1));
    original.missed_ids.push_back(make_hash(0xAA));
    original.missed_ids.push_back(make_hash(0xBB));
    original.current_height = 75000;

    Message msg;
    msg.type = MessageType::ObjectsResponse;
    msg.payload = original;

    auto bytes = msg.serialize();

    auto deserialized = Message::deserialize(bytes, MessageType::ObjectsResponse);
    REQUIRE(deserialized.has_value());
    REQUIRE(std::holds_alternative<ObjectsResponseData>(deserialized->payload));

    const auto &result = std::get<ObjectsResponseData>(deserialized->payload);
    REQUIRE(result.transactions.size() == 2);
    REQUIRE(result.blocks.size() == 2);
    REQUIRE(result.missed_ids.size() == 2);
    REQUIRE(result.current_height == 75000);
    REQUIRE(result.transactions[0] == original.transactions[0]);
    REQUIRE(result.blocks[0].block == original.blocks[0].block);
    REQUIRE(result.blocks[0].transactions.size() == 2);
    REQUIRE(result.missed_ids[0] == make_hash(0xAA));
  }

  SECTION("Empty collections")
  {
    ObjectsResponseData original{};
    original.current_height = 100;

    Message msg;
    msg.type = MessageType::ObjectsResponse;
    msg.payload = original;

    auto bytes = msg.serialize();

    auto deserialized = Message::deserialize(bytes, MessageType::ObjectsResponse);
    REQUIRE(deserialized.has_value());

    const auto &result = std::get<ObjectsResponseData>(deserialized->payload);
    REQUIRE(result.transactions.empty());
    REQUIRE(result.blocks.empty());
    REQUIRE(result.missed_ids.empty());
    REQUIRE(result.current_height == 100);
  }
}

// ChainRequest / ChainResponse
TEST_CASE("Chain request/response round-trip", "[p2p][serialize]")
{
  SECTION("ChainRequest with block IDs")
  {
    ChainRequestData original{};
    original.block_ids.push_back(make_hash(0x01));
    original.block_ids.push_back(make_hash(0x02));
    original.block_ids.push_back(make_hash(0x03));
    original.block_ids.push_back(make_hash(0x04));
    original.block_ids.push_back(make_hash(0x05));

    Message msg;
    msg.type = MessageType::ChainRequest;
    msg.payload = original;

    auto bytes = msg.serialize();

    auto deserialized = Message::deserialize(bytes, MessageType::ChainRequest);
    REQUIRE(deserialized.has_value());
    REQUIRE(std::holds_alternative<ChainRequestData>(deserialized->payload));

    const auto &result = std::get<ChainRequestData>(deserialized->payload);
    REQUIRE(result.block_ids.size() == 5);
    REQUIRE(result.block_ids[0] == make_hash(0x01));
    REQUIRE(result.block_ids[4] == make_hash(0x05));
  }

  SECTION("ChainRequest empty")
  {
    ChainRequestData original{};

    Message msg;
    msg.type = MessageType::ChainRequest;
    msg.payload = original;

    auto bytes = msg.serialize();

    auto deserialized = Message::deserialize(bytes, MessageType::ChainRequest);
    REQUIRE(deserialized.has_value());
    REQUIRE(std::get<ChainRequestData>(deserialized->payload).block_ids.empty());
  }

  SECTION("ChainResponse")
  {
    ChainResponseData original{};
    original.start_height = 0;
    original.total_height = 50000;
    original.block_ids.push_back(make_hash(0x11));
    original.block_ids.push_back(make_hash(0x22));
    original.block_ids.push_back(make_hash(0x33));

    Message msg;
    msg.type = MessageType::ChainResponse;
    msg.payload = original;

    auto bytes = msg.serialize();

    auto deserialized = Message::deserialize(bytes, MessageType::ChainResponse);
    REQUIRE(deserialized.has_value());
    REQUIRE(std::holds_alternative<ChainResponseData>(deserialized->payload));

    const auto &result = std::get<ChainResponseData>(deserialized->payload);
    REQUIRE(result.start_height == 0);
    REQUIRE(result.total_height == 50000);
    REQUIRE(result.block_ids.size() == 3);
    REQUIRE(result.block_ids[0] == make_hash(0x11));
  }
}

// NewLiteBlock
TEST_CASE("NewLiteBlock round-trip", "[p2p][serialize]")
{
  NewLiteBlockRequest original{};
  original.block = std::string(300, 'L');
  original.current_height = 60000;
  original.hop = 1;

  Message msg;
  msg.type = MessageType::NewLiteBlock;
  msg.payload = original;

  auto bytes = msg.serialize();

  auto deserialized = Message::deserialize(bytes, MessageType::NewLiteBlock);
  REQUIRE(deserialized.has_value());
  REQUIRE(std::holds_alternative<NewLiteBlockRequest>(deserialized->payload));

  const auto &result = std::get<NewLiteBlockRequest>(deserialized->payload);
  REQUIRE(result.block.size() == 300);
  REQUIRE(result.current_height == 60000);
  REQUIRE(result.hop == 1);
}

// MissingTxs
TEST_CASE("MissingTxs round-trip", "[p2p][serialize]")
{
  MissingTxsRequest original{};
  original.block_hash = make_hash(0x77);
  original.current_height = 45000;
  original.missing_txs.push_back(make_hash(0x88));
  original.missing_txs.push_back(make_hash(0x99));

  Message msg;
  msg.type = MessageType::MissingTxs;
  msg.payload = original;

  auto bytes = msg.serialize();

  auto deserialized = Message::deserialize(bytes, MessageType::MissingTxs);
  REQUIRE(deserialized.has_value());
  REQUIRE(std::holds_alternative<MissingTxsRequest>(deserialized->payload));

  const auto &result = std::get<MissingTxsRequest>(deserialized->payload);
  REQUIRE(result.block_hash == make_hash(0x77));
  REQUIRE(result.current_height == 45000);
  REQUIRE(result.missing_txs.size() == 2);
  REQUIRE(result.missing_txs[0] == make_hash(0x88));
}

// CheckpointRequest / CheckpointResponse
TEST_CASE("Checkpoint round-trip", "[p2p][serialize]")
{
  SECTION("Request")
  {
    CheckpointRequestData original{};
    original.start_height = 0;
    original.end_height = 10000;
    original.tip_hash = make_hash(0xCC);

    Message msg;
    msg.type = MessageType::CheckpointRequest;
    msg.payload = original;

    auto bytes = msg.serialize();

    auto deserialized = Message::deserialize(bytes, MessageType::CheckpointRequest);
    REQUIRE(deserialized.has_value());
    REQUIRE(std::holds_alternative<CheckpointRequestData>(deserialized->payload));

    const auto &result = std::get<CheckpointRequestData>(deserialized->payload);
    REQUIRE(result.start_height == 0);
    REQUIRE(result.end_height == 10000);
    REQUIRE(result.tip_hash == make_hash(0xCC));
  }

  SECTION("Response")
  {
    CheckpointResponseData original{};
    original.heights.push_back(0);
    original.heights.push_back(1000);
    original.heights.push_back(5000);
    original.block_hashes.push_back(make_hash(0xD1));
    original.block_hashes.push_back(make_hash(0xD2));
    original.block_hashes.push_back(make_hash(0xD3));

    Message msg;
    msg.type = MessageType::CheckpointResponse;
    msg.payload = original;

    auto bytes = msg.serialize();

    auto deserialized = Message::deserialize(bytes, MessageType::CheckpointResponse);
    REQUIRE(deserialized.has_value());
    REQUIRE(std::holds_alternative<CheckpointResponseData>(deserialized->payload));

    const auto &result = std::get<CheckpointResponseData>(deserialized->payload);
    REQUIRE(result.heights.size() == 3);
    REQUIRE(result.block_hashes.size() == 3);
    REQUIRE(result.heights[0] == 0);
    REQUIRE(result.heights[2] == 5000);
    REQUIRE(result.block_hashes[1] == make_hash(0xD2));
  }
}

// Determinism
TEST_CASE("Serialization is deterministic", "[p2p][serialize]")
{
  HandshakeRequest req{};
  req.node_data = make_node_data();
  req.sync_data = make_sync_data();

  Message msg;
  msg.type = MessageType::Handshake;
  msg.payload = req;

  auto bytes1 = msg.serialize();
  auto bytes2 = msg.serialize();

  REQUIRE(bytes1.size() == bytes2.size());
  REQUIRE(bytes1 == bytes2);
}

// Size sanity
TEST_CASE("Serialization produces reasonable sizes", "[p2p][serialize]")
{
  SECTION("Large chain request")
  {
    ChainRequestData req{};
    for (int i = 0; i < 200; ++i)
      req.block_ids.push_back(make_hash(static_cast<uint8_t>(i)));

    Message msg;
    msg.type = MessageType::ChainRequest;
    msg.payload = req;

    auto bytes = msg.serialize();

    // 200 * 32 bytes per hash = 6400, plus varint overhead (1-2 bytes)
    REQUIRE(bytes.size() > 6400);
    REQUIRE(bytes.size() < 6500);
  }

  SECTION("Large peer list")
  {
    HandshakeResponse resp{};
    resp.node_data = make_node_data();
    resp.sync_data = make_sync_data();

    for (uint32_t i = 0; i < 250; ++i)
      resp.peer_list.push_back(make_peer_entry(static_cast<uint8_t>(i & 0xFF)));

    Message msg;
    msg.type = MessageType::Handshake;
    msg.payload = resp;

    auto bytes = msg.serialize();

    // node_data(16+1+8+8+2=35) + sync_data(4+32=36) + varint(1-2) + 250*24(6000)
    // 35 + 36 + 1 + 6000 = 6072 (varint may be 1 or 2 bytes)
    // With 1-byte varint: 5573 seems low — the varint for 250 is 2 bytes
    // node_data = 35, sync_data = 36, peer_count varint = 2, 250*24 = 6000
    // total = 35 + 36 + 2 + 6000 = 6073
    // Actual is 5573 which means peer list is 250*(4+2+8+8=22) = 5500
    // NetworkAddress = 4(ip) + 2(port) = 6, not 4+4=8
    //
    // So: 35 + 36 + 2 + 250*22 = 35+36+2+5500 = 5573
    // 250 * 24 = 6000 + varint(2) + node_data(37) + sync_data(36) = 6075
    REQUIRE(bytes.size() > 6000);
    REQUIRE(bytes.size() < 6200);
  }
}

// Malformed input safety
TEST_CASE("Malformed data returns nullopt safely", "[p2p][serialize]")
{
  SECTION("Truncated data")
  {
    std::vector<uint8_t> truncated = {0x01, 0x02, 0x03, 0x04, 0x05};
    auto result = Message::deserialize(truncated, MessageType::Handshake, true);
    REQUIRE(!result.has_value());
  }

  SECTION("Empty data")
  {
    std::vector<uint8_t> empty;
    auto result = Message::deserialize(empty, MessageType::Handshake, true);
    REQUIRE(!result.has_value());
  }

  SECTION("Varint claiming huge size")
  {
    // A varint encoding that expands to a number near 2^64
    std::vector<uint8_t> bad = {
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x01};
    auto result = Message::deserialize(bad, MessageType::GetObjects);
    REQUIRE(!result.has_value());
  }
}

// Variant equality round-trip
TEST_CASE("Full variant equality after round-trip", "[p2p][serialize]")
{
  SECTION("HandshakeRequest")
  {
    HandshakeRequest original{};
    original.node_data = make_node_data();
    original.sync_data.current_height = 99999;
    original.sync_data.top_block_hash = make_hash(0x42);

    Message msg;
    msg.type = MessageType::Handshake;
    msg.payload = original;

    auto bytes = msg.serialize();
    auto deserialized = Message::deserialize(bytes, msg.type, true);
    REQUIRE(deserialized.has_value());

    bool equal = std::visit(
        [](const auto &a, const auto &b) -> bool
        {
          using TA = std::decay_t<decltype(a)>;
          using TB = std::decay_t<decltype(b)>;
          if constexpr (std::is_same_v<TA, TB>)
            return a == b;
          return false;
        },
        msg.payload, deserialized->payload);

    REQUIRE(equal);
  }

  SECTION("ObjectsResponse")
  {
    ObjectsResponseData original{};
    original.transactions.push_back(std::string(50, 'Z'));
    original.blocks.push_back(make_block_entry(3));
    original.missed_ids.push_back(make_hash(0x99));
    original.current_height = 42000;

    Message msg;
    msg.type = MessageType::ObjectsResponse;
    msg.payload = original;

    auto bytes = msg.serialize();
    auto deserialized = Message::deserialize(bytes, msg.type);
    REQUIRE(deserialized.has_value());

    bool equal = std::visit(
        [](const auto &a, const auto &b) -> bool
        {
          using TA = std::decay_t<decltype(a)>;
          using TB = std::decay_t<decltype(b)>;
          if constexpr (std::is_same_v<TA, TB>)
            return a == b;
          return false;
        },
        msg.payload, deserialized->payload);

    REQUIRE(equal);
  }
}