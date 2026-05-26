#include <catch2/catch_test_macros.hpp>
#include <serialization/kv_binary_output.h>
#include <p2p/message.h>
#include <common/hex.h>
#include <cstring>
#include <iostream>

TEST_CASE("HandshakeRequest serialization produces valid KV-binary", "[serialization][p2p]")
{
  p2p::HandshakeRequest req;

  // Fill node_data with recognizable values
  req.node_data.network_id[0] = 0x12;
  req.node_data.network_id[1] = 0x30;
  req.node_data.network_id[2] = 0xF1;
  req.node_data.network_id[3] = 0x71;
  req.node_data.network_id[4] = 0x80;
  req.node_data.network_id[5] = 0x10;
  req.node_data.network_id[6] = 0x55;
  req.node_data.network_id[7] = 0x66;
  req.node_data.network_id[8] = 0x77;
  req.node_data.network_id[9] = 0x88;
  req.node_data.network_id[10] = 0x99;
  req.node_data.network_id[11] = 0xAA;
  req.node_data.network_id[12] = 0xBB;
  req.node_data.network_id[13] = 0xCC;
  req.node_data.network_id[14] = 0xDD;
  req.node_data.network_id[15] = 0xEE;

  req.node_data.protocol_version = 1;
  req.node_data.peer_id = 0x1234567890ABCDEFULL;
  req.node_data.local_time = 0x000000005FCB1234ULL;
  req.node_data.port = 15000;

  req.sync_data.current_height = 100;
  std::memset(req.sync_data.top_block_hash.data(), 0xAB, 32);

  p2p::Message msg{p2p::MessageType::Handshake, req};
  auto serialized = msg.serialize();

  std::string hex = common::Hex::encode(serialized);
  std::cout << "HandshakeRequest hex (" << serialized.size() << " bytes):" << std::endl;
  std::cout << hex << std::endl;

  REQUIRE(serialized.size() > 0);

  // KV-binary header signature
  CHECK(serialized[0] == 0x01);
  CHECK(serialized[1] == 0x11);
  CHECK(serialized[2] == 0x01);
  CHECK(serialized[3] == 0x01);
  CHECK(serialized[4] == 0x01);
  CHECK(serialized[5] == 0x11);
  CHECK(serialized[6] == 0x01);
  CHECK(serialized[7] == 0x01);
}