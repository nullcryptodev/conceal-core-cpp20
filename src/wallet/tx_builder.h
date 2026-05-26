#pragma once

#include "types.h"
#include "account.h"
#include "output_selector.h"
#include "output_scanner.h"
#include <serialization/transaction_types.h>
#include <common/result.h>
#include <vector>
#include <string>
#include <optional>

namespace wallet
{

  // Transaction builder
  //
  // Constructs a valid transaction from owned outputs.
  // Handles:
  //   - Ring signature construction
  //   - Output creation (standard + multisig)
  //   - Encrypted messages
  //   - Change output generation
  //   - Fee calculation
  //   - Sent transaction tracking

  struct TxBuildInput
  {
    OwnedOutput owned_output;
    std::vector<crypto::PublicKey> decoy_keys; // Ring members
    size_t real_output_index;                  // Index of our output in the ring
  };

  struct TxBuildOutput
  {
    uint64_t amount;
    cn::AccountPublicAddress recipient;
  };

  struct TxBuildResult
  {
    cn::Transaction transaction;
    crypto::Hash tx_hash;
    crypto::Hash tx_prefix_hash;
    uint64_t fee = 0;
    uint64_t total_sent = 0; // Total amount sent (excluding change)
    std::vector<crypto::KeyImage> spent_key_images;

    // Sent transaction record for wallet history
    SentTransaction sent_record;
  };

  class TxBuilder
  {
  public:
    TxBuilder(const Account &account);

    // Configuration
    void set_ring_size(size_t size) { ring_size_ = size; }
    void set_fee_per_byte(uint64_t fee) { fee_per_byte_ = fee; }
    void set_unlock_time(uint64_t time) { unlock_time_ = time; }
    void set_payment_id(const crypto::Hash &payment_id);
    void set_message(const std::string &message, bool encrypt);

    // Building
    // Build a standard transfer transaction
    [[nodiscard]] auto build_transfer(
        const std::vector<TxBuildOutput> &destinations,
        const std::vector<OwnedOutput> &available_outputs,
        const std::vector<std::vector<crypto::PublicKey>> &decoy_rings)
        -> common::Result<TxBuildResult>;

    // Build a deposit transaction (creates multisig output)
    [[nodiscard]] auto build_deposit(
        uint64_t amount,
        uint32_t term,
        const std::vector<OwnedOutput> &available_outputs)
        -> common::Result<TxBuildResult>;

    // Build a withdrawal transaction (spends multisig output)
    [[nodiscard]] auto build_withdrawal(
        const OwnedOutput &deposit_output,
        const cn::AccountPublicAddress &destination,
        const std::vector<OwnedOutput> &available_outputs)
        -> common::Result<TxBuildResult>;

    // Build a fusion transaction
    [[nodiscard]] auto build_fusion(
        const std::vector<OwnedOutput> &fusion_outputs)
        -> common::Result<TxBuildResult>;

  private:
    const Account &account_;
    size_t ring_size_ = 5;
    uint64_t fee_per_byte_ = 1;
    uint64_t unlock_time_ = 0;
    std::optional<crypto::Hash> payment_id_;
    std::optional<std::string> message_;
    bool encrypt_message_ = false;
    OutputSelector output_selector_;

    // Internal helpers
    // Generate one-time transaction key pair
    [[nodiscard]] auto generate_tx_keys() -> cn::KeyPair;

    // Create a standard key output for a recipient
    [[nodiscard]] auto create_key_output(
        const cn::AccountPublicAddress &recipient,
        const crypto::SecretKey &tx_secret_key,
        size_t output_index) -> std::pair<cn::TransactionOutput, crypto::PublicKey>;

    // Build ring signatures for all inputs
    auto build_ring_signatures(
        const cn::TransactionPrefix &tx_prefix,
        const std::vector<TxBuildInput> &inputs,
        const crypto::SecretKey &tx_secret_key)
        -> std::vector<std::vector<crypto::Signature>>;

    // Build extra field
    [[nodiscard]] auto build_extra(
        const crypto::PublicKey &tx_public_key) const -> std::vector<uint8_t>;

    // Compute transaction prefix hash
    [[nodiscard]] static auto compute_prefix_hash(const cn::TransactionPrefix &tx)
        -> crypto::Hash;
  };

} // namespace wallet