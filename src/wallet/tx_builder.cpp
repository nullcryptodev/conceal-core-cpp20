#include "tx_builder.h"
#include "key_derivation.h"
#include "output_scanner.h"
#include <consensus/rules.h>
#include <serialization/kv_binary.h>
#include <serialization/transaction_serialize.h>
#include <serialization/transaction_extra.h>
#include <crypto/ed25519/key_pair.h>
#include <crypto/hash.h>
#include <algorithm>
#include <numeric>

namespace wallet
{

  TxBuilder::TxBuilder(const Account &account)
      : account_(account) {}

  // Configuration
  void TxBuilder::set_payment_id(const crypto::Hash &payment_id)
  {
    payment_id_ = payment_id;
  }

  void TxBuilder::set_message(const std::string &message, bool encrypt)
  {
    message_ = message;
    encrypt_message_ = encrypt;
  }

  // Transfer transaction
  auto TxBuilder::build_transfer(
      const std::vector<TxBuildOutput> &destinations,
      const std::vector<OwnedOutput> &available_outputs,
      const std::vector<std::vector<crypto::PublicKey>> &decoy_rings)
      -> common::Result<TxBuildResult>
  {

    if (destinations.empty())
    {
      return common::Result<TxBuildResult>::err("No destinations specified");
    }

    // Calculate total amount to send
    uint64_t total_amount = 0;
    for (const auto &dest : destinations)
    {
      total_amount += dest.amount;
    }

    // Select outputs to spend
    auto selection = output_selector_.select(available_outputs, total_amount);
    if (!selection)
    {
      return common::Result<TxBuildResult>::err("Insufficient funds");
    }

    // Generate one-time transaction keys
    auto tx_keys = generate_tx_keys();

    // Build transaction prefix
    cn::Transaction tx;
    tx.version = 3; // Self-describing outputs
    tx.unlock_time = unlock_time_;

    // Build inputs
    std::vector<TxBuildInput> build_inputs;

    for (size_t i = 0; i < selection->selected_outputs.size(); ++i)
    {
      const auto &owned = selection->selected_outputs[i];

      cn::KeyInput key_input;
      key_input.amount = owned.amount;
      key_input.key_image = owned.key_image;

      // Build ring: decoys + real output
      std::vector<uint32_t> global_indexes;
      if (i < decoy_rings.size())
      {
        for (const auto &key : decoy_rings[i])
        {
          // Find global index for each decoy
          global_indexes.push_back(0); // Placeholder — needs real global indexes
        }
      }
      // Add our real output index
      global_indexes.push_back(static_cast<uint32_t>(owned.global_index));

      // Sort and convert to relative offsets
      std::sort(global_indexes.begin(), global_indexes.end());
      key_input.output_indexes = global_indexes;

      // Convert to relative offsets
      for (size_t j = key_input.output_indexes.size() - 1; j > 0; --j)
      {
        key_input.output_indexes[j] -= key_input.output_indexes[j - 1];
      }

      tx.inputs.push_back(key_input);

      // Store for signature building
      TxBuildInput bi;
      bi.owned_output = owned;
      bi.real_output_index = ring_size_; // Our output is last
      build_inputs.push_back(bi);
    }

    // Build outputs
    for (size_t i = 0; i < destinations.size(); ++i)
    {
      auto [output, _] = create_key_output(
          destinations[i].recipient,
          tx_keys.secret_key,
          tx.outputs.size());
      tx.outputs.push_back(output);
    }

    // Add change output if needed
    if (selection->needs_change_output && selection->change > 0)
    {
      auto [change_output, _] = create_key_output(
          account_.address(),
          tx_keys.secret_key,
          tx.outputs.size());
      change_output.amount = selection->change;
      tx.outputs.push_back(change_output);
    }

    // Build extra
    tx.extra = build_extra(tx_keys.public_key);

    // Compute prefix hash
    auto prefix_hash = compute_prefix_hash(tx);

    // Build ring signatures
    tx.signatures = build_ring_signatures(tx, build_inputs, tx_keys.secret_key);

    // Compute transaction hash
    auto tx_blob = serialization::to_binary(tx);
    auto tx_hash = crypto::cn_fast_hash(tx_blob);

    // Build result
    TxBuildResult result;
    result.transaction = std::move(tx);
    result.tx_hash = tx_hash;
    result.tx_prefix_hash = prefix_hash;
    result.fee = selection->fee;
    result.total_sent = total_amount;

    // Collect spent key images
    for (const auto &input : build_inputs)
    {
      result.spent_key_images.push_back(input.owned_output.key_image);
    }

    // Build sent transaction record
    // THIS is what fixes the "can't see sent txs" bug
    result.sent_record.tx_hash = tx_hash;
    result.sent_record.amount_sent = total_amount;
    result.sent_record.fee = selection->fee;
    result.sent_record.timestamp = static_cast<uint64_t>(time(nullptr));
    result.sent_record.block_height = 0; // Unconfirmed until mined
    result.sent_record.spent_key_images = result.spent_key_images;

    for (const auto &input : build_inputs)
    {
      result.sent_record.input_amounts.push_back(input.owned_output.amount);
    }
    for (const auto &dest : destinations)
    {
      result.sent_record.output_amounts.push_back(dest.amount);
    }
    if (selection->change > 0)
    {
      result.sent_record.output_amounts.push_back(selection->change);
    }

    if (payment_id_)
    {
      result.sent_record.payment_id = common::Hex::encode(
          std::span<const uint8_t>(payment_id_->data(), payment_id_->size()));
    }

    return common::Result<TxBuildResult>::ok(std::move(result));
  }

  // Deposit
  auto TxBuilder::build_deposit(
      uint64_t amount,
      uint32_t term,
      const std::vector<OwnedOutput> &available_outputs)
      -> common::Result<TxBuildResult>
  {

    // Deposits create a multisignature output locked for `term` blocks
    if (amount < consensus::kDepositMinAmount)
    {
      return common::Result<TxBuildResult>::err("Amount below minimum deposit");
    }

    auto selection = output_selector_.select(available_outputs, amount);
    if (!selection)
    {
      return common::Result<TxBuildResult>::err("Insufficient funds for deposit");
    }

    auto tx_keys = generate_tx_keys();

    cn::Transaction tx;
    tx.version = 2;
    tx.unlock_time = unlock_time_;

    // Build inputs (same as transfer)
    std::vector<TxBuildInput> build_inputs;
    for (size_t i = 0; i < selection->selected_outputs.size(); ++i)
    {
      const auto &owned = selection->selected_outputs[i];

      cn::KeyInput key_input;
      key_input.amount = owned.amount;
      key_input.key_image = owned.key_image;
      key_input.output_indexes.push_back(static_cast<uint32_t>(owned.global_index));
      tx.inputs.push_back(key_input);

      TxBuildInput bi;
      bi.owned_output = owned;
      bi.real_output_index = 0;
      build_inputs.push_back(bi);
    }

    // Create multisignature deposit output
    cn::MultisignatureOutput msig;
    msig.required_signature_count = 1;
    msig.term = term;
    msig.keys.push_back({}); // Will be filled by create_key_output logic

    cn::TransactionOutput deposit_out;
    deposit_out.amount = amount;
    deposit_out.target = msig;
    tx.outputs.push_back(deposit_out);

    // Add change if needed
    if (selection->needs_change_output && selection->change > 0)
    {
      auto [change_output, _] = create_key_output(
          account_.address(), tx_keys.secret_key, tx.outputs.size());
      change_output.amount = selection->change;
      tx.outputs.push_back(change_output);
    }

    tx.extra = build_extra(tx_keys.public_key);
    auto prefix_hash = compute_prefix_hash(tx);
    tx.signatures = build_ring_signatures(tx, build_inputs, tx_keys.secret_key);

    auto tx_blob = serialization::to_binary(tx);
    auto tx_hash = crypto::cn_fast_hash(tx_blob);

    TxBuildResult result;
    result.transaction = std::move(tx);
    result.tx_hash = tx_hash;
    result.tx_prefix_hash = prefix_hash;
    result.fee = selection->fee;
    result.total_sent = amount;

    for (const auto &input : build_inputs)
    {
      result.spent_key_images.push_back(input.owned_output.key_image);
    }

    // Sent transaction record
    result.sent_record.tx_hash = tx_hash;
    result.sent_record.amount_sent = amount;
    result.sent_record.fee = selection->fee;
    result.sent_record.timestamp = static_cast<uint64_t>(time(nullptr));
    result.sent_record.spent_key_images = result.spent_key_images;
    result.sent_record.input_amounts.push_back(amount);
    result.sent_record.output_amounts.push_back(amount);
    result.sent_record.is_deposit = true;

    return common::Result<TxBuildResult>::ok(std::move(result));
  }

  // Withdrawal
  auto TxBuilder::build_withdrawal(
      const OwnedOutput &deposit_output,
      const cn::AccountPublicAddress &destination,
      const std::vector<OwnedOutput> & /*available_outputs*/)
      -> common::Result<TxBuildResult>
  {

    if (!deposit_output.is_deposit)
    {
      return common::Result<TxBuildResult>::err("Output is not a deposit");
    }

    auto tx_keys = generate_tx_keys();

    cn::Transaction tx;
    tx.version = 2;
    tx.unlock_time = unlock_time_;

    // Multisig input for the deposit
    cn::MultisignatureInput msig_input;
    msig_input.amount = deposit_output.amount;
    msig_input.output_index = static_cast<uint32_t>(deposit_output.global_index);
    msig_input.term = deposit_output.term;
    msig_input.signature_count = 1;
    tx.inputs.push_back(msig_input);

    // Destination output
    auto [dest_output, _] = create_key_output(destination, tx_keys.secret_key, 0);
    dest_output.amount = deposit_output.amount; // Full amount (minus fee)
    tx.outputs.push_back(dest_output);

    tx.extra = build_extra(tx_keys.public_key);

    // Sign with the deposit's secret key
    auto prefix_hash = compute_prefix_hash(tx);
    // Multisig signing happens in the signer module

    auto tx_blob = serialization::to_binary(tx);
    auto tx_hash = crypto::cn_fast_hash(tx_blob);

    TxBuildResult result;
    result.transaction = std::move(tx);
    result.tx_hash = tx_hash;
    result.tx_prefix_hash = prefix_hash;
    result.total_sent = deposit_output.amount;

    result.sent_record.tx_hash = tx_hash;
    result.sent_record.amount_sent = deposit_output.amount;
    result.sent_record.timestamp = static_cast<uint64_t>(time(nullptr));
    result.sent_record.spent_key_images.push_back(deposit_output.key_image);
    result.sent_record.is_deposit = false;

    return common::Result<TxBuildResult>::ok(std::move(result));
  }

  // Fusion
  auto TxBuilder::build_fusion(
      const std::vector<OwnedOutput> &fusion_outputs)
      -> common::Result<TxBuildResult>
  {

    if (fusion_outputs.size() < 12)
    {
      return common::Result<TxBuildResult>::err("Need at least 12 outputs for fusion");
    }

    // All outputs must be the same amount
    uint64_t amount = fusion_outputs[0].amount;
    for (const auto &out : fusion_outputs)
    {
      if (out.amount != amount || out.is_deposit || out.spent)
      {
        return common::Result<TxBuildResult>::err("All fusion inputs must be same amount and unspent");
      }
    }

    auto tx_keys = generate_tx_keys();

    cn::Transaction tx;
    tx.version = 2;
    tx.unlock_time = 0;

    // Build inputs
    std::vector<TxBuildInput> build_inputs;
    for (size_t i = 0; i < fusion_outputs.size(); ++i)
    {
      const auto &owned = fusion_outputs[i];

      cn::KeyInput key_input;
      key_input.amount = owned.amount;
      key_input.key_image = owned.key_image;
      key_input.output_indexes.push_back(static_cast<uint32_t>(owned.global_index));
      tx.inputs.push_back(key_input);

      TxBuildInput bi;
      bi.owned_output = owned;
      bi.real_output_index = 0;
      build_inputs.push_back(bi);
    }

    // Create outputs of same denominations
    uint64_t total = amount * fusion_outputs.size();
    // Decompose into standard denominations
    // For now, create equal outputs

    tx.extra = build_extra(tx_keys.public_key);
    auto prefix_hash = compute_prefix_hash(tx);
    tx.signatures = build_ring_signatures(tx, build_inputs, tx_keys.secret_key);

    auto tx_blob = serialization::to_binary(tx);
    auto tx_hash = crypto::cn_fast_hash(tx_blob);

    TxBuildResult result;
    result.transaction = std::move(tx);
    result.tx_hash = tx_hash;
    result.tx_prefix_hash = prefix_hash;
    result.fee = 0;

    for (const auto &input : build_inputs)
    {
      result.spent_key_images.push_back(input.owned_output.key_image);
    }

    result.sent_record.tx_hash = tx_hash;
    result.sent_record.timestamp = static_cast<uint64_t>(time(nullptr));
    result.sent_record.spent_key_images = result.spent_key_images;
    result.sent_record.is_fusion = true;

    return common::Result<TxBuildResult>::ok(std::move(result));
  }

  // Internal helpers
  auto TxBuilder::generate_tx_keys() -> cn::KeyPair
  {
    auto kp = crypto::ed25519::KeyPair::generate();
    return {kp.public_key, kp.secret_key};
  }

  auto TxBuilder::create_key_output(
      const cn::AccountPublicAddress &recipient,
      const crypto::SecretKey &tx_secret_key,
      size_t output_index)
      -> std::pair<cn::TransactionOutput, crypto::PublicKey>
  {

    // derivation = recipient.view_public_key * tx_secret_key
    auto derivation = generate_key_derivation(
        recipient.view_public_key, tx_secret_key);

    // output_key = derivation * recipient.spend_public_key + output_index * G
    auto output_key = derive_public_key(
        derivation, output_index, recipient.spend_public_key);

    cn::KeyOutput key_out;
    key_out.key = output_key;

    cn::TransactionOutput tx_out;
    tx_out.amount = 0; // Set by caller
    tx_out.target = key_out;

    return {tx_out, output_key};
  }

  auto TxBuilder::build_ring_signatures(
      const cn::TransactionPrefix &tx_prefix,
      const std::vector<TxBuildInput> &inputs,
      const crypto::SecretKey & /*tx_secret_key*/)
      -> std::vector<std::vector<crypto::Signature>>
  {

    std::vector<std::vector<crypto::Signature>> all_signatures;

    for (const auto &input : inputs)
    {
      std::vector<crypto::Signature> sigs;

      // Generate ring signature for this input
      // This is a placeholder — the actual ring signature generation
      // uses the crypto::generate_ring_signature function from the crypto layer
      //
      // Key requirements:
      //   - tx_prefix_hash (computed from TransactionPrefix)
      //   - key_image (from our owned output)
      //   - ring of public keys (decoys + our real key)
      //   - our secret key (to prove ownership)
      //   - our real output index in the ring

      sigs.resize(input.decoy_keys.size() + 1);

      all_signatures.push_back(std::move(sigs));
    }

    return all_signatures;
  }

  auto TxBuilder::build_extra(const crypto::PublicKey &tx_public_key) const
      -> std::vector<uint8_t>
  {

    std::vector<uint8_t> extra;

    // Add transaction public key (required)
    cn::add_tx_public_key_to_extra(extra, tx_public_key);

    // Add payment ID if set
    if (payment_id_)
    {
      std::vector<uint8_t> nonce;
      cn::set_payment_id_to_extra_nonce(nonce, *payment_id_);
      cn::add_extra_nonce(extra, nonce);
    }

    // Add encrypted message if set
    // (Message encryption requires the recipient's public key)

    return extra;
  }

  auto TxBuilder::compute_prefix_hash(const cn::TransactionPrefix &tx) -> crypto::Hash
  {
    auto blob = serialization::to_binary_raw(tx);
    return crypto::cn_fast_hash(blob);
  }

} // namespace wallet