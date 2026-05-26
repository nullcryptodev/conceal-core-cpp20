#pragma once

#include "transaction_types.h"
#include <vector>
#include <optional>
#include <span>

namespace cn
{

  // Parse the raw extra bytes into structured fields
  [[nodiscard]] auto parse_transaction_extra(std::span<const uint8_t> extra)
      -> std::vector<TransactionExtraField>;

  // Serialize structured extra fields back to raw bytes
  [[nodiscard]] auto write_transaction_extra(const std::vector<TransactionExtraField> &fields)
      -> std::vector<uint8_t>;

  // Individual field helpers
  // Get the transaction public key from extra
  [[nodiscard]] auto get_tx_public_key_from_extra(std::span<const uint8_t> extra)
      -> std::optional<crypto::PublicKey>;

  // Add a public key to extra
  void add_tx_public_key_to_extra(std::vector<uint8_t> &extra, const crypto::PublicKey &key);

  // Add extra nonce (payment ID or arbitrary nonce)
  [[nodiscard]] auto add_extra_nonce(std::vector<uint8_t> &extra, std::span<const uint8_t> nonce)
      -> bool;

  // Set payment ID in extra nonce format
  void set_payment_id_to_extra_nonce(std::vector<uint8_t> &nonce, const crypto::Hash &payment_id);

  // Extract payment ID from extra nonce bytes
  [[nodiscard]] auto get_payment_id_from_extra_nonce(std::span<const uint8_t> nonce)
      -> std::optional<crypto::Hash>;

  // Add TTL to extra
  void add_ttl_to_extra(std::vector<uint8_t> &extra, uint64_t ttl);

  // Add merge mining tag
  [[nodiscard]] auto add_merge_mining_tag(std::vector<uint8_t> &extra,
                                          size_t depth, const crypto::Hash &merkle_root) -> bool;

  // Get merge mining tag from extra
  [[nodiscard]] auto get_merge_mining_tag(std::span<const uint8_t> extra,
                                          size_t &depth, crypto::Hash &merkle_root) -> bool;

  // Add encrypted message
  [[nodiscard]] auto add_message_to_extra(std::vector<uint8_t> &extra,
                                          const TransactionExtraMessage &message) -> bool;

  // Decrypt messages from extra
  [[nodiscard]] auto get_messages_from_extra(
      std::span<const uint8_t> extra,
      const crypto::PublicKey &tx_key,
      const crypto::SecretKey *recipient_secret_key) -> std::vector<std::string>;

  // Payment ID helpers
  [[nodiscard]] auto create_extra_with_payment_id(const std::string &payment_id_str)
      -> std::optional<std::vector<uint8_t>>;

  [[nodiscard]] auto get_payment_id_from_extra(std::span<const uint8_t> extra)
      -> std::optional<crypto::Hash>;

} // namespace cn