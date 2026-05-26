#include "message.h"
#include "connection.h"
#include <serialization/binary_stream.h>
#include <serialization/kv_binary_output.h>
#include <serialization/kv_binary_input.h>
#include <crypto/hash.h>
#include <common/hex.h>
#include <common/varint.h>
#include <cstring>
#include <sstream>

namespace p2p
{

  auto NetworkAddress::to_string() const -> std::string
  {
    uint8_t octets[4];
    octets[0] = static_cast<uint8_t>((ip >> 24) & 0xFF);
    octets[1] = static_cast<uint8_t>((ip >> 16) & 0xFF);
    octets[2] = static_cast<uint8_t>((ip >> 8) & 0xFF);
    octets[3] = static_cast<uint8_t>(ip & 0xFF);
    std::ostringstream oss;
    oss << static_cast<int>(octets[0]) << "."
        << static_cast<int>(octets[1]) << "."
        << static_cast<int>(octets[2]) << "."
        << static_cast<int>(octets[3]) << ":" << port;
    return oss.str();
  }

  auto NetworkAddress::from_string(const std::string &str) -> NetworkAddress
  {
    NetworkAddress result{};
    auto colon = str.find_last_of(':');
    if (colon == std::string::npos)
      return result;

    std::string host = str.substr(0, colon);
    std::string port_str = str.substr(colon + 1);

    try
    {
      result.port = static_cast<uint32_t>(std::stoul(port_str));
    }
    catch (...)
    {
      return result;
    }

    if (host.find('.') != std::string::npos)
    {
      uint8_t octets[4] = {0};
      size_t pos = 0;
      bool valid = true;
      for (int i = 0; i < 4 && pos < host.size() && valid; ++i)
      {
        auto dot = host.find('.', pos);
        std::string octet = host.substr(pos, dot - pos);
        try
        {
          int val = std::stoi(octet);
          if (val < 0 || val > 255)
            valid = false;
          octets[i] = static_cast<uint8_t>(val);
        }
        catch (...)
        {
          valid = false;
        }
        pos = (dot == std::string::npos) ? host.size() : dot + 1;
      }

      if (valid)
      {
        result.ip = (static_cast<uint32_t>(octets[0]) << 24) |
                    (static_cast<uint32_t>(octets[1]) << 16) |
                    (static_cast<uint32_t>(octets[2]) << 8) |
                    static_cast<uint32_t>(octets[3]);
      }
      else
      {
        result.ip = 0;
      }
    }
    else
    {
      result.ip = 0;
    }

    return result;
  }

  auto NodeData::make(uint64_t peer_id, uint32_t port, bool testnet) -> NodeData
  {
    NodeData data{};
    data.network_id[0] = 0xFF;
    data.network_id[1] = 0x00;
    data.network_id[2] = 0xA1;
    data.network_id[3] = 0xB2;
    data.network_id[4] = 0xC7;
    data.network_id[5] = 0x5F;
    data.network_id[6] = 0x82;
    data.network_id[7] = 0x77;
    data.network_id[8] = 0xF5;
    data.network_id[9] = 0x12;
    data.network_id[10] = 0xA3;
    data.network_id[11] = 0x36;
    data.network_id[12] = 0xE7;
    data.network_id[13] = 0xE3;
    data.network_id[14] = 0xDD;
    data.network_id[15] = 0x12;

    if (testnet)
      data.network_id[0] += 1;

    data.protocol_version = 1;
    data.peer_id = peer_id;
    data.local_time = static_cast<uint64_t>(time(nullptr));
    data.port = port;
    return data;
  }

  namespace
  {
    // Pack: write raw elements (no count prefix — count = blob.size() / element_size)
    auto pack_peer_list_blob(const std::vector<PeerEntry> &peers) -> std::vector<uint8_t>
    {
      serialization::BinaryOutputStream bos;
      for (const auto &peer : peers)
      {
        bos.write_pod(peer.address.ip);
        bos.write_pod(peer.address.port);
        bos.write_pod(peer.peer_id);
        bos.write_pod(peer.last_seen);
      }
      return std::move(bos).take();
    }

    auto pack_strings_blob(const std::vector<std::string> &strings) -> std::vector<uint8_t>
    {
      serialization::BinaryOutputStream bos;
      for (const auto &s : strings)
      {
        bos.write_varint(s.size());
        bos.write(std::span<const uint8_t>(reinterpret_cast<const uint8_t *>(s.data()), s.size()));
      }
      return std::move(bos).take();
    }

    auto pack_hashes_blob(const std::vector<crypto::Hash> &hashes) -> std::vector<uint8_t>
    {
      serialization::BinaryOutputStream bos;
      for (const auto &h : hashes)
        bos.write_pod(h);
      return std::move(bos).take();
    }

    auto pack_heights_blob(const std::vector<uint32_t> &heights) -> std::vector<uint8_t>
    {
      serialization::BinaryOutputStream bos;
      for (auto h : heights)
        bos.write_pod(h);
      return std::move(bos).take();
    }

    auto pack_blocks_blob(const std::vector<BlockCompleteEntry> &blocks) -> std::vector<uint8_t>
    {
      serialization::BinaryOutputStream bos;
      for (const auto &b : blocks)
      {
        bos.write_varint(b.block.size());
        bos.write(std::span<const uint8_t>(reinterpret_cast<const uint8_t *>(b.block.data()), b.block.size()));
        bos.write_varint(b.transactions.size());
        for (const auto &tx : b.transactions)
        {
          bos.write_varint(tx.size());
          bos.write(std::span<const uint8_t>(reinterpret_cast<const uint8_t *>(tx.data()), tx.size()));
        }
      }
      return std::move(bos).take();
    }

    // Unpack: read raw elements (count = blob.size() / element_size)
    void unpack_peer_list(const std::vector<uint8_t> &blob, std::vector<PeerEntry> &peers)
    {
      size_t count = blob.size() / 24;
      peers.resize(count);
      if (count == 0)
        return;
      serialization::BinaryInputStream s(blob);
      for (size_t i = 0; i < count; ++i)
      {
        auto &peer = peers[i];
        peer.address.ip = s.read_pod<uint32_t>();
        peer.address.port = s.read_pod<uint32_t>();
        peer.peer_id = s.read_pod<uint64_t>();
        peer.last_seen = s.read_pod<uint64_t>();
      }
    }

    void unpack_strings(const std::vector<uint8_t> &blob, std::vector<std::string> &strings)
    {
      serialization::BinaryInputStream s(blob);
      while (!s.eof())
      {
        size_t len = static_cast<size_t>(s.read_varint());
        std::string str;
        str.resize(len);
        if (len > 0)
          s.read(std::span<uint8_t>(reinterpret_cast<uint8_t *>(str.data()), len));
        strings.push_back(std::move(str));
      }
    }

    void unpack_hashes(const std::vector<uint8_t> &blob, std::vector<crypto::Hash> &hashes)
    {
      size_t count = blob.size() / 32;
      hashes.resize(count);
      if (count == 0)
        return;
      serialization::BinaryInputStream s(blob);
      for (auto &h : hashes)
        h = s.read_pod<crypto::Hash>();
    }

    void unpack_blocks(const std::vector<uint8_t> &blob, std::vector<BlockCompleteEntry> &blocks)
    {
      serialization::BinaryInputStream s(blob);
      while (!s.eof())
      {
        BlockCompleteEntry entry;
        size_t block_len = static_cast<size_t>(s.read_varint());
        entry.block.resize(block_len);
        if (block_len > 0)
          s.read(std::span<uint8_t>(reinterpret_cast<uint8_t *>(entry.block.data()), block_len));
        size_t tx_count = static_cast<size_t>(s.read_varint());
        entry.transactions.resize(tx_count);
        for (auto &tx : entry.transactions)
        {
          size_t tx_len = static_cast<size_t>(s.read_varint());
          tx.resize(tx_len);
          if (tx_len > 0)
            s.read(std::span<uint8_t>(reinterpret_cast<uint8_t *>(tx.data()), tx_len));
        }
        blocks.push_back(std::move(entry));
      }
    }

    void unpack_heights(const std::vector<uint8_t> &blob, std::vector<uint32_t> &heights)
    {
      size_t count = blob.size() / 4;
      heights.resize(count);
      if (count == 0)
        return;
      serialization::BinaryInputStream s(blob);
      for (auto &h : heights)
        h = s.read_pod<uint32_t>();
    }
  }

  auto Message::serialize() const -> std::vector<uint8_t>
  {
    serialization::KvBinaryOutputSerializer ser;
    std::visit([&ser](const auto &p)
               {
      using T = std::decay_t<decltype(p)>;
      if constexpr (std::is_same_v<T, HandshakeRequest>) {
        ser.begin_object("node_data");
        ser.binary("network_id", const_cast<uint8_t*>(p.node_data.network_id), 16);
        ser.write_uint8("version", p.node_data.protocol_version);
        ser.write_uint64("peer_id", p.node_data.peer_id);
        ser.write_uint64("local_time", p.node_data.local_time);
        ser.write_uint32("my_port", p.node_data.port);
        ser.end_object();
        ser.begin_object("payload_data");
        ser.write_uint32("current_height", p.sync_data.current_height);
        ser.binary("top_id", const_cast<uint8_t*>(p.sync_data.top_block_hash.data()), 32);
        ser.end_object();
      }
      else if constexpr (std::is_same_v<T, HandshakeResponse>) {
        ser.begin_object("node_data");
        ser.binary("network_id", const_cast<uint8_t*>(p.node_data.network_id), 16);
        ser.write_uint8("version", p.node_data.protocol_version);
        ser.write_uint64("peer_id", p.node_data.peer_id);
        ser.write_uint64("local_time", p.node_data.local_time);
        ser.write_uint32("my_port", p.node_data.port);
        ser.end_object();
        ser.begin_object("payload_data");
        ser.write_uint32("current_height", p.sync_data.current_height);
        ser.binary("top_id", const_cast<uint8_t*>(p.sync_data.top_block_hash.data()), 32);
        ser.end_object();
        auto blob = pack_peer_list_blob(p.peer_list);
        ser.binary("local_peerlist", blob.data(), blob.size());
      }
      else if constexpr (std::is_same_v<T, TimedSyncRequest>) {
        ser.begin_object("payload_data");
        ser.write_uint32("current_height", p.sync_data.current_height);
        ser.binary("top_id", const_cast<uint8_t*>(p.sync_data.top_block_hash.data()), 32);
        ser.end_object();
      }
      else if constexpr (std::is_same_v<T, TimedSyncResponse>) {
        ser.write_uint64("local_time", p.local_time);
        ser.begin_object("payload_data");
        ser.write_uint32("current_height", p.sync_data.current_height);
        ser.binary("top_id", const_cast<uint8_t*>(p.sync_data.top_block_hash.data()), 32);
        ser.end_object();
        auto blob = pack_peer_list_blob(p.peer_list);
        ser.binary("local_peerlist", blob.data(), blob.size());
      }
      else if constexpr (std::is_same_v<T, PingRequest>) { }
      else if constexpr (std::is_same_v<T, PongResponse>) {
        ser.write_string("status", p.status);
        ser.write_uint64("peer_id", p.peer_id);
      }
      else if constexpr (std::is_same_v<T, NewBlockRequest>) {
        ser.begin_object("b");
        ser.write_string("block", p.block.block);
        auto txs_blob = pack_strings_blob(p.block.transactions);
        ser.binary("txs", txs_blob.data(), txs_blob.size());
        ser.end_object();
        ser.write_uint32("current_blockchain_height", p.current_height);
        ser.write_uint32("hop", p.hop);
      }
      else if constexpr (std::is_same_v<T, NewTransactionRequest>) {
        auto txs_blob = pack_strings_blob(p.transactions);
        ser.binary("txs", txs_blob.data(), txs_blob.size());
      }
      else if constexpr (std::is_same_v<T, GetObjectsRequest>) {
        auto txs_blob = pack_hashes_blob(p.transactions);
        ser.binary("txs", txs_blob.data(), txs_blob.size());
        auto blocks_blob = pack_hashes_blob(p.blocks);
        ser.binary("blocks", blocks_blob.data(), blocks_blob.size());
      }
      else if constexpr (std::is_same_v<T, ObjectsResponseData>) {
        auto txs_blob = pack_strings_blob(p.transactions);
        ser.binary("txs", txs_blob.data(), txs_blob.size());
        auto blocks_blob = pack_blocks_blob(p.blocks);
        ser.binary("blocks", blocks_blob.data(), blocks_blob.size());
        auto missed_blob = pack_hashes_blob(p.missed_ids);
        ser.binary("missed_ids", missed_blob.data(), missed_blob.size());
        ser.write_uint32("current_blockchain_height", p.current_height);
      }
      else if constexpr (std::is_same_v<T, ChainRequestData>) {
        auto blob = pack_hashes_blob(p.block_ids);
        ser.binary("block_ids", blob.data(), blob.size());
      }
      else if constexpr (std::is_same_v<T, ChainResponseData>) {
        ser.write_uint32("start_height", p.start_height);
        ser.write_uint32("total_height", p.total_height);
        auto blob = pack_hashes_blob(p.block_ids);
        ser.binary("m_block_ids", blob.data(), blob.size());
      }
      else if constexpr (std::is_same_v<T, NewLiteBlockRequest>) {
        ser.write_string("block", p.block);
        ser.write_uint32("current_blockchain_height", p.current_height);
        ser.write_uint32("hop", p.hop);
      }
      else if constexpr (std::is_same_v<T, MissingTxsRequest>) {
        ser.binary("blockHash", const_cast<uint8_t*>(p.block_hash.data()), 32);
        ser.write_uint32("current_blockchain_height", p.current_height);
        auto blob = pack_hashes_blob(p.missing_txs);
        ser.binary("missing_txs", blob.data(), blob.size());
      }
      else if constexpr (std::is_same_v<T, CheckpointRequestData>) {
        ser.write_uint32("startHeight", p.start_height);
        ser.write_uint32("endHeight", p.end_height);
        ser.binary("targetHash", const_cast<uint8_t*>(p.tip_hash.data()), 32);
      }
      else if constexpr (std::is_same_v<T, CheckpointResponseData>) {
        auto heights_blob = pack_heights_blob(p.heights);
        ser.binary("heights", heights_blob.data(), heights_blob.size());
        auto hash_blob = pack_hashes_blob(p.block_hashes);
        ser.binary("blockHashes", hash_blob.data(), hash_blob.size());
      } }, payload);
    return ser.data();
  }

  auto Message::deserialize(std::span<const uint8_t> data, MessageType type) -> std::optional<Message>
  {
    return deserialize(data, type, true);
  }

  auto Message::deserialize(std::span<const uint8_t> data, MessageType type, bool is_request) -> std::optional<Message>
  {
    try
    {
      serialization::KvBinaryInputSerializer ser(data);
      Message msg;
      msg.type = type;

      switch (type)
      {
      case MessageType::Handshake:
      {
        if (is_request)
        {
          HandshakeRequest req;
          ser.begin_object("node_data");
          ser.read_binary("network_id", req.node_data.network_id, 16);
          req.node_data.protocol_version = ser.read_uint8("version");
          req.node_data.peer_id = ser.read_uint64("peer_id");
          req.node_data.local_time = ser.read_uint64("local_time");
          req.node_data.port = ser.read_uint32("my_port");
          ser.end_object();
          ser.begin_object("payload_data");
          req.sync_data.current_height = ser.read_uint32("current_height");
          ser.read_binary("top_id", req.sync_data.top_block_hash.data(), 32);
          ser.end_object();
          msg.payload = req;
        }
        else
        {
          HandshakeResponse resp;
          ser.begin_object("node_data");
          ser.read_binary("network_id", resp.node_data.network_id, 16);
          resp.node_data.protocol_version = ser.read_uint8("version");
          resp.node_data.peer_id = ser.read_uint64("peer_id");
          resp.node_data.local_time = ser.read_uint64("local_time");
          resp.node_data.port = ser.read_uint32("my_port");
          ser.end_object();
          ser.begin_object("payload_data");
          resp.sync_data.current_height = ser.read_uint32("current_height");
          ser.read_binary("top_id", resp.sync_data.top_block_hash.data(), 32);
          ser.end_object();
          if (ser.has_field("local_peerlist"))
          {
            auto peer_blob = ser.read_binary("local_peerlist");
            unpack_peer_list(peer_blob, resp.peer_list);
          }
          msg.payload = resp;
        }
        break;
      }
      case MessageType::TimedSync:
      {
        if (is_request)
        {
          TimedSyncRequest req;
          ser.begin_object("payload_data");
          req.sync_data.current_height = ser.read_uint32("current_height");
          ser.read_binary("top_id", req.sync_data.top_block_hash.data(), 32);
          ser.end_object();
          msg.payload = req;
        }
        else
        {
          TimedSyncResponse resp;
          resp.local_time = ser.read_uint64("local_time");
          ser.begin_object("payload_data");
          resp.sync_data.current_height = ser.read_uint32("current_height");
          ser.read_binary("top_id", resp.sync_data.top_block_hash.data(), 32);
          ser.end_object();
          if (ser.has_field("local_peerlist"))
          {
            auto peer_blob = ser.read_binary("local_peerlist");
            unpack_peer_list(peer_blob, resp.peer_list);
          }
          msg.payload = resp;
        }
        break;
      }
      case MessageType::Ping:
      {
        if (is_request)
          msg.payload = PingRequest{};
        else
        {
          PongResponse resp;
          resp.status = ser.read_string("status");
          resp.peer_id = ser.read_uint64("peer_id");
          msg.payload = resp;
        }
        break;
      }
      case MessageType::NewBlock:
      {
        NewBlockRequest req;
        ser.begin_object("b");
        req.block.block = ser.read_string("block");
        if (ser.has_field("txs"))
        {
          auto txs_blob = ser.read_binary("txs");
          unpack_strings(txs_blob, req.block.transactions);
        }
        ser.end_object();
        req.current_height = ser.read_uint32("current_blockchain_height");
        req.hop = ser.read_uint32("hop");
        msg.payload = req;
        break;
      }
      case MessageType::NewTransaction:
      {
        NewTransactionRequest req;
        if (ser.has_field("txs"))
        {
          auto txs_blob = ser.read_binary("txs");
          unpack_strings(txs_blob, req.transactions);
        }
        msg.payload = req;
        break;
      }
      case MessageType::GetObjects:
      {
        GetObjectsRequest req;
        if (ser.has_field("txs"))
        {
          auto txs_blob = ser.read_binary("txs");
          unpack_hashes(txs_blob, req.transactions);
        }
        if (ser.has_field("blocks"))
        {
          auto blocks_blob = ser.read_binary("blocks");
          unpack_hashes(blocks_blob, req.blocks);
        }
        msg.payload = req;
        break;
      }
      case MessageType::ObjectsResponse:
      {
        ObjectsResponseData resp;

        // txs: KVBinary array of strings
        if (ser.has_field("txs"))
        {
          size_t tx_count = ser.begin_array("txs");
          for (size_t i = 0; i < tx_count; ++i)
          {
            ser.enter_array_element(i);
            resp.transactions.push_back(ser.read_string(""));
            ser.leave_array_element();
          }
          ser.end_array();
        }

        // blocks: KVBinary array of objects (each has "block" STRING + "txs" array)
        if (ser.has_field("blocks"))
        {
          size_t block_count = ser.begin_array("blocks");
          for (size_t i = 0; i < block_count; ++i)
          {
            ser.enter_array_element(i);
            BlockCompleteEntry entry;
            entry.block = ser.read_string("block");
            if (ser.has_field("txs"))
            {
              size_t btx_count = ser.begin_array("txs");
              for (size_t j = 0; j < btx_count; ++j)
              {
                ser.enter_array_element(j);
                entry.transactions.push_back(ser.read_string(""));
                ser.leave_array_element();
              }
              ser.end_array();
            }
            resp.blocks.push_back(std::move(entry));
            ser.leave_array_element();
          }
          ser.end_array();
        }

        // missed_ids: raw binary blob
        if (ser.has_field("missed_ids"))
        {
          auto missed_blob = ser.read_binary("missed_ids");
          unpack_hashes(missed_blob, resp.missed_ids);
        }

        resp.current_height = ser.read_uint32("current_blockchain_height");
        msg.payload = resp;
        break;
      }
      case MessageType::ChainRequest:
      {
        ChainRequestData req;
        if (ser.has_field("block_ids"))
        {
          auto blob = ser.read_binary("block_ids");
          unpack_hashes(blob, req.block_ids);
        }
        msg.payload = req;
        break;
      }
      case MessageType::ChainResponse:
      {
        ChainResponseData resp;
        resp.start_height = ser.read_uint32("start_height");
        resp.total_height = ser.read_uint32("total_height");
        if (ser.has_field("m_block_ids"))
        {
          auto blob = ser.read_binary("m_block_ids");
          unpack_hashes(blob, resp.block_ids);
        }
        msg.payload = resp;
        break;
      }
      case MessageType::NewLiteBlock:
      {
        NewLiteBlockRequest req;
        req.block = ser.read_string("block");
        req.current_height = ser.read_uint32("current_blockchain_height");
        req.hop = ser.read_uint32("hop");
        msg.payload = req;
        break;
      }
      case MessageType::MissingTxs:
      {
        MissingTxsRequest req;
        ser.read_binary("blockHash", req.block_hash.data(), 32);
        req.current_height = ser.read_uint32("current_blockchain_height");
        if (ser.has_field("missing_txs"))
        {
          auto blob = ser.read_binary("missing_txs");
          unpack_hashes(blob, req.missing_txs);
        }
        msg.payload = req;
        break;
      }
      case MessageType::CheckpointRequest:
      {
        CheckpointRequestData req;
        req.start_height = ser.read_uint32("startHeight");
        req.end_height = ser.read_uint32("endHeight");
        ser.read_binary("targetHash", req.tip_hash.data(), 32);
        msg.payload = req;
        break;
      }
      case MessageType::CheckpointResponse:
      {
        CheckpointResponseData resp;
        if (ser.has_field("heights"))
        {
          auto blob = ser.read_binary("heights");
          unpack_heights(blob, resp.heights);
        }
        if (ser.has_field("blockHashes"))
        {
          auto blob = ser.read_binary("blockHashes");
          unpack_hashes(blob, resp.block_hashes);
        }
        msg.payload = resp;
        break;
      }
      default:
        return std::nullopt;
      }
      return msg;
    }
    catch (...)
    {
      return std::nullopt;
    }
  }

  auto get_message_type(const MessagePayload &payload) -> MessageType
  {
    return std::visit([](const auto &p) -> MessageType
                      {
      using T = std::decay_t<decltype(p)>;
      if constexpr (std::is_same_v<T, HandshakeRequest>) return MessageType::Handshake;
      if constexpr (std::is_same_v<T, HandshakeResponse>) return MessageType::Handshake;
      if constexpr (std::is_same_v<T, TimedSyncRequest>) return MessageType::TimedSync;
      if constexpr (std::is_same_v<T, TimedSyncResponse>) return MessageType::TimedSync;
      if constexpr (std::is_same_v<T, PingRequest>) return MessageType::Ping;
      if constexpr (std::is_same_v<T, PongResponse>) return MessageType::Ping;
      if constexpr (std::is_same_v<T, NewBlockRequest>) return MessageType::NewBlock;
      if constexpr (std::is_same_v<T, NewTransactionRequest>) return MessageType::NewTransaction;
      if constexpr (std::is_same_v<T, GetObjectsRequest>) return MessageType::GetObjects;
      if constexpr (std::is_same_v<T, ObjectsResponseData>) return MessageType::ObjectsResponse;
      if constexpr (std::is_same_v<T, ChainRequestData>) return MessageType::ChainRequest;
      if constexpr (std::is_same_v<T, ChainResponseData>) return MessageType::ChainResponse;
      if constexpr (std::is_same_v<T, NewLiteBlockRequest>) return MessageType::NewLiteBlock;
      if constexpr (std::is_same_v<T, MissingTxsRequest>) return MessageType::MissingTxs;
      if constexpr (std::is_same_v<T, CheckpointRequestData>) return MessageType::CheckpointRequest;
      if constexpr (std::is_same_v<T, CheckpointResponseData>) return MessageType::CheckpointResponse;
      return MessageType::Ping; }, payload);
  }

  auto Connection::to_string() const -> std::string
  {
    std::ostringstream oss;
    oss << "[" << remote_addr.to_string()
        << (is_incoming ? " INC" : " OUT")
        << " peer=" << peer_id
        << " fd=" << socket_fd
        << " state=" << static_cast<int>(state)
        << "]";
    return oss.str();
  }

} // namespace p2p