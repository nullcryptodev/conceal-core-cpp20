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

static auto make_node_data() -> NodeData
{
  return NodeData::make(0x12345678, 16000, false);
}

// ChainRequest → ChainResponse
TEST_CASE("ChainRequest → ChainResponse round-trip", "[p2p][sync]")
{
  SECTION("With sparse block IDs")
  {
    ChainRequestData req{};
    req.block_ids.push_back(make_hash(0x00));
    req.block_ids.push_back(make_hash(0x01));
    req.block_ids.push_back(make_hash(0x02));
    for (uint8_t i = 3; i < 20; ++i)
      req.block_ids.push_back(make_hash(i));

    Message req_msg;
    req_msg.type = MessageType::ChainRequest;
    req_msg.payload = req;

    auto req_bytes = req_msg.serialize();

    auto parsed_req = Message::deserialize(req_bytes, MessageType::ChainRequest);
    REQUIRE(parsed_req.has_value());
    REQUIRE(std::holds_alternative<ChainRequestData>(parsed_req->payload));

    const auto &received = std::get<ChainRequestData>(parsed_req->payload);
    REQUIRE(received.block_ids.size() == 20);
    REQUIRE(received.block_ids[0] == make_hash(0x00));
    REQUIRE(received.block_ids[19] == make_hash(19));

    // Build response
    ChainResponseData resp{};
    resp.start_height = 0;
    resp.total_height = 50000;
    for (uint32_t i = 0; i <= 50000 && resp.block_ids.size() < 500; ++i)
      resp.block_ids.push_back(make_hash(static_cast<uint8_t>(i % 256)));

    Message resp_msg;
    resp_msg.type = MessageType::ChainResponse;
    resp_msg.payload = resp;

    auto resp_bytes = resp_msg.serialize();

    auto parsed_resp = Message::deserialize(resp_bytes, MessageType::ChainResponse);
    REQUIRE(parsed_resp.has_value());
    REQUIRE(std::holds_alternative<ChainResponseData>(parsed_resp->payload));

    const auto &chain_resp = std::get<ChainResponseData>(parsed_resp->payload);
    REQUIRE(chain_resp.start_height == 0);
    REQUIRE(chain_resp.total_height == 50000);
    REQUIRE(chain_resp.block_ids.size() == 500);
  }
}

// GetObjects → ObjectsResponse
TEST_CASE("GetObjects → ObjectsResponse round-trip", "[p2p][sync]")
{
  SECTION("With found and missed objects")
  {
    GetObjectsRequest req{};
    req.blocks.push_back(make_hash(0x10));
    req.blocks.push_back(make_hash(0x20));
    req.blocks.push_back(make_hash(0x30));
    req.transactions.push_back(make_hash(0x40));
    req.transactions.push_back(make_hash(0x50));

    Message req_msg;
    req_msg.type = MessageType::GetObjects;
    req_msg.payload = req;

    auto req_bytes = req_msg.serialize();

    auto parsed_req = Message::deserialize(req_bytes, MessageType::GetObjects);
    REQUIRE(parsed_req.has_value());
    REQUIRE(std::holds_alternative<GetObjectsRequest>(parsed_req->payload));
    REQUIRE(std::get<GetObjectsRequest>(parsed_req->payload).blocks.size() == 3);
    REQUIRE(std::get<GetObjectsRequest>(parsed_req->payload).transactions.size() == 2);

    // Build response
    ObjectsResponseData resp{};
    resp.transactions.push_back(std::string(200, 'T'));
    resp.transactions.push_back(std::string(180, 'U'));

    BlockCompleteEntry block1{};
    block1.block = std::string(500, 'B');
    block1.transactions.push_back(std::string(100, 'X'));
    block1.transactions.push_back(std::string(100, 'Y'));
    resp.blocks.push_back(block1);

    BlockCompleteEntry block2{};
    block2.block = std::string(480, 'C');
    resp.blocks.push_back(block2);

    resp.missed_ids.push_back(make_hash(0x30));
    resp.current_height = 50000;

    Message resp_msg;
    resp_msg.type = MessageType::ObjectsResponse;
    resp_msg.payload = resp;

    auto resp_bytes = resp_msg.serialize();

    auto parsed_resp = Message::deserialize(resp_bytes, MessageType::ObjectsResponse);
    REQUIRE(parsed_resp.has_value());
    REQUIRE(std::holds_alternative<ObjectsResponseData>(parsed_resp->payload));

    const auto &objs = std::get<ObjectsResponseData>(parsed_resp->payload);
    REQUIRE(objs.transactions.size() == 2);
    REQUIRE(objs.blocks.size() == 2);
    REQUIRE(objs.missed_ids.size() == 1);
    REQUIRE(objs.missed_ids[0] == make_hash(0x30));
    REQUIRE(objs.current_height == 50000);
    REQUIRE(objs.transactions[0].size() == 200);
    REQUIRE(objs.blocks[0].block.size() == 500);
    REQUIRE(objs.blocks[0].transactions.size() == 2);
    REQUIRE(objs.blocks[1].transactions.empty());
  }
}

// Full sync flow (6 phases)
TEST_CASE("Full sync flow with framing", "[p2p][sync]")
{
  // Phase 1: Handshake request
  HandshakeRequest hs_req{};
  hs_req.node_data = make_node_data();
  hs_req.sync_data.current_height = 0;
  hs_req.sync_data.top_block_hash = make_hash(0x00);

  Message hs_msg;
  hs_msg.type = MessageType::Handshake;
  hs_msg.payload = hs_req;

  auto hs_payload = hs_msg.serialize();
  auto hs_frame = encode_frame(1001, hs_payload, false, kLevinOk);

  auto [hs_header, hs_off] = decode_frame_header(hs_frame).value();
  auto hs_parsed = Message::deserialize(
      std::span<const uint8_t>(hs_frame).subspan(hs_off), MessageType::Handshake, true);
  REQUIRE(hs_parsed.has_value());

  // Phase 2: Handshake response
  HandshakeResponse hs_resp{};
  hs_resp.node_data = make_node_data();
  hs_resp.sync_data.current_height = 1000;
  hs_resp.sync_data.top_block_hash = make_hash(0xE8);

  Message hs_resp_msg;
  hs_resp_msg.type = MessageType::Handshake;
  hs_resp_msg.payload = hs_resp;

  auto hs_resp_payload = hs_resp_msg.serialize();
  auto hs_resp_frame = encode_frame(1001, hs_resp_payload, true, kLevinOk);

  auto [hs_resp_header, hs_resp_off] = decode_frame_header(hs_resp_frame).value();
  auto hs_resp_parsed = Message::deserialize(
      std::span<const uint8_t>(hs_resp_frame).subspan(hs_resp_off), MessageType::Handshake, false);
  REQUIRE(hs_resp_parsed.has_value());
  REQUIRE(std::get<HandshakeResponse>(hs_resp_parsed->payload).sync_data.current_height == 1000);

  // Phase 3: ChainRequest
  ChainRequestData cr{};
  cr.block_ids.push_back(make_hash(0x00));
  cr.block_ids.push_back(make_hash(0x01));
  cr.block_ids.push_back(make_hash(0x02));
  cr.block_ids.push_back(make_hash(0x04));
  cr.block_ids.push_back(make_hash(0x08));

  Message cr_msg;
  cr_msg.type = MessageType::ChainRequest;
  cr_msg.payload = cr;

  auto cr_payload = cr_msg.serialize();
  auto cr_frame = encode_frame(2006, cr_payload, false, kLevinOk);

  auto [cr_header, cr_off] = decode_frame_header(cr_frame).value();
  REQUIRE(cr_header.command == 2006);
  auto cr_parsed = Message::deserialize(
      std::span<const uint8_t>(cr_frame).subspan(cr_off), MessageType::ChainRequest);
  REQUIRE(cr_parsed.has_value());
  REQUIRE(std::get<ChainRequestData>(cr_parsed->payload).block_ids.size() == 5);

  // Phase 4: ChainResponse
  ChainResponseData ch_resp{};
  ch_resp.start_height = 0;
  ch_resp.total_height = 1000;
  for (uint32_t i = 0; i <= 1000 && ch_resp.block_ids.size() < 500; ++i)
    ch_resp.block_ids.push_back(make_hash(static_cast<uint8_t>(i & 0xFF)));

  Message ch_resp_msg;
  ch_resp_msg.type = MessageType::ChainResponse;
  ch_resp_msg.payload = ch_resp;

  auto ch_resp_payload = ch_resp_msg.serialize();
  auto ch_resp_frame = encode_frame(2007, ch_resp_payload, true, kLevinOk);

  auto [ch_resp_header, ch_resp_off] = decode_frame_header(ch_resp_frame).value();
  REQUIRE(ch_resp_header.command == 2007);
  auto ch_parsed = Message::deserialize(
      std::span<const uint8_t>(ch_resp_frame).subspan(ch_resp_off), MessageType::ChainResponse);
  REQUIRE(ch_parsed.has_value());
  REQUIRE(std::get<ChainResponseData>(ch_parsed->payload).total_height == 1000);

  // Phase 5: GetObjects
  GetObjectsRequest go{};
  go.blocks.push_back(make_hash(0x00));
  go.blocks.push_back(make_hash(0x01));
  go.blocks.push_back(make_hash(0x02));

  Message go_msg;
  go_msg.type = MessageType::GetObjects;
  go_msg.payload = go;

  auto go_payload = go_msg.serialize();
  auto go_frame = encode_frame(2003, go_payload, false, kLevinOk);

  auto [go_header, go_off] = decode_frame_header(go_frame).value();
  REQUIRE(go_header.command == 2003);
  auto go_parsed = Message::deserialize(
      std::span<const uint8_t>(go_frame).subspan(go_off), MessageType::GetObjects);
  REQUIRE(go_parsed.has_value());
  REQUIRE(std::get<GetObjectsRequest>(go_parsed->payload).blocks.size() == 3);

  // Phase 6: ObjectsResponse
  ObjectsResponseData or_data{};
  BlockCompleteEntry b1{};
  b1.block = std::string(1000, 'G');
  or_data.blocks.push_back(b1);
  or_data.blocks.push_back(b1);
  or_data.blocks.push_back(b1);
  or_data.current_height = 1000;

  Message or_msg;
  or_msg.type = MessageType::ObjectsResponse;
  or_msg.payload = or_data;

  auto or_payload = or_msg.serialize();
  auto or_frame = encode_frame(2004, or_payload, true, kLevinOk);

  auto [or_header, or_off] = decode_frame_header(or_frame).value();
  REQUIRE(or_header.command == 2004);
  auto or_parsed = Message::deserialize(
      std::span<const uint8_t>(or_frame).subspan(or_off), MessageType::ObjectsResponse);
  REQUIRE(or_parsed.has_value());
  REQUIRE(std::get<ObjectsResponseData>(or_parsed->payload).blocks.size() == 3);
  REQUIRE(std::get<ObjectsResponseData>(or_parsed->payload).current_height == 1000);
}

// NewBlock broadcast
TEST_CASE("NewBlock broadcast round-trip", "[p2p][sync]")
{
  NewBlockRequest nb{};
  nb.block.block = std::string(800, 'N');
  nb.block.transactions.push_back(std::string(150, 'T'));
  nb.current_height = 50001;
  nb.hop = 0;

  Message nb_msg;
  nb_msg.type = MessageType::NewBlock;
  nb_msg.payload = nb;

  auto nb_payload = nb_msg.serialize();
  auto nb_frame = encode_frame(2001, nb_payload, false, kLevinOk);

  auto [header, off] = decode_frame_header(nb_frame).value();
  auto parsed = Message::deserialize(
      std::span<const uint8_t>(nb_frame).subspan(off), MessageType::NewBlock);

  REQUIRE(parsed.has_value());
  REQUIRE(std::holds_alternative<NewBlockRequest>(parsed->payload));

  const auto &result = std::get<NewBlockRequest>(parsed->payload);
  REQUIRE(result.block.block.size() == 800);
  REQUIRE(result.block.transactions.size() == 1);
  REQUIRE(result.current_height == 50001);
  REQUIRE(result.hop == 0);
}

// NewTransaction broadcast
TEST_CASE("NewTransaction broadcast round-trip", "[p2p][sync]")
{
  NewTransactionRequest nt{};
  nt.transactions.push_back(std::string(300, 'V'));
  nt.transactions.push_back(std::string(250, 'W'));

  Message nt_msg;
  nt_msg.type = MessageType::NewTransaction;
  nt_msg.payload = nt;

  auto nt_payload = nt_msg.serialize();
  auto nt_frame = encode_frame(2002, nt_payload, false, kLevinOk);

  auto [header, off] = decode_frame_header(nt_frame).value();
  auto parsed = Message::deserialize(
      std::span<const uint8_t>(nt_frame).subspan(off), MessageType::NewTransaction);

  REQUIRE(parsed.has_value());
  REQUIRE(std::holds_alternative<NewTransactionRequest>(parsed->payload));

  const auto &result = std::get<NewTransactionRequest>(parsed->payload);
  REQUIRE(result.transactions.size() == 2);
  REQUIRE(result.transactions[0].size() == 300);
  REQUIRE(result.transactions[1].size() == 250);
}