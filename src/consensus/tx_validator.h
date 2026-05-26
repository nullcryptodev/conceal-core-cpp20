#pragma once

#include "rules.h"
#include <serialization/transaction_types.h>
#include <crypto/types.h>
#include <common/result.h>
#include <vector>
#include <span>
#include <unordered_set>

namespace consensus
{

  class TxValidator
  {
  public:
    TxValidator() = default;

    // Full transaction validation
    // Validate a transaction for inclusion in a block
    [[nodiscard]] auto validate_tx(
        const cn::Transaction &tx,
        uint32_t height,
        uint64_t fee,
        std::unordered_set<crypto::KeyImage> &spent_key_images) -> common::Result<void>;

    // Validate transaction inputs (ring signatures, key images)
    [[nodiscard]] auto validate_inputs(
        const cn::Transaction &tx,
        uint32_t height) -> common::Result<void>;

    // Validate transaction outputs
    [[nodiscard]] auto validate_outputs(
        const cn::Transaction &tx,
        uint32_t height) -> common::Result<void>;

    // Check transaction size
    [[nodiscard]] auto check_tx_size(
        size_t blob_size, uint64_t height) -> bool;

    // Check if unlock time is valid
    [[nodiscard]] auto is_unlock_time_valid(
        uint64_t unlock_time, uint32_t current_height, uint64_t current_time) -> bool;

    // Input-specific validation
    // Validate a key input (ring signature)
    [[nodiscard]] auto validate_key_input(
        const cn::KeyInput &input,
        const crypto::Hash &tx_prefix_hash,
        const std::vector<crypto::Signature> &signatures,
        const crypto::Hash &tx_hash,
        uint32_t height,
        uint32_t &max_used_height) -> bool;

    // Validate a multisignature input
    [[nodiscard]] auto validate_multisig_input(
        const cn::MultisignatureInput &input,
        const crypto::Hash &tx_prefix_hash,
        const std::vector<crypto::Signature> &signatures,
        const crypto::Hash &tx_hash,
        uint32_t height) -> bool;

    // Output validation
    [[nodiscard]] auto validate_key_output(
        const cn::KeyOutput &output, uint64_t amount) -> bool;

    [[nodiscard]] auto validate_multisig_output(
        const cn::MultisignatureOutput &output, uint64_t amount, uint32_t height) -> bool;

    // Money checks
    [[nodiscard]] auto check_inputs_overflow(
        const cn::TransactionPrefix &tx, uint32_t height) -> bool;

    [[nodiscard]] auto check_outputs_overflow(
        const cn::TransactionPrefix &tx) -> bool;

    [[nodiscard]] auto check_inputs_types_supported(
        const cn::TransactionPrefix &tx) -> bool;

  private:
    // Verify a ring signature against a set of output keys
    [[nodiscard]] auto verify_ring_signature(
        const cn::KeyInput &input,
        const std::vector<crypto::PublicKey> &output_keys,
        const std::vector<crypto::Signature> &signatures,
        const crypto::Hash &tx_prefix_hash,
        uint32_t height) -> bool;

    // Verify multisig signatures
    [[nodiscard]] auto verify_multisig_signatures(
        const std::vector<crypto::PublicKey> &output_keys,
        const std::vector<crypto::Signature> &signatures,
        size_t required_count,
        const crypto::Hash &tx_prefix_hash) -> bool;
  };

} // namespace consensus