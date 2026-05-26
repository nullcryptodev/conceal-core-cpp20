#include "sync_client.h"
#include <storage/block_store.h>
#include <serialization/raw_binary.h>
#include <serialization/transaction_serialize.h>
#include <serialization/transaction_extra.h>
#include <consensus/rules.h>
#include <crypto/hash.h>
#include <algorithm>
#include <spdlog/spdlog.h>

namespace p2p
{

  SyncClient::SyncClient(Node &node,
                         storage::Database &db,
                         consensus::BlockValidator &block_validator,
                         consensus::TxValidator &tx_validator,
                         mempool::TxPool &tx_pool)
      : node_(node), db_(db), block_validator_(block_validator), tx_validator_(tx_validator), tx_pool_(tx_pool)
  {
    node_.set_message_handler([this](uint64_t conn_id, const Message &msg)
                              { on_message(conn_id, msg); });
    node_.set_connection_handler([this](uint64_t conn_id, bool connected)
                                 { on_connection(conn_id, connected); });
  }

  void SyncClient::init_genesis_block()
  {
    constexpr std::string_view kGenesisCoinbaseHex =
        "010a01ff0001c096b102029b2e4c0281c0b02e7c53291a94d1d0cbff8883f8024f5142ee494ffbbd08807121017d6775185749e95ac2d70cae3f29e0e46f430ab648abbe9fdc61d8e7437c60f8";

    constexpr std::string_view kExpectedGenesisHashHex =
        "b9dc432e56e37b52771970ce014dd23fda517cfd4fc5a9b296f1954b7d4505de";

    auto coinbase_blob = common::Hex::decode(kGenesisCoinbaseHex);
    if (!coinbase_blob)
    {
      spdlog::error("Failed to decode genesis coinbase hex");
      return;
    }

    cn::Block genesis;
    genesis.major_version = 1;
    genesis.minor_version = 0;
    genesis.timestamp = 1527078920;
    genesis.previous_block_hash = crypto::Hash{};
    genesis.nonce = 10000;
    genesis.base_transaction = serialization::from_raw_binary<cn::Transaction>(
        std::span<const uint8_t>(coinbase_blob->data(), coinbase_blob->size()));

    auto serialized = serialization::to_raw_binary(genesis);

    auto expected_hash = crypto::Hash::from_hex(kExpectedGenesisHashHex);
    if (!expected_hash)
    {
      spdlog::error("Failed to decode expected genesis hash");
      return;
    }

    crypto::Hash genesis_hash = *expected_hash;
    spdlog::info("Using genesis hash: {}", genesis_hash.to_hex());

    storage::BlockHeaderRecord header;
    header.major_version = genesis.major_version;
    header.minor_version = genesis.minor_version;
    header.timestamp = genesis.timestamp;
    header.previous_block_hash = genesis.previous_block_hash;
    header.nonce = genesis.nonce;
    header.height = 0;

    auto txn = db_.begin_write_txn();
    storage::BlockStore store(db_);
    if (store.push_block(txn, 0, genesis_hash, serialized, header).is_ok())
    {
      txn.commit();
      spdlog::info("Genesis block created successfully");
    }
    else
    {
      spdlog::error("Failed to create genesis block");
    }
  }

  auto SyncClient::start() -> common::Result<void>
  {
    running_ = true;

    {
      auto txn = db_.begin_read_txn();
      storage::BlockStore store(db_);
      our_height_ = store.find_contiguous_top(txn);
      cached_contiguous_top_ = our_height_.load();
      spdlog::info("SyncClient starting from height {}", our_height_.load());

      auto genesis_result = store.get_hash_at_height(txn, 0);
      if (!genesis_result && our_height_.load() == 0)
      {
        spdlog::info("No genesis block found, initializing...");
        txn.abort();
        init_genesis_block();

        auto new_txn = db_.begin_read_txn();
        storage::BlockStore new_store(db_);
        our_height_ = new_store.find_contiguous_top(new_txn);
        cached_contiguous_top_ = our_height_.load();
        spdlog::info("After genesis init, height: {}", our_height_.load());
        genesis_result = new_store.get_hash_at_height(new_txn, 0);
      }

      if (genesis_result)
      {
        spdlog::info("Genesis hash from DB: {}", genesis_result.value().to_hex());

        static const uint8_t expected_genesis_bytes[32] = {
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
        crypto::Hash expected_genesis{};
        std::memcpy(expected_genesis.data(), expected_genesis_bytes, 32);

        if (genesis_result.value() != expected_genesis)
        {
          spdlog::error("Genesis hash mismatch! DB: {} Expected: {}",
                        genesis_result.value().to_hex(),
                        expected_genesis.to_hex());
        }
        else
        {
          spdlog::info("Genesis hash verified correctly");
        }
      }

      node_.set_current_height(our_height_.load());

      spdlog::info("Loading all block hashes from 0 to {} into memory", our_height_.load());

      for (uint32_t i = 0; i <= our_height_.load(); ++i)
      {
        auto hash = store.get_hash_at_height(txn, i);
        if (hash)
        {
          known_blocks_[hash.value()] = i;
        }
        else
        {
          spdlog::warn("Hash missing at height {}, stopping load at {}", i, i - 1);
          break;
        }
      }

      spdlog::info("Loaded {} block hashes into memory", known_blocks_.size());
    }

    last_sync_activity_ = std::chrono::steady_clock::now();
    sync_state_ = SyncState::Idle;

    return common::Result<void>::ok();
  }

  void SyncClient::stop()
  {
    running_ = false;
  }

  auto SyncClient::is_synchronized() const -> bool
  {
    return synchronized_;
  }

  auto SyncClient::get_peer_count() const -> size_t
  {
    return node_.connection_count();
  }

  auto SyncClient::get_top_block_hash() const -> std::optional<crypto::Hash>
  {
    return get_block_hash(our_height_.load());
  }

  auto SyncClient::has_pending_chain_request() const -> bool
  {
    return waiting_for_chain_response_;
  }

  auto SyncClient::last_chain_request_time() const -> std::chrono::steady_clock::time_point
  {
    return last_chain_request_;
  }

  void SyncClient::retry_chain_request()
  {
    if (waiting_for_chain_response_)
    {
      waiting_for_chain_response_ = false;
      spdlog::warn("Retrying chain request to all peers");
      check_sync_needed();
    }
  }

  void SyncClient::send_keep_alive_to_peers()
  {
    if (!running_)
      return;
    TimedSyncRequest req;
    req.sync_data.current_height = our_height_.load();
    node_.broadcast(Message{MessageType::TimedSync, req});
  }

  void SyncClient::check_sync_needed()
  {
    if (!running_)
      return;

    if (waiting_for_chain_response_ || downloading_blocks_)
      return;

    auto conn_ids = node_.get_all_connection_ids();
    if (conn_ids.empty())
    {
      spdlog::debug("No connected peers to sync from");
      return;
    }

    uint32_t best_height = 0;
    uint64_t best_peer = 0;

    for (uint64_t conn_id : conn_ids)
    {
      uint32_t h = node_.get_connection_peer_height(conn_id);
      if (h > best_height)
      {
        best_height = h;
        best_peer = conn_id;
      }
    }

    if (best_height > our_height_.load())
    {
      waiting_for_chain_response_ = true;
      last_chain_request_ = std::chrono::steady_clock::now();
      sync_state_ = SyncState::RequestingChain;
      active_sync_peer_ = best_peer;

      spdlog::info("Requesting chain from peer {} (best height={}, our height={})",
                   best_peer, best_height, our_height_.load());

      request_chain(best_peer);
    }
  }

  void SyncClient::rotate_sync_peer()
  {
    std::lock_guard lock(sync_peer_mutex_);
    waiting_for_chain_response_ = false;
    downloading_blocks_ = false;
    responded_to_peer_request_ = false;
    pending_chain_ids_.clear();
    pending_chain_offset_ = 0;
    active_sync_peer_ = 0;
    sync_state_ = SyncState::Idle;
    spdlog::debug("Sync state reset, will request from all connected peers");
  }

  void SyncClient::on_connection(uint64_t conn_id, bool connected)
  {
    if (connected)
    {
      spdlog::debug("Peer connected (id: {}), total peers: {}", conn_id, get_peer_count());

      if (!waiting_for_chain_response_ && !downloading_blocks_ && our_height_.load() < peer_height_.load())
      {
        check_sync_needed();
      }
    }
    else
    {
      spdlog::debug("Peer disconnected (id: {}), total peers: {}", conn_id, get_peer_count());
      chain_requested_.erase(conn_id);
    }
  }

  void SyncClient::on_message(uint64_t conn_id, const Message &msg)
  {
    last_sync_activity_ = std::chrono::steady_clock::now();

    std::visit([this, conn_id](const auto &payload)
               {
                 using T = std::decay_t<decltype(payload)>;
                 if constexpr (std::is_same_v<T, HandshakeRequest>)
                   handle_handshake(conn_id, payload);
                 else if constexpr (std::is_same_v<T, HandshakeResponse>)
                   handle_handshake_response(conn_id, payload);
                 else if constexpr (std::is_same_v<T, TimedSyncRequest>)
                   handle_timed_sync(conn_id, payload);
                 else if constexpr (std::is_same_v<T, TimedSyncResponse>)
                   handle_timed_sync_response(conn_id, payload);
                 else if constexpr (std::is_same_v<T, NewBlockRequest>)
                   handle_new_block(conn_id, payload);
                 else if constexpr (std::is_same_v<T, NewTransactionRequest>)
                   handle_new_transaction(conn_id, payload);
                 else if constexpr (std::is_same_v<T, GetObjectsRequest>)
                   handle_get_objects(conn_id, payload);
                 else if constexpr (std::is_same_v<T, ObjectsResponseData>)
                   handle_objects_response(conn_id, payload);
                 else if constexpr (std::is_same_v<T, ChainRequestData>)
                   handle_chain_request(conn_id, payload);
                 else if constexpr (std::is_same_v<T, ChainResponseData>)
                   handle_chain_response(conn_id, payload);
                 else if constexpr (std::is_same_v<T, NewLiteBlockRequest>)
                   handle_new_lite_block(conn_id, payload);
                 else if constexpr (std::is_same_v<T, MissingTxsRequest>)
                   handle_missing_txs(conn_id, payload);
                 else if constexpr (std::is_same_v<T, CheckpointRequestData>)
                   handle_checkpoint_request(conn_id, payload);
                 else if constexpr (std::is_same_v<T, CheckpointResponseData>)
                   handle_checkpoint_response(conn_id, payload); },
               msg.payload);
  }

  void SyncClient::handle_handshake(uint64_t conn_id, const HandshakeRequest &req)
  {
    peer_height_ = req.sync_data.current_height;
    spdlog::debug("Handshake from peer {}: height {}", conn_id, peer_height_.load());
    node_.set_peer_height(conn_id, req.sync_data.current_height);

    HandshakeResponse resp;
    resp.node_data = node_.get_node_data();
    resp.sync_data.current_height = our_height_.load();
    resp.peer_list = node_.get_peer_list();

    node_.send(conn_id, Message{MessageType::Handshake, resp});
    node_.flush_write_queue(conn_id);
    node_.merge_peer_list(resp.peer_list);

    if (!waiting_for_chain_response_ && !downloading_blocks_ && req.sync_data.current_height > our_height_.load())
    {
      send_keep_alive(conn_id);
      check_sync_needed();
    }
  }

  void SyncClient::handle_handshake_response(uint64_t conn_id, const HandshakeResponse &resp)
  {
    peer_height_ = resp.sync_data.current_height;
    spdlog::debug("Handshake response from peer {}: height {}", conn_id, peer_height_.load());
    node_.merge_peer_list(resp.peer_list);
    node_.set_peer_height(conn_id, resp.sync_data.current_height);

    if (!waiting_for_chain_response_ && !downloading_blocks_ && resp.sync_data.current_height > our_height_.load())
    {
      sync_state_ = SyncState::Idle;
      check_sync_needed();
    }
  }

  void SyncClient::send_keep_alive(uint64_t conn_id)
  {
    TimedSyncResponse timed_resp;
    timed_resp.local_time = static_cast<uint64_t>(time(nullptr));
    timed_resp.sync_data.current_height = our_height_.load();
    timed_resp.peer_list = node_.get_peer_list();
    node_.send(conn_id, Message{MessageType::TimedSync, timed_resp});
    node_.flush_write_queue(conn_id);
  }

  void SyncClient::handle_timed_sync(uint64_t conn_id, const TimedSyncRequest &req)
  {
    spdlog::debug("TimedSync from peer {}: height {}", conn_id, req.sync_data.current_height);

    TimedSyncResponse resp;
    resp.local_time = static_cast<uint64_t>(time(nullptr));
    resp.sync_data.current_height = our_height_.load();
    resp.peer_list = node_.get_peer_list();
    node_.send(conn_id, Message{MessageType::TimedSync, resp});
    node_.flush_write_queue(conn_id);

    if (sync_state_ == SyncState::AwaitingPeerRequest)
    {
      spdlog::info("Peer sent TimedSync instead of ChainRequest, proceeding with our request");
      sync_state_ = SyncState::Idle;
      check_sync_needed();
    }
  }

  void SyncClient::handle_timed_sync_response(uint64_t, const TimedSyncResponse &resp)
  {
    node_.merge_peer_list(resp.peer_list);
  }

  void SyncClient::handle_new_block(uint64_t conn_id, const NewBlockRequest &req)
  {
    auto data = std::span<const uint8_t>(
        reinterpret_cast<const uint8_t *>(req.block.block.data()),
        req.block.block.size());
    auto hash = crypto::cn_fast_hash(data);
    process_new_block(req.block.block, hash);
    if (req.hop < 10)
    {
      NewBlockRequest relay = req;
      relay.hop++;
      node_.broadcast(Message{MessageType::NewBlock, relay}, conn_id);
    }
  }

  void SyncClient::handle_new_transaction(uint64_t conn_id, const NewTransactionRequest &req)
  {
    for (const auto &tx_blob : req.transactions)
      process_new_transaction(tx_blob);
    node_.broadcast(Message{MessageType::NewTransaction, req}, conn_id);
  }

  void SyncClient::handle_get_objects(uint64_t conn_id, const GetObjectsRequest &req)
  {
    ObjectsResponseData resp;
    for (const auto &hash : req.blocks)
    {
      auto block = get_block(hash);
      if (block)
      {
        BlockCompleteEntry entry;
        entry.block = std::string(reinterpret_cast<const char *>(block->data()), block->size());
        resp.blocks.push_back(entry);
      }
      else
        resp.missed_ids.push_back(hash);
    }

    for (const auto &hash : req.transactions)
    {
      auto *tx = tx_pool_.get_tx(hash);
      if (tx)
        resp.transactions.push_back(
            std::string(reinterpret_cast<const char *>(tx->serialized_tx.data()),
                        tx->serialized_tx.size()));
      else
        resp.missed_ids.push_back(hash);
    }

    resp.current_height = our_height_.load();
    node_.send(conn_id, Message{MessageType::ObjectsResponse, resp});
    node_.flush_write_queue(conn_id);
  }

  void SyncClient::handle_objects_response(uint64_t conn_id, const ObjectsResponseData &resp)
  {
    spdlog::info("ObjectsResponse: {} blocks, {} transactions", resp.blocks.size(), resp.transactions.size());

    size_t block_count = resp.blocks.size();

    for (size_t i = 0; i < resp.blocks.size() && i < pending_block_ids_.size(); ++i)
      process_new_block(resp.blocks[i].block, pending_block_ids_[i]);
    pending_block_ids_.clear();

    for (const auto &tx_blob : resp.transactions)
      process_new_transaction(tx_blob);

    downloading_blocks_ = false;

    if (block_count > 0)
    {
      spdlog::info("Processed {} blocks from peer {}, height now {}", block_count, conn_id, our_height_.load());
      if (our_height_.load() < peer_height_.load())
      {
        pending_chain_offset_ += block_count;
        request_next_batch(conn_id);
      }
      else
      {
        waiting_for_chain_response_ = false;
        sync_state_ = SyncState::Synchronized;
        spdlog::info("Sync complete! Our height: {}, Peer height: {}", our_height_.load(), peer_height_.load());
        synchronized_ = true;
      }
    }
    else
    {
      waiting_for_chain_response_ = false;
      sync_state_ = SyncState::Idle;
    }
  }

  void SyncClient::handle_chain_request(uint64_t conn_id, const ChainRequestData &req)
  {
    spdlog::debug("ChainRequest from peer {}: {} block IDs", conn_id, req.block_ids.size());

    send_keep_alive(conn_id);

    ChainResponseData resp;
    resp.total_height = our_height_.load();

    if (!req.block_ids.empty())
    {
      uint32_t best_match = 0;

      for (const auto &remote_hash : req.block_ids)
      {
        auto height = get_height_from_hash(remote_hash);
        if (height)
        {
          uint32_t h = height.value();
          if (h + 1 > best_match && h < our_height_.load())
          {
            best_match = h + 1;
          }
        }
      }

      resp.start_height = best_match;

      const uint32_t MAX_BLOCKS = 128;
      for (uint32_t i = resp.start_height; i <= our_height_.load() && resp.block_ids.size() < MAX_BLOCKS; ++i)
      {
        auto hash = get_block_hash(i);
        if (hash)
          resp.block_ids.push_back(hash.value());
      }
    }

    spdlog::debug("ChainRequest reply: sending to peer {}, start_height={}, total_height={}, blocks={}",
                  conn_id, resp.start_height, resp.total_height, resp.block_ids.size());
    auto result = node_.send(conn_id, Message{MessageType::ChainResponse, resp});
    node_.flush_write_queue(conn_id);
    if (!result.is_ok())
    {
      spdlog::error("Failed to send ChainResponse to peer {}: {}", conn_id, result.error());
    }

    if (sync_state_ == SyncState::AwaitingPeerRequest)
    {
      responded_to_peer_request_ = true;
      sync_state_ = SyncState::RespondingToPeer;
      spdlog::debug("Responded to peer {} ChainRequest, will now send our request", conn_id);

      sync_state_ = SyncState::Idle;
      check_sync_needed();
    }
  }

  void SyncClient::handle_chain_response(uint64_t conn_id, const ChainResponseData &resp)
  {
    send_keep_alive(conn_id);

    spdlog::info("ChainResponse from peer {}: total_height={}, start_height={}, block_ids={}",
                 conn_id, resp.total_height, resp.start_height, resp.block_ids.size());

    if (downloading_blocks_)
    {
      spdlog::debug("Ignoring ChainResponse from peer {} - already downloading", conn_id);
      return;
    }

    if (!waiting_for_chain_response_)
    {
      spdlog::debug("Ignoring ChainResponse from peer {} - not waiting", conn_id);
      return;
    }

    waiting_for_chain_response_ = false;
    peer_height_ = resp.total_height;

    size_t first_missing_idx = resp.block_ids.size();
    for (size_t i = 0; i < resp.block_ids.size(); ++i)
    {
      if (!has_block(resp.block_ids[i]))
      {
        first_missing_idx = i;
        break;
      }
    }

    if (first_missing_idx == 0)
    {
      first_missing_idx = 1;
    }

    if (first_missing_idx < resp.block_ids.size())
    {
      active_sync_peer_ = conn_id;
      pending_chain_ids_ = resp.block_ids;
      pending_chain_offset_ = first_missing_idx;

      size_t batch_size = std::min(size_t(128), resp.block_ids.size() - first_missing_idx);
      std::vector<crypto::Hash> needed(
          resp.block_ids.begin() + static_cast<long>(first_missing_idx),
          resp.block_ids.begin() + static_cast<long>(first_missing_idx + batch_size));
      spdlog::info("Requesting {} blocks from peer {} (starting at index {})",
                   needed.size(), conn_id, first_missing_idx);
      downloading_blocks_ = true;
      sync_state_ = SyncState::DownloadingBlocks;

      pending_block_ids_ = needed;

      GetObjectsRequest req;
      req.blocks = std::move(needed);
      node_.send(conn_id, Message{MessageType::GetObjects, req});
      node_.flush_write_queue(conn_id);
    }
    else if (our_height_.load() < peer_height_.load())
    {
      spdlog::info("Have all blocks from this response, requesting next chain batch");
      sync_state_ = SyncState::RequestingChain;
      request_chain(conn_id);
    }
    else
    {
      spdlog::info("Sync complete! Our height: {}, Peer height: {}", our_height_.load(), peer_height_.load());
      synchronized_ = true;
      sync_state_ = SyncState::Synchronized;
    }
  }

  void SyncClient::handle_new_lite_block(uint64_t conn_id, const NewLiteBlockRequest &req)
  {
    if (req.hop < 10)
    {
      NewLiteBlockRequest relay = req;
      relay.hop++;
      node_.broadcast(Message{MessageType::NewLiteBlock, relay}, conn_id);
    }
  }

  void SyncClient::handle_missing_txs(uint64_t conn_id, const MissingTxsRequest &req)
  {
    ObjectsResponseData resp;
    for (const auto &hash : req.missing_txs)
    {
      auto *tx = tx_pool_.get_tx(hash);
      if (tx)
        resp.transactions.push_back(
            std::string(reinterpret_cast<const char *>(tx->serialized_tx.data()),
                        tx->serialized_tx.size()));
    }
    resp.current_height = our_height_.load();
    node_.send(conn_id, Message{MessageType::ObjectsResponse, resp});
    node_.flush_write_queue(conn_id);
  }

  void SyncClient::handle_checkpoint_request(uint64_t conn_id, const CheckpointRequestData &)
  {
    CheckpointResponseData resp;
    node_.send(conn_id, Message{MessageType::CheckpointResponse, resp});
    node_.flush_write_queue(conn_id);
  }

  void SyncClient::handle_checkpoint_response(uint64_t, const CheckpointResponseData &)
  {
  }

  std::vector<crypto::Hash> SyncClient::build_sparse_chain() const
  {
    std::vector<crypto::Hash> sparse;
    uint32_t height = our_height_.load();

    auto genesis = get_block_hash(0);
    if (genesis)
      sparse.push_back(*genesis);

    if (height == 0)
      return sparse;

    uint32_t start = height > 10 ? height - 10 : 0;
    for (uint32_t i = start; i <= height; ++i)
    {
      auto hash = get_block_hash(i);
      if (hash)
        sparse.push_back(*hash);
    }

    return sparse;
  }

  void SyncClient::request_chain(uint64_t conn_id)
  {
    send_keep_alive(conn_id);

    ChainRequestData req;
    req.block_ids = build_sparse_chain();

    spdlog::info("Sending ChainRequest to peer {} with {} block IDs", conn_id, req.block_ids.size());
    if (!req.block_ids.empty())
    {
      spdlog::debug("  First hash: {}", req.block_ids[0].to_hex().substr(0, 16));
      spdlog::debug("  Last hash:  {}", req.block_ids.back().to_hex().substr(0, 16));
    }

    node_.send(conn_id, Message{MessageType::ChainRequest, req});
    node_.flush_write_queue(conn_id);
  }

  void SyncClient::request_next_batch(uint64_t conn_id)
  {
    if (pending_chain_offset_ < pending_chain_ids_.size())
    {
      size_t batch_size = std::min(size_t(128), pending_chain_ids_.size() - pending_chain_offset_);
      std::vector<crypto::Hash> needed(
          pending_chain_ids_.begin() + static_cast<long>(pending_chain_offset_),
          pending_chain_ids_.begin() + static_cast<long>(pending_chain_offset_ + batch_size));

      spdlog::info("Requesting next {} blocks from peer {} (offset {})",
                   needed.size(), conn_id, pending_chain_offset_);
      downloading_blocks_ = true;
      sync_state_ = SyncState::DownloadingBlocks;

      pending_block_ids_ = needed;

      GetObjectsRequest req;
      req.blocks = std::move(needed);
      node_.send(conn_id, Message{MessageType::GetObjects, req});
      node_.flush_write_queue(conn_id);
    }
    else
    {
      spdlog::info("Batch complete, requesting next chain from peer {}", conn_id);
      pending_chain_ids_.clear();
      pending_chain_offset_ = 0;
      sync_state_ = SyncState::RequestingChain;
      waiting_for_chain_response_ = true;
      request_chain(conn_id);
    }
  }

  auto SyncClient::get_block_hash(uint32_t height) const -> std::optional<crypto::Hash>
  {
    auto txn = db_.begin_read_txn();
    storage::BlockStore store(db_);
    auto result = store.get_hash_at_height(txn, height);
    if (result)
      return result.value();
    return std::nullopt;
  }

  auto SyncClient::get_height_from_hash(const crypto::Hash &hash) const -> std::optional<uint32_t>
  {
    auto it = known_blocks_.find(hash);
    if (it != known_blocks_.end())
      return it->second;
    return std::nullopt;
  }

  auto SyncClient::has_block(const crypto::Hash &hash) const -> bool
  {
    return known_blocks_.find(hash) != known_blocks_.end();
  }

  auto SyncClient::get_block(const crypto::Hash &hash) const -> std::optional<std::vector<uint8_t>>
  {
    auto height = get_height_from_hash(hash);
    if (!height)
      return std::nullopt;

    auto txn = db_.begin_read_txn();
    storage::BlockStore store(db_);
    auto b_result = store.get_block(txn, height.value());
    if (b_result)
      return b_result.value();
    return std::nullopt;
  }

  void SyncClient::update_contiguous_top(uint32_t new_height)
  {
    if (new_height == cached_contiguous_top_.load() + 1)
    {
      cached_contiguous_top_ = new_height;
    }
    else if (new_height > cached_contiguous_top_.load() + 1)
    {
      if (new_height - cached_contiguous_top_.load() < 1000)
      {
        auto txn = db_.begin_read_txn();
        storage::BlockStore store(db_);
        cached_contiguous_top_ = store.find_contiguous_top(txn);
      }
      else
      {
        cached_contiguous_top_ = new_height;
      }
    }
  }

  uint32_t SyncClient::find_contiguous_top_cached() const
  {
    return cached_contiguous_top_.load();
  }

  void SyncClient::send_pending_chain_request()
  {
    if (sync_state_ == SyncState::Idle && peer_height_ > our_height_.load())
    {
      check_sync_needed();
    }
  }

  void SyncClient::process_new_block(const std::string &serialized_block, const crypto::Hash &expected_hash)
  {
    auto data = std::span<const uint8_t>(
        reinterpret_cast<const uint8_t *>(serialized_block.data()),
        serialized_block.size());

    cn::Block block = serialization::from_raw_binary<cn::Block>(data);
    auto hash = expected_hash;

    if (known_blocks_.find(hash) != known_blocks_.end())
      return;

    uint32_t height = 0;
    if (!block.base_transaction.inputs.empty() &&
        std::holds_alternative<cn::BaseInput>(block.base_transaction.inputs[0]))
      height = std::get<cn::BaseInput>(block.base_transaction.inputs[0]).block_index;

    if (height == 0)
    {
      spdlog::debug("Skipping genesis block from network");
      return;
    }

    consensus::BlockValidationContext ctx;
    ctx.height = height;
    ctx.timestamp = static_cast<uint64_t>(time(nullptr));

    ctx.already_generated_coins = 0;
    if (height > 0)
    {
      auto txn = db_.begin_read_txn();
      storage::BlockStore store(db_);
      auto prev_header = store.get_header(txn, height - 1);
      if (prev_header.is_ok())
      {
        ctx.already_generated_coins = prev_header.value().already_generated_coins;
      }
    }

    {
      auto txn = db_.begin_read_txn();
      storage::BlockStore store(db_);
      uint32_t start = height > 60 ? height - 60 : 0;
      for (uint32_t h = start; h < height; ++h)
      {
        auto hdr = store.get_header(txn, h);
        if (hdr.is_ok())
          ctx.recent_timestamps.push_back(hdr.value().timestamp);
      }
    }

    auto result = block_validator_.validate_block(block, ctx);
    if (!result)
    {
      spdlog::warn("Block {} (height {}) validation failed: {}",
                   hash.to_hex().substr(0, 16), height, result.error());
      return;
    }

    known_blocks_[hash] = height;

    storage::BlockHeaderRecord header;
    header.major_version = block.major_version;
    header.minor_version = block.minor_version;
    header.timestamp = block.timestamp;
    header.previous_block_hash = block.previous_block_hash;
    header.nonce = block.nonce;
    header.height = height;
    header.already_generated_coins = ctx.already_generated_coins;

    storage::BlockStore store(db_);
    auto txn = db_.begin_write_txn();
    if (store.push_block(txn, height, hash, data, header).is_ok())
    {
      txn.commit();
      spdlog::info("Synced block {} (height {})", hash.to_hex().substr(0, 16), height);

      if (height > our_height_.load())
      {
        our_height_ = height;
        update_contiguous_top(height);
      }

      synchronized_ = false;
    }
  }

  void SyncClient::process_new_transaction(const std::string &serialized_tx)
  {
    std::vector<uint8_t> tx_data(
        reinterpret_cast<const uint8_t *>(serialized_tx.data()),
        reinterpret_cast<const uint8_t *>(serialized_tx.data()) + serialized_tx.size());
    auto result = tx_pool_.add_tx(std::move(tx_data), static_cast<uint64_t>(time(nullptr)));
    if (!result)
      spdlog::debug("Failed to add transaction: {}", result.error());
  }

  auto SyncClient::send_to_peer(uint64_t conn_id, const Message &msg) -> common::Result<void>
  {
    return node_.send(conn_id, msg);
  }

  auto SyncClient::broadcast_to_all(const Message &msg) -> void
  {
    node_.broadcast(msg);
  }

} // namespace p2p