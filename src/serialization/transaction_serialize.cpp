#include "transaction_serialize.h"
#include "crypto_types.h"
#include <stdexcept>
#include <cstring>

namespace cn
{

  using namespace serialization;

  namespace
  {

    // Variant tag dispatch
    struct VariantTagVisitor
    {
      uint8_t operator()(const BaseInput &) const { return 0xFF; }
      uint8_t operator()(const KeyInput &) const { return 0x02; }
      uint8_t operator()(const MultisignatureInput &) const { return 0x03; }
      uint8_t operator()(const KeyOutput &) const { return 0x02; }
      uint8_t operator()(const MultisignatureOutput &) const { return 0x03; }
      uint8_t operator()(const StandardPaymentOutput &) const { return 0x04; }
      uint8_t operator()(const MultisigPaymentOutput &) const { return 0x05; }
      uint8_t operator()(const DomainRegistrationOutput &) const { return 0x06; }
      uint8_t operator()(const DomainDeletionOutput &) const { return 0x07; }
    };

    // Serialize INPUT variant (BaseInput, KeyInput, MultisignatureInput)
    void serialize_input_variant(TransactionInput &var, ISerializer &s)
    {
      if (s.is_output())
      {
        uint8_t tag = std::visit(VariantTagVisitor{}, var);
        s.binary(&tag, sizeof(tag));
        std::visit([&s](auto &obj)
                   { serialize(obj, s); }, var);
      }
      else
      {
        uint8_t tag;
        s.binary(&tag, sizeof(tag));
        switch (tag)
        {
        case 0xFF:
        {
          BaseInput v;
          serialize(v, s);
          var = v;
          break;
        }
        case 0x02:
        {
          KeyInput v;
          serialize(v, s);
          var = v;
          break;
        }
        case 0x03:
        {
          MultisignatureInput v;
          serialize(v, s);
          var = v;
          break;
        }
        default:
          throw SerializationError("Unknown input variant tag: " + std::to_string(tag));
        }
      }
    }

    // Serialize OUTPUT variant (KeyOutput, MultisignatureOutput, StandardPayment, etc.)
    void serialize_output_variant(TransactionOutputTarget &var, ISerializer &s)
    {
      if (s.is_output())
      {
        uint8_t tag = std::visit(VariantTagVisitor{}, var);
        s.binary(&tag, sizeof(tag));
        std::visit([&s](auto &obj)
                   { serialize(obj, s); }, var);
      }
      else
      {
        uint8_t tag;
        s.binary(&tag, sizeof(tag));
        switch (tag)
        {
        case 0x02:
        {
          KeyOutput v;
          serialize(v, s);
          var = v;
          break;
        }
        case 0x03:
        {
          MultisignatureOutput v;
          serialize(v, s);
          var = v;
          break;
        }
        case 0x04:
        {
          StandardPaymentOutput v;
          serialize(v, s);
          var = v;
          break;
        }
        case 0x05:
        {
          MultisigPaymentOutput v;
          serialize(v, s);
          var = v;
          break;
        }
        case 0x06:
        {
          DomainRegistrationOutput v;
          serialize(v, s);
          var = v;
          break;
        }
        case 0x07:
        {
          DomainDeletionOutput v;
          serialize(v, s);
          var = v;
          break;
        }
        default:
          throw SerializationError("Unknown output variant tag: " + std::to_string(tag));
        }
      }
    }

    // Get signature count for an input
    size_t get_signature_count(const TransactionInput &input)
    {
      return std::visit([](const auto &in) -> size_t
                        {
        using T = std::decay_t<decltype(in)>;
        if constexpr (std::is_same_v<T, BaseInput>) return 0;
        else if constexpr (std::is_same_v<T, KeyInput>) return in.output_indexes.size();
        else if constexpr (std::is_same_v<T, MultisignatureInput>) return in.signature_count;
        return 0; }, input);
    }

    // Serialize a vector of objects with a size prefix
    template <typename T>
    void serialize_vector(std::vector<T> &vec, ISerializer &s)
    {
      size_t size = vec.size();
      s.begin_array(size);
      if (s.is_input())
        vec.resize(size);
      for (size_t i = 0; i < size; ++i)
      {
        serialize(vec[i], s);
      }
      s.end_array();
    }

  } // namespace

  // Input serialization
  void serialize(BaseInput &obj, ISerializer &s)
  {
    uint64_t val = obj.block_index;
    serialize_varint(val, s);
    obj.block_index = static_cast<uint32_t>(val);
  }

  void serialize(KeyInput &obj, ISerializer &s)
  {
    serialize_varint(obj.amount, s);
    serialize_varint_vector(obj.output_indexes, s);
    serialize_pod(obj.key_image, s);
  }

  void serialize(MultisignatureInput &obj, ISerializer &s)
  {
    serialize_varint(obj.amount, s);
    uint64_t sc = obj.signature_count;
    serialize_varint(sc, s);
    obj.signature_count = static_cast<uint32_t>(sc);
    uint64_t oi = obj.output_index;
    serialize_varint(oi, s);
    obj.output_index = static_cast<uint32_t>(oi);
    uint64_t tm = obj.term;
    serialize_varint(tm, s);
    obj.term = static_cast<uint32_t>(tm);
  }

  void serialize(TransactionInput &obj, ISerializer &s)
  {
    serialize_input_variant(obj, s);
  }

  // Output serialization
  void serialize(KeyOutput &obj, ISerializer &s)
  {
    serialize_pod(obj.key, s);
  }

  void serialize(MultisignatureOutput &obj, ISerializer &s)
  {
    serialize_vector(obj.keys, s);
    uint64_t rsc = obj.required_signature_count;
    serialize_varint(rsc, s);
    obj.required_signature_count = static_cast<uint32_t>(rsc);
    uint64_t tm = obj.term;
    serialize_varint(tm, s);
    obj.term = static_cast<uint32_t>(tm);
  }

  void serialize(StandardPaymentOutput &obj, ISerializer &s)
  {
    serialize_pod(obj.key, s);
  }

  void serialize(MultisigPaymentOutput &obj, ISerializer &s)
  {
    serialize_vector(obj.keys, s);
    uint64_t nk = obj.num_keys;
    serialize_varint(nk, s);
    obj.num_keys = static_cast<uint32_t>(nk);
  }

  void serialize(DomainRegistrationOutput &obj, ISerializer &s)
  {
    serialize_string(obj.domain, s);
    serialize_pod(obj.owner, s);
  }

  void serialize(DomainDeletionOutput &obj, ISerializer &s)
  {
    serialize_pod(obj.domain_hash, s);
  }

  void serialize(TransactionOutputTarget &obj, ISerializer &s)
  {
    serialize_output_variant(obj, s);
  }

  void serialize(TransactionOutput &obj, ISerializer &s)
  {
    serialize_varint(obj.amount, s);
    serialize(obj.target, s);
  }

  // Transaction serialization
  void serialize(TransactionPrefix &obj, ISerializer &s)
  {
    uint64_t version = obj.version;
    serialize_varint(version, s);
    obj.version = static_cast<uint8_t>(version);

    if (obj.version > 3)
    {
      throw SerializationError("Unsupported transaction version");
    }

    serialize_varint(obj.unlock_time, s);
    serialize_vector(obj.inputs, s);
    serialize_vector(obj.outputs, s);
    serialize_bytes(obj.extra, s);
  }

  void serialize(Transaction &obj, ISerializer &s)
  {
    serialize(static_cast<TransactionPrefix &>(obj), s);

    // Ensure signatures vector is sized correctly for both input and output
    size_t input_count = obj.inputs.size();
    obj.signatures.resize(input_count);

    for (size_t i = 0; i < obj.inputs.size(); ++i)
    {
      size_t sig_count = get_signature_count(obj.inputs[i]);
      if (s.is_output())
      {
        // On output: signatures must already be populated with sig_count elements
        for (auto &sig : obj.signatures[i])
          serialize_pod(sig, s);
      }
      else
      {
        // On input: read sig_count signatures
        std::vector<crypto::Signature> sigs(sig_count);
        for (auto &sig : sigs)
          serialize_pod(sig, s);
        obj.signatures[i] = std::move(sigs);
      }
    }
  }

  // Block serialization
  void serialize(BlockHeader &obj, ISerializer &s)
  {
    uint64_t major = obj.major_version;
    serialize_varint(major, s);
    obj.major_version = static_cast<uint32_t>(major);

    uint64_t minor = obj.minor_version;
    serialize_varint(minor, s);
    obj.minor_version = static_cast<uint32_t>(minor);

    serialize_varint(obj.timestamp, s);
    serialize_pod(obj.previous_block_hash, s);
    s.binary(&obj.nonce, sizeof(obj.nonce));
  }

  void serialize(Block &obj, ISerializer &s)
  {
    serialize(static_cast<BlockHeader &>(obj), s);
    serialize(obj.base_transaction, s);
    //serialize_vector(obj.transaction_hashes, s);
  }

  // Account serialization
  void serialize(AccountPublicAddress &obj, ISerializer &s)
  {
    serialize_pod(obj.spend_public_key, s);
    serialize_pod(obj.view_public_key, s);
  }

  void serialize(AccountKeys &obj, ISerializer &s)
  {
    serialize(obj.address, s);
    serialize_pod(obj.spend_secret_key, s);
    serialize_pod(obj.view_secret_key, s);
  }

  void serialize(KeyPair &obj, ISerializer &s)
  {
    serialize_pod(obj.secret_key, s);
    serialize_pod(obj.public_key, s);
  }

} // namespace cn