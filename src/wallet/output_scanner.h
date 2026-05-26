#pragma once

#include "types.h"
#include "account.h"
#include <storage/database.h>
#include <serialization/transaction_types.h>
#include <vector>
#include <span>

namespace wallet
{

  // Output scanner
  //
  // Scans individual blocks for outputs belonging to a wallet.
  // Uses view tags for fast filtering (256x speedup).
  // Handles both legacy KeyOutput and new self-describing output types.

  struct ScanContext
  {
    storage::Database &db;
    const Account &account;
    std::vector<FoundOutput> &results;
    std::mutex &results_mutex;
    std::atomic<uint64_t> &blocks_processed;
  };

  // Scan a single block for wallet outputs
  void scan_single_block(uint32_t height, ScanContext &ctx);

  // Scan a block entry (deserialized block + transactions)
  void scan_block_entry(
      uint32_t height,
      const cn::Block &block,
      const std::vector<cn::Transaction> &transactions,
      ScanContext &ctx);

  // Check if a transaction output belongs to the wallet (full ECDH check)
  [[nodiscard]] auto check_output_ownership(
      const cn::Transaction &tx,
      size_t output_index,
      const crypto::PublicKey &tx_public_key,
      const Account &account) -> std::optional<FoundOutput>;

  // Compute view tag for daemon-side filtering (matches wallet-side tag)
  [[nodiscard]] auto compute_daemon_view_tag(
      const crypto::PublicKey &tx_public_key,
      size_t output_index) -> uint8_t;

  // Sent transaction tracking
  //
  // These functions ensure sent transactions appear in wallet history
  // even though they don't create outputs we own.

  struct SentTransaction
  {
    crypto::Hash tx_hash;
    uint64_t amount_sent = 0;
    uint64_t fee = 0;
    uint64_t timestamp = 0;
    uint32_t block_height = 0; // 0 = unconfirmed
    std::vector<crypto::KeyImage> spent_key_images;
    std::vector<uint64_t> input_amounts;
    std::vector<uint64_t> output_amounts;
    std::string payment_id;
    bool is_deposit = false;
    bool is_fusion = false;
  };

  // Record a sent transaction locally
  void record_sent_transaction(
      const SentTransaction &tx,
      std::vector<SentTransaction> &sent_transactions);

  // Check if a key image belongs to one of our sent transactions
  [[nodiscard]] auto find_sent_by_key_image(
      const crypto::KeyImage &ki,
      const std::vector<SentTransaction> &sent_txs)
      -> const SentTransaction *;

} // namespace wallet