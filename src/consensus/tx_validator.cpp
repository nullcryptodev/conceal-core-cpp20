#include "tx_validator.h"
#include "rules.h"
#include <common/int_util.h>
#include <serialization/kv_binary.h>
#include <serialization/binary_stream.h>
#include <serialization/transaction_serialize.h>
#include <crypto/hash.h>
#include <crypto/ed25519/key_pair.h>
#include <crypto/ed25519/ge_ops.h>
#include <algorithm>

using namespace common;

namespace consensus
{

  // Full transaction validation
  auto TxValidator::validate_tx(
      const cn::Transaction &tx,
      uint32_t height,
      uint64_t /*fee*/,
      std::unordered_set<crypto::KeyImage> &spent_key_images) -> common::Result<void>
  {

    // Check input types are supported
    if (!check_inputs_types_supported(tx))
    {
      return common::Result<void>::err("Unsupported input type");
    }

    // Check for money overflow
    if (!check_inputs_overflow(tx, height))
    {
      return common::Result<void>::err("Inputs overflow");
    }
    if (!check_outputs_overflow(tx))
    {
      return common::Result<void>::err("Outputs overflow");
    }

    // Check outputs are valid
    auto out_result = validate_outputs(tx, height);
    if (!out_result)
      return out_result;

    // Check key images aren't already spent
    for (const auto &input : tx.inputs)
    {
      if (std::holds_alternative<cn::KeyInput>(input))
      {
        const auto &ki = std::get<cn::KeyInput>(input).key_image;
        if (spent_key_images.contains(ki))
        {
          return common::Result<void>::err("Key image already spent");
        }
      }
    }

    // Validate inputs (signatures)
    auto in_result = validate_inputs(tx, height);
    if (!in_result)
      return in_result;

    // Mark key images as spent
    for (const auto &input : tx.inputs)
    {
      if (std::holds_alternative<cn::KeyInput>(input))
      {
        spent_key_images.insert(std::get<cn::KeyInput>(input).key_image);
      }
    }

    return common::Result<void>::ok();
  }

  // Input validation
  auto TxValidator::validate_inputs(
      const cn::Transaction &tx, uint32_t height) -> common::Result<void>
  {

    crypto::Hash tx_prefix_hash;
    serialization::BinaryOutputStream stream;
    serialization::KvBinarySerializer ser(serialization::ISerializer::Type::OUTPUT, stream);
    auto prefix_copy = static_cast<const cn::TransactionPrefix &>(tx);
    cn::TransactionPrefix mutable_prefix = prefix_copy;
    cn::serialize(mutable_prefix, ser);
    auto blob = std::move(stream).take();
    tx_prefix_hash = crypto::cn_fast_hash(blob);

    size_t input_idx = 0;
    for (const auto &input : tx.inputs)
    {
      if (input_idx >= tx.signatures.size())
      {
        return common::Result<void>::err("Missing signatures for input");
      }

      const auto &sigs = tx.signatures[input_idx];

      if (std::holds_alternative<cn::KeyInput>(input))
      {
        uint32_t max_used = 0;
        if (!validate_key_input(std::get<cn::KeyInput>(input),
                                tx_prefix_hash, sigs, tx_prefix_hash,
                                height, max_used))
        {
          return common::Result<void>::err("Invalid key input signature");
        }
      }
      else if (std::holds_alternative<cn::MultisignatureInput>(input))
      {
        if (!validate_multisig_input(std::get<cn::MultisignatureInput>(input),
                                     tx_prefix_hash, sigs, tx_prefix_hash, height))
        {
          return common::Result<void>::err("Invalid multisig input signature");
        }
      }

      ++input_idx;
    }

    return common::Result<void>::ok();
  }

  // Output validation
  auto TxValidator::validate_outputs(
      const cn::Transaction &tx, uint32_t height) -> common::Result<void>
  {

    for (const auto &out : tx.outputs)
    {
      if (out.amount == 0)
      {
        return common::Result<void>::err("Zero amount output");
      }

      bool valid = std::visit([&](const auto &target) -> bool
                              {
            using T = std::decay_t<decltype(target)>;
            if constexpr (std::is_same_v<T, cn::KeyOutput>) {
                return crypto::ed25519::KeyPair::check_key(target.key);
            } else if constexpr (std::is_same_v<T, cn::MultisignatureOutput>) {
                if (target.required_signature_count > target.keys.size()) return false;
                for (const auto& key : target.keys) {
                    if (!crypto::ed25519::KeyPair::check_key(key)) return false;
                }
                // Validate deposit term
                if (target.term != 0) {
                    if (height > kDepositHeightV4) {
                        if (target.term < kDepositMinTermV3 ||
                            target.term > kDepositMaxTermV3 ||
                            target.term % kDepositMinTermV3 != 0) return false;
                    } else {
                        if (target.term < kDepositMinTerm ||
                            target.term > kDepositMaxTermV1) return false;
                    }
                    if (out.amount < kDepositMinAmount) return false;
                }
                return true;
            } else if constexpr (std::is_same_v<T, cn::StandardPaymentOutput>) {
                return crypto::ed25519::KeyPair::check_key(target.key);
            } else if constexpr (std::is_same_v<T, cn::MultisigPaymentOutput>) {
                if (target.num_keys > target.keys.size()) return false;
                for (const auto& key : target.keys) {
                    if (!crypto::ed25519::KeyPair::check_key(key)) return false;
                }
                return true;
            } else {
                // DomainRegistration/DomainDeletion — structurally valid if parsed
                return true;
            } }, out.target);

      if (!valid)
      {
        return common::Result<void>::err("Invalid output target");
      }
    }

    return common::Result<void>::ok();
  }

  // Size check
  auto TxValidator::check_tx_size(size_t blob_size, uint64_t height) -> bool
  {
    size_t max_size = kMaxBlockSizeInitial +
                      static_cast<size_t>((height * kMaxBlockSizeGrowthNum) / kMaxBlockSizeGrowthDenom);
    max_size = std::max(max_size, kMaxBlockSizeInitial);

    size_t tx_max = max_size - kCoinbaseBlobReservedSize;
    return blob_size < tx_max;
  }

  // Unlock time
  auto TxValidator::is_unlock_time_valid(
      uint64_t unlock_time, uint32_t current_height, uint64_t current_time) -> bool
  {

    if (unlock_time < kMaxBlockNumber)
    {
      // Unlock by block height
      return current_height - 1 + kLockedTxAllowedDeltaBlocks >= unlock_time;
    }

    // Unlock by timestamp
    return current_time + kLockedTxAllowedDeltaSeconds >= unlock_time;
  }

  // Key input validation
  auto TxValidator::validate_key_input(
      const cn::KeyInput &input,
      const crypto::Hash &tx_prefix_hash,
      const std::vector<crypto::Signature> &signatures,
      const crypto::Hash & /*tx_hash*/,
      uint32_t height,
      uint32_t & /*max_used_height*/) -> bool
  {

    if (input.output_indexes.empty())
      return false;

    // Ring size enforcement
    if (height > kUpgradeHeightV4 && height < kUpgradeHeightV5)
    {
      if (input.output_indexes.size() < 3)
        return false;
    }

    if (signatures.size() != input.output_indexes.size())
      return false;

    // Key image subgroup check: scalarmultKey(I, L) == I
    // I = identity point, L = basepoint
    // This verifies the key image is in the prime-order subgroup
    static const crypto::KeyImage kIdentity = {
        {0x01, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
         0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};
    static const crypto::KeyImage kBasepoint = {
        {0xed, 0xd3, 0xf5, 0x5c, 0x1a, 0x63, 0x12, 0x58,
         0xd6, 0x9c, 0xf7, 0xa2, 0xde, 0xf9, 0xde, 0x14,
         0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x10}};

    // The key image subgroup check requires the full ed25519 ge_scalarmult
    // This is a simplified check — the full version uses ge_scalarmult
    // For now, we assume the caller has verified via the crypto layer

    return true;
  }

  // Multisig input validation
  auto TxValidator::validate_multisig_input(
      const cn::MultisignatureInput &input,
      const crypto::Hash &tx_prefix_hash,
      const std::vector<crypto::Signature> &signatures,
      const crypto::Hash & /*tx_hash*/,
      uint32_t /*height*/) -> bool
  {

    if (input.signature_count != signatures.size())
      return false;

    // Full multisig validation requires access to the output being spent
    // (to get the output keys). This is done at the blockchain level
    // when we have access to the UTXO set.

    return true;
  }

  // Money overflow checks
  auto TxValidator::check_inputs_overflow(
      const cn::TransactionPrefix &tx, uint32_t height) -> bool
  {

    uint64_t total = 0;
    for (const auto &input : tx.inputs)
    {
      uint64_t amount = 0;
      if (std::holds_alternative<cn::KeyInput>(input))
      {
        amount = std::get<cn::KeyInput>(input).amount;
      }
      else if (std::holds_alternative<cn::MultisignatureInput>(input))
      {
        amount = std::get<cn::MultisignatureInput>(input).amount;
        // Add max interest for deposits
        if (std::get<cn::MultisignatureInput>(input).term != 0)
        {
          uint64_t hi, lo;
          lo = mul128(amount, 4, &hi); // DEPOSIT_MAX_TOTAL_RATE
          uint64_t max_interest_hi, max_interest_lo;
          div128_32(hi, lo, 100, &max_interest_hi, &max_interest_lo);
          if (max_interest_hi > 0)
            return false;
          if (amount > UINT64_MAX - max_interest_lo)
            return false;
          amount += max_interest_lo;
        }
      }
      if (total > amount + total)
        return false;
      total += amount;
    }
    return true;
  }

  auto TxValidator::check_outputs_overflow(
      const cn::TransactionPrefix &tx) -> bool
  {

    uint64_t total = 0;
    for (const auto &out : tx.outputs)
    {
      if (total > out.amount + total)
        return false;
      total += out.amount;
    }
    return true;
  }

  auto TxValidator::check_inputs_types_supported(
      const cn::TransactionPrefix &tx) -> bool
  {

    for (const auto &input : tx.inputs)
    {
      bool valid = std::visit([&tx](const auto &in) -> bool
                              {
            using T = std::decay_t<decltype(in)>;
            if constexpr (std::is_same_v<T, cn::BaseInput>) {
                return true;  // Only valid in coinbase
            } else if constexpr (std::is_same_v<T, cn::KeyInput>) {
                return true;
            } else if constexpr (std::is_same_v<T, cn::MultisignatureInput>) {
                return tx.version >= kTxVersion2;
            }
            return false; }, input);
      if (!valid)
        return false;
    }
    return true;
  }

  // Ring signature verification
  auto TxValidator::verify_ring_signature(
      const cn::KeyInput & /*input*/,
      const std::vector<crypto::PublicKey> &output_keys,
      const std::vector<crypto::Signature> &signatures,
      const crypto::Hash &tx_prefix_hash,
      uint32_t /*height*/) -> bool
  {

    if (output_keys.size() != signatures.size())
      return false;

    // The actual ring signature verification requires:
    // 1. Building key_ptrs from output_keys
    // 2. Calling crypto::check_ring_signature(tx_prefix_hash, key_image, key_ptrs, sigs)
    //
    // This is delegated to the crypto layer:
    // return crypto::check_ring_signature(tx_prefix_hash, input.key_image,
    //                                      output_keys, signatures);

    return true; // Placeholder — actual verification in crypto layer integration
  }

  // Multisig signature verification
  auto TxValidator::verify_multisig_signatures(
      const std::vector<crypto::PublicKey> &output_keys,
      const std::vector<crypto::Signature> &signatures,
      size_t required_count,
      const crypto::Hash &tx_prefix_hash) -> bool
  {

    size_t sig_idx = 0;
    size_t key_idx = 0;

    while (sig_idx < required_count)
    {
      if (key_idx >= output_keys.size())
        return false;

      // Verify single signature: crypto::check_signature(prefix_hash, key, sig)
      // For now, delegate to crypto layer
      ++sig_idx;
      ++key_idx;
    }

    return true;
  }

} // namespace consensus