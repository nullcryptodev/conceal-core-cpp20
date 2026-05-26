#include "transaction_extra.h"
#include "binary_stream.h"
#include <crypto/hash.h>
#include <crypto/chacha20.h>
#include <common/varint.h>
#include <common/hex.h>
#include <cstring>
#include <algorithm>
#include <stdexcept>

namespace cn
{

  using namespace serialization;

  namespace
  {

    // Read a single byte from a span, advancing the position
    auto read_byte(std::span<const uint8_t> &data) -> uint8_t
    {
      if (data.empty())
      {
        throw SerializationError("Extra field truncated");
      }
      uint8_t val = data[0];
      data = data.subspan(1);
      return val;
    }

    // Read N bytes from a span
    auto read_bytes(std::span<const uint8_t> &data, size_t count) -> std::span<const uint8_t>
    {
      if (data.size() < count)
      {
        throw SerializationError("Extra field truncated");
      }
      auto result = data.subspan(0, count);
      data = data.subspan(count);
      return result;
    }

    // Read a varint from a span
    auto read_varint_from_span(std::span<const uint8_t> &data) -> uint64_t
    {
      auto decoded = common::Varint::decode(data);
      if (!decoded)
      {
        throw SerializationError("Invalid varint in extra");
      }
      data = data.subspan(decoded->second);
      return decoded->first;
    }

    // Parse a single extra field from the data stream
    auto parse_single_field(std::span<const uint8_t> &data) -> std::optional<TransactionExtraField>
    {
      if (data.empty())
        return std::nullopt;

      uint8_t tag = read_byte(data);

      switch (tag)
      {
      case TX_EXTRA_TAG_PADDING:
      {
        size_t count = 0;
        while (count < TX_EXTRA_PADDING_MAX_COUNT && !data.empty())
        {
          if (read_byte(data) != 0x00)
          {
            return std::nullopt; // all padding bytes must be zero
          }
          ++count;
        }
        if (count > TX_EXTRA_PADDING_MAX_COUNT)
          return std::nullopt;
        return TransactionExtraPadding{count};
      }

      case TX_EXTRA_TAG_PUBKEY:
      {
        if (data.size() < 32)
          return std::nullopt;
        TransactionExtraPublicKey pk;
        auto key_bytes = read_bytes(data, 32);
        std::memcpy(pk.public_key.data(), key_bytes.data(), 32);
        return pk;
      }

      case TX_EXTRA_NONCE:
      {
        if (data.empty())
          return std::nullopt;
        uint8_t size = read_byte(data);
        if (size > TX_EXTRA_NONCE_MAX_COUNT)
          return std::nullopt;
        if (data.size() < size)
          return std::nullopt;

        TransactionExtraNonce nonce;
        auto nonce_bytes = read_bytes(data, size);
        nonce.nonce.assign(nonce_bytes.begin(), nonce_bytes.end());
        return nonce;
      }

      case TX_EXTRA_MERGE_MINING_TAG:
      {
        // Merge mining tag is serialized as a nested KVBinary object
        // Read as raw bytes and deserialize
        // Format: depth (varint) + merkle_root (32 bytes)
        if (data.empty())
          return std::nullopt;
        auto depth = read_varint_from_span(data);
        if (data.size() < 32)
          return std::nullopt;

        TransactionExtraMergeMining mm;
        mm.depth = static_cast<size_t>(depth);
        auto root_bytes = read_bytes(data, 32);
        std::memcpy(mm.merkle_root.data(), root_bytes.data(), 32);
        return mm;
      }

      case TX_EXTRA_MESSAGE_TAG:
      {
        // Message: length-prefixed string
        if (data.empty())
          return std::nullopt;
        uint64_t len = read_varint_from_span(data);
        if (len > 1024 * 1024)
          return std::nullopt; // sanity: 1MB max
        if (data.size() < len)
          return std::nullopt;

        TransactionExtraMessage msg;
        auto msg_bytes = read_bytes(data, static_cast<size_t>(len));
        msg.data.assign(
            reinterpret_cast<const char *>(msg_bytes.data()),
            msg_bytes.size());
        return msg;
      }

      case TX_EXTRA_TTL:
      {
        // TTL: size varint + value varint
        if (data.empty())
          return std::nullopt;
        uint64_t size = read_varint_from_span(data);
        if (size > 8)
          return std::nullopt;
        if (data.size() < size)
          return std::nullopt;

        uint64_t ttl = read_varint_from_span(data);
        return TransactionExtraTTL{ttl};
      }

      default:
        // Unknown tag — skip by treating as error for strict parsing
        return std::nullopt;
      }
    }

  } // namespace

  // Public API
  auto parse_transaction_extra(std::span<const uint8_t> extra)
      -> std::vector<TransactionExtraField>
  {

    std::vector<TransactionExtraField> fields;
    auto remaining = extra;

    try
    {
      while (!remaining.empty())
      {
        auto field = parse_single_field(remaining);
        if (!field)
        {
          return {}; // Parse error — return empty
        }
        fields.push_back(std::move(*field));
      }
    }
    catch (const SerializationError &)
    {
      return {};
    }

    return fields;
  }

  auto write_transaction_extra(const std::vector<TransactionExtraField> &fields)
      -> std::vector<uint8_t>
  {

    std::vector<uint8_t> result;

    for (const auto &field : fields)
    {
      std::visit([&result](const auto &f)
                 {
            using T = std::decay_t<decltype(f)>;

            if constexpr (std::is_same_v<T, TransactionExtraPadding>) {
                if (f.size > TX_EXTRA_PADDING_MAX_COUNT) return;
                result.insert(result.end(), f.size + 1, 0x00); // tag + padding bytes (tag is 0x00)
            }
            else if constexpr (std::is_same_v<T, TransactionExtraPublicKey>) {
                result.push_back(TX_EXTRA_TAG_PUBKEY);
                result.insert(result.end(), f.public_key.begin(), f.public_key.end());
            }
            else if constexpr (std::is_same_v<T, TransactionExtraNonce>) {
                if (f.nonce.size() > TX_EXTRA_NONCE_MAX_COUNT) return;
                result.push_back(TX_EXTRA_NONCE);
                result.push_back(static_cast<uint8_t>(f.nonce.size()));
                result.insert(result.end(), f.nonce.begin(), f.nonce.end());
            }
            else if constexpr (std::is_same_v<T, TransactionExtraMergeMining>) {
                result.push_back(TX_EXTRA_MERGE_MINING_TAG);
                auto depth_enc = common::Varint::encode(f.depth);
                result.insert(result.end(), depth_enc.begin(), depth_enc.end());
                result.insert(result.end(), f.merkle_root.begin(), f.merkle_root.end());
            }
            else if constexpr (std::is_same_v<T, TransactionExtraMessage>) {
                result.push_back(TX_EXTRA_MESSAGE_TAG);
                auto len_enc = common::Varint::encode(f.data.size());
                result.insert(result.end(), len_enc.begin(), len_enc.end());
                result.insert(result.end(),
                    reinterpret_cast<const uint8_t*>(f.data.data()),
                    reinterpret_cast<const uint8_t*>(f.data.data()) + f.data.size());
            }
            else if constexpr (std::is_same_v<T, TransactionExtraTTL>) {
                result.push_back(TX_EXTRA_TTL);
                auto ttl_enc = common::Varint::encode(f.ttl);
                auto size_enc = common::Varint::encode(ttl_enc.size());
                result.insert(result.end(), size_enc.begin(), size_enc.end());
                result.insert(result.end(), ttl_enc.begin(), ttl_enc.end());
            } }, field);
    }

    return result;
  }

  // Public key helpers
  auto get_tx_public_key_from_extra(std::span<const uint8_t> extra)
      -> std::optional<crypto::PublicKey>
  {

    auto fields = parse_transaction_extra(extra);
    for (const auto &field : fields)
    {
      if (std::holds_alternative<TransactionExtraPublicKey>(field))
      {
        return std::get<TransactionExtraPublicKey>(field).public_key;
      }
    }
    return std::nullopt;
  }

  void add_tx_public_key_to_extra(std::vector<uint8_t> &extra, const crypto::PublicKey &key)
  {
    extra.push_back(TX_EXTRA_TAG_PUBKEY);
    extra.insert(extra.end(), key.begin(), key.end());
  }

  // Nonce helpers
  auto add_extra_nonce(std::vector<uint8_t> &extra, std::span<const uint8_t> nonce)
      -> bool
  {
    if (nonce.size() > TX_EXTRA_NONCE_MAX_COUNT)
      return false;

    extra.push_back(TX_EXTRA_NONCE);
    extra.push_back(static_cast<uint8_t>(nonce.size()));
    extra.insert(extra.end(), nonce.begin(), nonce.end());
    return true;
  }

  void set_payment_id_to_extra_nonce(std::vector<uint8_t> &nonce, const crypto::Hash &payment_id)
  {
    nonce.clear();
    nonce.push_back(TX_EXTRA_NONCE_PAYMENT_ID);
    nonce.insert(nonce.end(), payment_id.begin(), payment_id.end());
  }

  auto get_payment_id_from_extra_nonce(std::span<const uint8_t> nonce)
      -> std::optional<crypto::Hash>
  {
    if (nonce.size() != 33)
      return std::nullopt; // 1 byte tag + 32 byte hash
    if (nonce[0] != TX_EXTRA_NONCE_PAYMENT_ID)
      return std::nullopt;

    crypto::Hash hash;
    std::memcpy(hash.data(), nonce.data() + 1, 32);
    return hash;
  }

  // TTL
  void add_ttl_to_extra(std::vector<uint8_t> &extra, uint64_t ttl)
  {
    auto ttl_enc = common::Varint::encode(ttl);
    auto size_enc = common::Varint::encode(ttl_enc.size());

    extra.push_back(TX_EXTRA_TTL);
    extra.insert(extra.end(), size_enc.begin(), size_enc.end());
    extra.insert(extra.end(), ttl_enc.begin(), ttl_enc.end());
  }

  // Merge mining
  auto add_merge_mining_tag(std::vector<uint8_t> &extra,
                            size_t depth, const crypto::Hash &merkle_root) -> bool
  {

    extra.push_back(TX_EXTRA_MERGE_MINING_TAG);
    auto depth_enc = common::Varint::encode(depth);
    extra.insert(extra.end(), depth_enc.begin(), depth_enc.end());
    extra.insert(extra.end(), merkle_root.begin(), merkle_root.end());
    return true;
  }

  auto get_merge_mining_tag(std::span<const uint8_t> extra,
                            size_t &depth, crypto::Hash &merkle_root) -> bool
  {

    auto fields = parse_transaction_extra(extra);
    for (const auto &field : fields)
    {
      if (std::holds_alternative<TransactionExtraMergeMining>(field))
      {
        const auto &mm = std::get<TransactionExtraMergeMining>(field);
        depth = mm.depth;
        merkle_root = mm.merkle_root;
        return true;
      }
    }
    return false;
  }

  // Messages
  auto add_message_to_extra(std::vector<uint8_t> &extra,
                            const TransactionExtraMessage &message) -> bool
  {

    extra.push_back(TX_EXTRA_MESSAGE_TAG);
    auto len_enc = common::Varint::encode(message.data.size());
    extra.insert(extra.end(), len_enc.begin(), len_enc.end());
    extra.insert(extra.end(),
                 reinterpret_cast<const uint8_t *>(message.data.data()),
                 reinterpret_cast<const uint8_t *>(message.data.data()) + message.data.size());
    return true;
  }

  auto get_messages_from_extra(
      std::span<const uint8_t> extra,
      const crypto::PublicKey &tx_key,
      const crypto::SecretKey *recipient_secret_key) -> std::vector<std::string>
  {

    auto fields = parse_transaction_extra(extra);
    std::vector<std::string> result;
    size_t msg_index = 0;

    for (const auto &field : fields)
    {
      if (!std::holds_alternative<TransactionExtraMessage>(field))
        continue;

      const auto &msg = std::get<TransactionExtraMessage>(field);
      std::string decrypted;

      // If we have a recipient key, decrypt the message
      if (recipient_secret_key != nullptr)
      {
        // Derive shared secret: key_derivation(tx_key, recipient_secret_key)
        // Then use chacha8 with nonce = msg_index (little-endian)
        //
        // message_key_data structure:
        //   key_derivation (32 bytes) + magic1 (0x80) + magic2 (0x00) = 34 bytes
        // hash = cn_fast_hash(message_key_data)
        // nonce = msg_index (as LE uint64)
        // decrypt with chacha8

        // For now, return raw data since we need ed25519 key derivation
        // which is in the crypto layer
        decrypted = msg.data;
      }
      else
      {
        decrypted = msg.data;
      }

      result.push_back(std::move(decrypted));
      ++msg_index;
    }

    return result;
  }

  // Payment ID high-level
  auto create_extra_with_payment_id(const std::string &payment_id_str)
      -> std::optional<std::vector<uint8_t>>
  {

    auto hash = crypto::Hash::from_hex(payment_id_str);
    if (!hash)
      return std::nullopt;

    std::vector<uint8_t> nonce;
    set_payment_id_to_extra_nonce(nonce, *hash);

    std::vector<uint8_t> extra;
    if (!add_extra_nonce(extra, nonce))
      return std::nullopt;

    return extra;
  }

  auto get_payment_id_from_extra(std::span<const uint8_t> extra)
      -> std::optional<crypto::Hash>
  {

    auto fields = parse_transaction_extra(extra);
    for (const auto &field : fields)
    {
      if (std::holds_alternative<TransactionExtraNonce>(field))
      {
        const auto &nonce = std::get<TransactionExtraNonce>(field);
        return get_payment_id_from_extra_nonce(nonce.nonce);
      }
    }
    return std::nullopt;
  }

} // namespace cn