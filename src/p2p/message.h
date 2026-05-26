#pragma once

#include <crypto/types.h>
#include <serialization/transaction_types.h>
#include <cstdint>
#include <vector>
#include <string>
#include <variant>
#include <span>
#include <optional>

namespace p2p
{

  // Wire message types
  //
  // Command IDs match the legacy Levin protocol numbering.
  // Requests and responses share the same ID — the Levin frame
  // flags distinguish between them.

  enum class MessageType : uint32_t
  {
    // P2P control
    Handshake = 1001,
    TimedSync = 1002,
    Ping = 1003,

    // Blockchain
    NewBlock = 2001,
    NewTransaction = 2002,
    GetObjects = 2003,
    ObjectsResponse = 2004,
    ChainRequest = 2006,
    ChainResponse = 2007,
    TxPoolRequest = 2008,
    NewLiteBlock = 2009,
    MissingTxs = 2010,
    CheckpointRequest = 2011,
    CheckpointResponse = 2012,
  };

  // Network address
  struct NetworkAddress
  {
    uint32_t ip = 0;   // Network byte order
    uint32_t port = 0; // uint32_t — wire compatible with legacy

    [[nodiscard]] auto to_string() const -> std::string;
    [[nodiscard]] static auto from_string(const std::string &str) -> NetworkAddress;

    auto operator<=>(const NetworkAddress &) const = default;
  };

  // Node identity (sent in handshake)
  //
  // Serialization order: network_id, version, peer_id, local_time, my_port.
  struct NodeData
  {
    uint8_t network_id[16]; // Chain network ID (prevent cross-chain connections)
    uint8_t protocol_version;
    uint64_t peer_id;
    uint64_t local_time;
    uint32_t port; // uint32_t — wire compatible with legacy

    static auto make(uint64_t peer_id, uint32_t port, bool testnet) -> NodeData;

    auto operator==(const NodeData &) const -> bool = default;
  };

  // Sync state (exchanged in handshake/sync)
  struct SyncData
  {
    uint32_t current_height;
    crypto::Hash top_block_hash;

    auto operator==(const SyncData &) const -> bool = default;
  };

  // Peer list entry
  //
  // Matches legacy PeerlistEntry: NetworkAddress(8) + id(8) + last_seen(8) = 24 bytes.
  struct PeerEntry
  {
    NetworkAddress address;
    uint64_t peer_id;
    uint64_t last_seen; // Unix timestamp

    auto operator==(const PeerEntry &) const -> bool = default;
  };

  // Block complete entry
  struct BlockCompleteEntry
  {
    std::string block;                     // Serialized block (raw bytes)
    std::vector<std::string> transactions; // Serialized transactions

    auto operator==(const BlockCompleteEntry &) const -> bool = default;
  };

  // Concrete message payloads
  struct HandshakeRequest
  {
    NodeData node_data;
    SyncData sync_data;

    auto operator==(const HandshakeRequest &) const -> bool = default;
  };

  struct HandshakeResponse
  {
    NodeData node_data;
    SyncData sync_data;
    std::vector<PeerEntry> peer_list;

    auto operator==(const HandshakeResponse &) const -> bool = default;
  };

  struct TimedSyncRequest
  {
    SyncData sync_data;

    auto operator==(const TimedSyncRequest &) const -> bool = default;
  };

  struct TimedSyncResponse
  {
    uint64_t local_time;
    SyncData sync_data;
    std::vector<PeerEntry> peer_list;

    auto operator==(const TimedSyncResponse &) const -> bool = default;
  };

  struct PingRequest
  {
    // Empty — just connectivity check
    auto operator==(const PingRequest &) const -> bool = default;
  };

  struct PongResponse
  {
    std::string status; // "OK"
    uint64_t peer_id;

    auto operator==(const PongResponse &) const -> bool = default;
  };

  struct NewBlockRequest
  {
    BlockCompleteEntry block;
    uint32_t current_height;
    uint32_t hop; // Propagation hop count

    auto operator==(const NewBlockRequest &) const -> bool = default;
  };

  struct NewTransactionRequest
  {
    std::vector<std::string> transactions; // Serialized transactions

    auto operator==(const NewTransactionRequest &) const -> bool = default;
  };

  struct GetObjectsRequest
  {
    std::vector<crypto::Hash> transactions;
    std::vector<crypto::Hash> blocks;

    auto operator==(const GetObjectsRequest &) const -> bool = default;
  };

  struct ObjectsResponseData
  {
    std::vector<std::string> transactions;  // Serialized txs
    std::vector<BlockCompleteEntry> blocks; // Serialized blocks + txs
    std::vector<crypto::Hash> missed_ids;   // Not found
    uint32_t current_height;

    auto operator==(const ObjectsResponseData &) const -> bool = default;
  };

  struct ChainRequestData
  {
    std::vector<crypto::Hash> block_ids; // Sparse list: first 10 sequential, then pow2 gaps

    auto operator==(const ChainRequestData &) const -> bool = default;
  };

  struct ChainResponseData
  {
    uint32_t start_height;
    uint32_t total_height;
    std::vector<crypto::Hash> block_ids;

    auto operator==(const ChainResponseData &) const -> bool = default;
  };

  struct NewLiteBlockRequest
  {
    std::string block; // Block header + coinbase only
    uint32_t current_height;
    uint32_t hop;

    auto operator==(const NewLiteBlockRequest &) const -> bool = default;
  };

  struct MissingTxsRequest
  {
    crypto::Hash block_hash;
    uint32_t current_height;
    std::vector<crypto::Hash> missing_txs;

    auto operator==(const MissingTxsRequest &) const -> bool = default;
  };

  struct CheckpointRequestData
  {
    uint32_t start_height;
    uint32_t end_height; // 0 = all
    crypto::Hash tip_hash;

    auto operator==(const CheckpointRequestData &) const -> bool = default;
  };

  struct CheckpointResponseData
  {
    std::vector<uint32_t> heights;
    std::vector<crypto::Hash> block_hashes;

    auto operator==(const CheckpointResponseData &) const -> bool = default;
  };

  // Variant message type
  using MessagePayload = std::variant<
      HandshakeRequest,
      HandshakeResponse,
      TimedSyncRequest,
      TimedSyncResponse,
      PingRequest,
      PongResponse,
      NewBlockRequest,
      NewTransactionRequest,
      GetObjectsRequest,
      ObjectsResponseData,
      ChainRequestData,
      ChainResponseData,
      NewLiteBlockRequest,
      MissingTxsRequest,
      CheckpointRequestData,
      CheckpointResponseData>;

  // Wire message
  struct Message
  {
    MessageType type;
    MessagePayload payload;

    // Serialize to wire format (raw positional binary — legacy compatible)
    [[nodiscard]] auto serialize() const -> std::vector<uint8_t>;

    // Deserialize from wire format (caller must set type from frame header)
    [[nodiscard]] static auto deserialize(std::span<const uint8_t> data, MessageType type)
        -> std::optional<Message>;

    // Deserialize from wire format with frame flags (distinguishes request/response for shared command IDs)
    [[nodiscard]] static auto deserialize(std::span<const uint8_t> data, MessageType type, bool is_request)
        -> std::optional<Message>;
  };

  // Type-to-command mapping
  [[nodiscard]] auto get_message_type(const MessagePayload &payload) -> MessageType;

} // namespace p2p