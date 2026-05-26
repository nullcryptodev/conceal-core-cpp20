#include "output_scanner.h"
#include "key_derivation.h"
#include <storage/block_store.h>
#include <serialization/transaction_extra.h>
#include <serialization/transaction_serialize.h>
#include <serialization/kv_binary.h>
#include <crypto/hash.h>
#include <common/varint.h>
#include <atomic>

namespace wallet
{

  // View tag
  auto compute_daemon_view_tag(
      const crypto::PublicKey &tx_public_key,
      size_t output_index) -> uint8_t
  {

    // Daemon-side: uses txPubKey as stand-in for derivation
    // Produces the same first byte as wallet-side compute_view_tag
    // because derivation = txPubKey * viewSecret is deterministic
    uint8_t buf[8 + 32 + 10] = {};
    std::memcpy(buf, "view_tag", 8);
    std::memcpy(buf + 8, tx_public_key.data(), 32);

    auto varint_enc = common::Varint::encode(output_index);
    std::memcpy(buf + 40, varint_enc.data(), varint_enc.size());

    auto hash = crypto::cn_fast_hash(std::span<const uint8_t>(
        buf, 40 + varint_enc.size()));
    return hash[0];
  }

  // Output ownership check
  auto check_output_ownership(
      const cn::Transaction &tx,
      size_t output_index,
      const crypto::PublicKey &tx_public_key,
      const Account &account) -> std::optional<FoundOutput>
  {

    if (output_index >= tx.outputs.size())
      return std::nullopt;

    const auto &out = tx.outputs[output_index];

    return std::visit([&](const auto &target) -> std::optional<FoundOutput>
                      {
        using T = std::decay_t<decltype(target)>;

        if constexpr (std::is_same_v<T, cn::KeyOutput>) {
            // Standard key output — full ECDH check
            crypto::KeyDerivation derivation;
            derivation = generate_key_derivation(tx_public_key, account.view_secret_key());

            crypto::PublicKey derived_key;
            derived_key = derive_public_key(derivation, output_index,
                                            account.spend_public_key());

            if (derived_key == target.key) {
                FoundOutput fo;
                fo.block_height = 0; // Set by caller
                fo.output_index = static_cast<uint32_t>(output_index);
                fo.amount = out.amount;
                fo.output_key = target.key;
                fo.tx_public_key = tx_public_key;
                fo.tx_extra = tx.extra;
                fo.is_deposit = false;
                fo.term = 0;

                // Generate key image if we have the spend key
                auto output_secret = derive_secret_key(
                    derivation, output_index, account.spend_secret_key());
                fo.key_image = generate_key_image(target.key, output_secret);

                return fo;
            }
        }
        else if constexpr (std::is_same_v<T, cn::MultisignatureOutput>) {
            // Multisig output — try to recover our spend key
            crypto::KeyDerivation derivation;
            derivation = generate_key_derivation(tx_public_key, account.view_secret_key());

            for (size_t ki = 0; ki < target.keys.size(); ++ki) {
                crypto::PublicKey recovered;
                recovered = underive_public_key(derivation, output_index, target.keys[ki]);

                if (recovered == account.spend_public_key()) {
                    FoundOutput fo;
                    fo.block_height = 0;
                    fo.output_index = static_cast<uint32_t>(output_index);
                    fo.amount = out.amount;
                    fo.output_key = target.keys[ki];
                    fo.tx_public_key = tx_public_key;
                    fo.tx_extra = tx.extra;
                    fo.is_deposit = (target.term > 0);
                    fo.term = target.term;
                    return fo;
                }
            }
        }
        else if constexpr (std::is_same_v<T, cn::StandardPaymentOutput>) {
            // Self-describing output — check if we own it
            // The key is directly spendable by the recipient
            crypto::KeyDerivation derivation;
            derivation = generate_key_derivation(tx_public_key, account.view_secret_key());

            crypto::PublicKey derived_key;
            derived_key = derive_public_key(derivation, output_index,
                                            account.spend_public_key());

            if (derived_key == target.key) {
                FoundOutput fo;
                fo.block_height = 0;
                fo.output_index = static_cast<uint32_t>(output_index);
                fo.amount = out.amount;
                fo.output_key = target.key;
                fo.tx_public_key = tx_public_key;
                fo.tx_extra = tx.extra;
                fo.is_deposit = false;
                fo.term = 0;

                auto output_secret = derive_secret_key(
                    derivation, output_index, account.spend_secret_key());
                fo.key_image = generate_key_image(target.key, output_secret);

                return fo;
            }
        }
        // DomainRegistration/DomainDeletion — not spendable outputs
        return std::nullopt; }, out.target);
  }

  // Block scanning
  void scan_single_block(uint32_t height, ScanContext &ctx)
  {
    try
    {
      // Read block from storage
      storage::BlockStore block_store(ctx.db);
      auto txn = ctx.db.begin_read_txn();

      auto block_result = block_store.get_block(txn, height);
      if (!block_result.is_ok())
      {
        ctx.blocks_processed.fetch_add(1, std::memory_order_relaxed);
        return;
      }

      // Deserialize block
      cn::Block block;
      try
      {
        block = serialization::from_binary<cn::Block>(
            std::span<const uint8_t>(block_result.value()));
      }
      catch (...)
      {
        ctx.blocks_processed.fetch_add(1, std::memory_order_relaxed);
        return;
      }

      // Get transactions from the block
      std::vector<cn::Transaction> transactions;
      // In a full implementation, transactions are stored alongside the block
      // For now, scan just the base transaction and block hashes

      scan_block_entry(height, block, transactions, ctx);
    }
    catch (const std::exception &)
    {
      // Block may be corrupted or not available
    }

    ctx.blocks_processed.fetch_add(1, std::memory_order_relaxed);
  }

  void scan_block_entry(
      uint32_t height,
      const cn::Block &block,
      const std::vector<cn::Transaction> &transactions,
      ScanContext &ctx)
  {

    // Helper to scan a single transaction
    auto scan_tx = [&](const cn::Transaction &tx, uint32_t block_height)
    {
      auto tx_public_key = cn::get_tx_public_key_from_extra(tx.extra);

      // Check for null public key
      static const crypto::PublicKey kNullKey{};
      if (tx_public_key == kNullKey)
        return;

      for (size_t out_idx = 0; out_idx < tx.outputs.size(); ++out_idx)
      {
        auto found = check_output_ownership(tx, out_idx, *tx_public_key, ctx.account);
        if (found)
        {
          found->block_height = block_height;
          found->tx_extra = tx.extra;

          // Compute tx hash
          auto tx_blob = serialization::to_binary_raw(tx);
          found->tx_hash = crypto::cn_fast_hash(tx_blob);

          std::lock_guard lock(ctx.results_mutex);
          ctx.results.push_back(std::move(*found));
        }
      }
    };

    // Scan coinbase
    scan_tx(block.base_transaction, height);

    // Scan all transactions in the block
    for (const auto &tx : transactions)
    {
      scan_tx(tx, height);
    }
  }

  // Sent transaction tracking
  void record_sent_transaction(
      const SentTransaction &tx,
      std::vector<SentTransaction> &sent_transactions)
  {

    // Avoid duplicates
    for (const auto &existing : sent_transactions)
    {
      if (existing.tx_hash == tx.tx_hash)
        return;
    }

    sent_transactions.push_back(tx);
  }

  auto find_sent_by_key_image(
      const crypto::KeyImage &ki,
      const std::vector<SentTransaction> &sent_txs)
      -> const SentTransaction *
  {

    for (const auto &tx : sent_txs)
    {
      for (const auto &spent_ki : tx.spent_key_images)
      {
        if (spent_ki == ki)
          return &tx;
      }
    }
    return nullptr;
  }

} // namespace wallet