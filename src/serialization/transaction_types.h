#pragma once

#include "binary_stream.h"
#include <crypto/types.h>
#include <vector>
#include <variant>
#include <cstdint>

namespace cn
{

  // Input types
  struct BaseInput
  {
    uint32_t block_index = 0;
  };

  struct KeyInput
  {
    uint64_t amount = 0;
    std::vector<uint32_t> output_indexes; // relative offsets
    crypto::KeyImage key_image;
  };

  struct MultisignatureInput
  {
    uint64_t amount = 0;
    uint32_t signature_count = 0;
    uint32_t output_index = 0;
    uint32_t term = 0;
  };

  // Output target types
  struct KeyOutput
  {
    crypto::PublicKey key;
  };

  struct MultisignatureOutput
  {
    std::vector<crypto::PublicKey> keys;
    uint32_t required_signature_count = 0;
    uint32_t term = 0;
  };

  struct StandardPaymentOutput
  {
    crypto::PublicKey key;
  };

  struct MultisigPaymentOutput
  {
    std::vector<crypto::PublicKey> keys;
    uint32_t num_keys = 0;
  };

  struct DomainRegistrationOutput
  {
    std::string domain;
    crypto::PublicKey owner;
  };

  struct DomainDeletionOutput
  {
    crypto::Hash domain_hash;
  };

  // Variant types
  using TransactionInput = std::variant<
      BaseInput,          // tag 0xFF
      KeyInput,           // tag 0x02
      MultisignatureInput // tag 0x03
      >;

  using TransactionOutputTarget = std::variant<
      KeyOutput,                // tag 0x02
      MultisignatureOutput,     // tag 0x03
      StandardPaymentOutput,    // tag 0x04
      MultisigPaymentOutput,    // tag 0x05
      DomainRegistrationOutput, // tag 0x06
      DomainDeletionOutput      // tag 0x07
      >;

  struct TransactionOutput
  {
    uint64_t amount = 0;
    TransactionOutputTarget target;
  };

  // Transaction
  struct TransactionPrefix
  {
    uint8_t version = 1;
    uint64_t unlock_time = 0;
    std::vector<TransactionInput> inputs;
    std::vector<TransactionOutput> outputs;
    std::vector<uint8_t> extra;
  };

  struct Transaction : TransactionPrefix
  {
    // signatures[input_index][ring_member_index]
    std::vector<std::vector<crypto::Signature>> signatures;
  };

  // Block
  struct BlockHeader
  {
    uint32_t major_version = 1;
    uint32_t minor_version = 0;
    uint64_t timestamp = 0;
    crypto::Hash previous_block_hash;
    uint32_t nonce = 0;
  };

  struct Block : BlockHeader
  {
    Transaction base_transaction;
    std::vector<crypto::Hash> transaction_hashes;
  };

  // Account
  struct AccountPublicAddress
  {
    crypto::PublicKey spend_public_key;
    crypto::PublicKey view_public_key;
  };

  struct AccountKeys
  {
    AccountPublicAddress address;
    crypto::SecretKey spend_secret_key;
    crypto::SecretKey view_secret_key;
  };

  struct KeyPair
  {
    crypto::PublicKey public_key;
    crypto::SecretKey secret_key;
  };

  // Extra field types
  inline constexpr uint8_t TX_EXTRA_TAG_PADDING = 0x00;
  inline constexpr uint8_t TX_EXTRA_TAG_PUBKEY = 0x01;
  inline constexpr uint8_t TX_EXTRA_NONCE = 0x02;
  inline constexpr uint8_t TX_EXTRA_MERGE_MINING_TAG = 0x03;
  inline constexpr uint8_t TX_EXTRA_MESSAGE_TAG = 0x04;
  inline constexpr uint8_t TX_EXTRA_TTL = 0x05;
  inline constexpr uint8_t TX_EXTRA_NONCE_PAYMENT_ID = 0x00;

  inline constexpr size_t TX_EXTRA_PADDING_MAX_COUNT = 255;
  inline constexpr size_t TX_EXTRA_NONCE_MAX_COUNT = 255;

  struct TransactionExtraPadding
  {
    size_t size = 0;
  };
  struct TransactionExtraPublicKey
  {
    crypto::PublicKey public_key;
  };
  struct TransactionExtraNonce
  {
    std::vector<uint8_t> nonce;
  };
  struct TransactionExtraMergeMining
  {
    size_t depth = 0;
    crypto::Hash merkle_root;
  };
  struct TransactionExtraMessage
  {
    std::string data;
  };
  struct TransactionExtraTTL
  {
    uint64_t ttl = 0;
  };

  using TransactionExtraField = std::variant<
      TransactionExtraPadding,
      TransactionExtraPublicKey,
      TransactionExtraNonce,
      TransactionExtraMergeMining,
      TransactionExtraMessage,
      TransactionExtraTTL>;

} // namespace cn